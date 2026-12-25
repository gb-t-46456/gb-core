#include "gbcore/gb_device.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tinycore/json_array.h>
#include <tinycore/json_number.h>
#include <tinycore/json_object.h>
#include <tinycore/json_string.h>
#include <tinycore/json_value.h>
#include <tinycore/tiny_list.h>

#include <tinyspec/typedef/operation/action_operation.h>
#include <tinyspec/typedef/operation/argument_operation.h>
#include <tinyspec/typedef/operation/property_operation.h>
#include <tinyspec/typedef/operation/property_operations.h>
#include <tinyspec/typedef/product/operator/product_operator.h>
#include <tinyspec/typedef/status/iot_status.h>
#include <tinyspec/typedef/xid/codec/xid3_codec.h>

struct gb_device {
    gb_server *server;
    const gb_model_def *model;
    Product *product;
    bool owns_server;
    char did[IOT_DEVICE_ID_LENGTH + 1];
    uint8_t action_services[GB_SERVER_MAX_ACTION_HANDLERS];
    uint8_t action_iids[GB_SERVER_MAX_ACTION_HANDLERS];
    size_t action_count;
};

/* ------------------------------------------------------------------ */
/* Value conversion                                                   */
/* ------------------------------------------------------------------ */

static bool json_number_integer(const JsonValue *value, int32_t *out)
{
    if (!value || value->type != JSON_NUMBER ||
        !value->data.number ||
        !JsonNumber_IsInteger(value->data.number)) {
        return false;
    }
    *out = JsonNumber_GetInteger(value->data.number);
    return true;
}

static gb_value *json_to_gb_value(const gb_property_def *prop,
                                  const JsonValue *value)
{
    if (!prop || !value) return NULL;

    switch (prop->format) {
    case GB_FORMAT_BOOL:
        if (value->type == JSON_BOOLEAN && value->data.boolean) {
            return gb_value_new_bool(value->data.boolean->value);
        }
        if (value->type == JSON_NUMBER) {
            int32_t number = 0;
            if (json_number_integer(value, &number) &&
                (number == 0 || number == 1)) {
                return gb_value_new_bool(number == 1);
            }
        }
        return NULL;

    case GB_FORMAT_UINT8:
    case GB_FORMAT_UINT16:
    case GB_FORMAT_UINT32:
    case GB_FORMAT_BITMASK8:
    case GB_FORMAT_BITMASK16: {
        int32_t number = 0;
        if (!json_number_integer(value, &number) || number < 0) return NULL;
        return gb_value_new_unsigned((uint64_t)(uint32_t)number);
    }

    case GB_FORMAT_INT8:
    case GB_FORMAT_INT16:
    case GB_FORMAT_INT32:
    case GB_FORMAT_SCALED16:
    case GB_FORMAT_SCALED32: {
        int32_t number = 0;
        if (!json_number_integer(value, &number)) return NULL;
        return gb_value_new_signed((int64_t)number);
    }

    case GB_FORMAT_STRING:
        if (value->type != JSON_STRING || !value->data.string) return NULL;
        return gb_value_new_string_len(
            (const uint8_t *)JsonString_GetValue(value->data.string),
            JsonString_GetLength(value->data.string));

    case GB_FORMAT_UINT8_ARRAY:
        if (value->type == JSON_STRING && value->data.string) {
            return gb_value_new_bytes(
                (const uint8_t *)JsonString_GetValue(value->data.string),
                JsonString_GetLength(value->data.string));
        }
        if (value->type == JSON_ARRAY && value->data.array) {
            JsonArray *array = value->data.array;
            uint32_t count = JsonArray_GetSize(array);
            gb_value *out = gb_value_new_array();
            if (!out) return NULL;
            for (uint32_t i = 0; i < count; ++i) {
                int32_t number = 0;
                JsonValue *item = JsonArray_GetValue(array, i);
                if (!json_number_integer(item, &number) ||
                    number < 0 || number > 255 ||
                    !gb_value_array_push(out,
                                         gb_value_new_unsigned((uint64_t)number))) {
                    gb_value_free(out);
                    return NULL;
                }
            }
            return out;
        }
        return NULL;

    default:
        return NULL;
    }
}

static JsonValue *gb_value_to_json(const gb_property_def *prop,
                                   const gb_value *value)
{
    if (!prop || !value) return NULL;

    switch (prop->format) {
    case GB_FORMAT_BOOL:
        if (value->type != GB_VALUE_BOOL) return NULL;
        return JsonValue_NewBoolean(value->as.b);

    case GB_FORMAT_UINT8:
    case GB_FORMAT_UINT16:
    case GB_FORMAT_UINT32:
    case GB_FORMAT_BITMASK8:
    case GB_FORMAT_BITMASK16: {
        uint64_t number = 0;
        if (!gb_value_as_u64(value, &number) || number > INT32_MAX) return NULL;
        return JsonValue_NewInteger((int32_t)number);
    }

    case GB_FORMAT_INT8:
    case GB_FORMAT_INT16:
    case GB_FORMAT_INT32:
    case GB_FORMAT_SCALED16:
    case GB_FORMAT_SCALED32: {
        int64_t number = 0;
        if (!gb_value_as_i64(value, &number) ||
            number < INT32_MIN || number > INT32_MAX) {
            return NULL;
        }
        return JsonValue_NewInteger((int32_t)number);
    }

    case GB_FORMAT_STRING:
        if (value->type != GB_VALUE_STRING && value->type != GB_VALUE_BYTES) {
            return NULL;
        }
        if (value->as.bytes.len == 0) return JsonValue_NewString("");
        return JsonValue_NewStringLength((const char *)value->as.bytes.data,
                                         value->as.bytes.len);

    case GB_FORMAT_UINT8_ARRAY:
        if (value->type == GB_VALUE_BYTES || value->type == GB_VALUE_STRING) {
            if (value->as.bytes.len == 0) return JsonValue_NewString("");
            return JsonValue_NewStringLength((const char *)value->as.bytes.data,
                                             value->as.bytes.len);
        }
        if (value->type == GB_VALUE_ARRAY) {
            size_t count = value->as.array.count;
            char *buffer = count > 0 ? (char *)malloc(count) : NULL;
            if (count > 0 && !buffer) return NULL;
            for (size_t i = 0; i < count; ++i) {
                uint64_t number = 0;
                if (!value->as.array.items[i] ||
                    !gb_value_as_u64(value->as.array.items[i], &number) ||
                    number > 255) {
                    free(buffer);
                    return NULL;
                }
                buffer[i] = (char)(uint8_t)number;
            }
            JsonValue *out = JsonValue_NewStringLength(buffer ? buffer : "",
                                                       count);
            free(buffer);
            return out;
        }
        return NULL;

    default:
        return NULL;
    }
}

/* ------------------------------------------------------------------ */
/* TinySpec operation helpers                                         */
/* ------------------------------------------------------------------ */

static const gb_property_def *find_property(const gb_device *device,
                                            uint8_t service_iid,
                                            uint8_t property_iid)
{
    return device && device->model
        ? gb_model_find_property(device->model, service_iid, property_iid)
        : NULL;
}

static bool device_read_json(gb_device *device, const gb_property_def *prop,
                             JsonValue **out)
{
    *out = NULL;
    if (!device || !device->product || !prop) return false;

    PropertyOperations *ops = PropertyOperations_New();
    if (!ops) return false;
    PropertyOperation *op = PropertyOperation_NewFrom(
        device->did, (uint16_t)prop->service_iid, (uint16_t)prop->iid);
    if (!op) {
        PropertyOperations_Delete(ops);
        return false;
    }
    if (!TinyList_AddTail(&ops->properties, op)) {
        PropertyOperation_Delete(op);
        PropertyOperations_Delete(ops);
        return false;
    }

    Product_TryReadProperties(device->product, ops);
    if (op->status == IOT_STATUS_COMPLETED && op->value != NULL) {
        *out = JsonValue_NewFrom(op->value);
    }
    PropertyOperations_Delete(ops);
    return *out != NULL;
}

static gb_value *device_get_property(void *user, uint8_t service_iid,
                                     uint8_t property_iid)
{
    gb_device *device = (gb_device *)user;
    const gb_property_def *prop = find_property(device, service_iid,
                                                property_iid);
    if (!prop) return NULL;

    JsonValue *json = NULL;
    if (!device_read_json(device, prop, &json)) return NULL;
    gb_value *value = json_to_gb_value(prop, json);
    JsonValue_Delete(json);
    return value;
}

static uint16_t map_property_status(int status)
{
    switch (status) {
    case IOT_STATUS_COMPLETED:
        return GB_FEEDBACK_SUCCESS;
    case IOT_STATUS_PID_INVALID:
    case IOT_STATUS_PROPERTY_NOT_FOUND:
    case IOT_STATUS_SERVICE_NOT_FOUND:
        return GB_FEEDBACK_PROPERTY_NOT_FOUND;
    case IOT_STATUS_PROPERTY_CANNOT_READ:
        return GB_FEEDBACK_PROPERTY_NOT_READABLE;
    case IOT_STATUS_PROPERTY_CANNOT_WRITE:
        return GB_FEEDBACK_PROPERTY_NOT_WRITABLE;
    case IOT_STATUS_PROPERTY_VALUE_INVALID:
        return GB_FEEDBACK_FORMAT_ERROR;
    case IOT_STATUS_PROPERTY_VALUE_ERROR:
        return GB_FEEDBACK_VALUE_OUT_OF_RANGE;
    default:
        return GB_FEEDBACK_FORMAT_ERROR;
    }
}

static uint16_t device_set_property(void *user, uint8_t service_iid,
                                    uint8_t property_iid,
                                    const gb_value *value)
{
    gb_device *device = (gb_device *)user;
    const gb_property_def *prop = find_property(device, service_iid,
                                                property_iid);
    if (!prop) return GB_FEEDBACK_PROPERTY_NOT_FOUND;
    if (!device->product) return GB_FEEDBACK_FORMAT_ERROR;

    JsonValue *json = gb_value_to_json(prop, value);
    if (!json) return GB_FEEDBACK_FORMAT_ERROR;

    PropertyOperations *ops = PropertyOperations_New();
    if (!ops) {
        JsonValue_Delete(json);
        return GB_FEEDBACK_FORMAT_ERROR;
    }
    PropertyOperation *op = PropertyOperation_NewValue(
        device->did, (uint16_t)prop->service_iid, (uint16_t)prop->iid, json);
    JsonValue_Delete(json);
    if (!op) {
        PropertyOperations_Delete(ops);
        return GB_FEEDBACK_FORMAT_ERROR;
    }
    if (!TinyList_AddTail(&ops->properties, op)) {
        PropertyOperation_Delete(op);
        PropertyOperations_Delete(ops);
        return GB_FEEDBACK_FORMAT_ERROR;
    }

    Product_TryWriteProperties(device->product, ops);
    int status = op->status;
    PropertyOperations_Delete(ops);
    return map_property_status(status);
}

static uint16_t map_action_status(int status)
{
    switch (status) {
    case IOT_STATUS_COMPLETED:
        return GB_FEEDBACK_SUCCESS;
    case IOT_STATUS_AID_INVALID:
    case IOT_STATUS_ACTION_NOT_FOUND:
    case IOT_STATUS_SERVICE_NOT_FOUND:
    case IOT_STATUS_CHILD_NOT_FOUND:
        return GB_FEEDBACK_ACTION_NOT_FOUND;
    case IOT_STATUS_ACTION_IN_VALUE_INVALID:
    case IOT_STATUS_ACTION_OUT_VALUE_INVALID:
        return GB_FEEDBACK_FORMAT_ERROR;
    case IOT_STATUS_ACTION_IN_ERROR:
    case IOT_STATUS_ACTION_OUT_ERROR:
        return GB_FEEDBACK_VALUE_OUT_OF_RANGE;
    default:
        return GB_FEEDBACK_FORMAT_ERROR;
    }
}

static uint16_t device_invoke_action(void *user, uint8_t service_iid,
                                     uint8_t action_iid,
                                     const gb_value *const *inputs,
                                     size_t input_count,
                                     gb_value **outputs,
                                     size_t output_count)
{
    gb_device *device = (gb_device *)user;
    if (!device || !device->model || !device->product) {
        return GB_FEEDBACK_FORMAT_ERROR;
    }
    const gb_action_def *action = gb_model_find_action(device->model,
                                                       service_iid,
                                                       action_iid);
    const gb_service_def *service = gb_model_find_service(device->model,
                                                          service_iid);
    if (!action || !service) return GB_FEEDBACK_ACTION_NOT_FOUND;

    ActionOperation *op = ActionOperation_New();
    if (!op) return GB_FEEDBACK_FORMAT_ERROR;
    snprintf(op->aid.did, sizeof(op->aid.did), "%s", device->did);
    op->aid.siid = (uint16_t)service_iid;
    op->aid.iid = (uint16_t)action_iid;

    bool ok = true;
    for (size_t i = 0; i < action->input_count; ++i) {
        const gb_property_def *prop = gb_service_property_for_urn(
            service, action->input[i].type_urn);
        if (!prop) {
            ok = false;
            break;
        }
        if (i >= input_count || !inputs || !inputs[i]) continue;

        JsonValue *json = gb_value_to_json(prop, inputs[i]);
        if (!json) {
            ok = false;
            break;
        }
        ArgumentOperation *arg = ActionOperation_EnsureIn(op, prop->iid);
        if (!arg || RET_FAILED(ArgumentOperation_AddValue(arg, json))) {
            JsonValue_Delete(json);
            ok = false;
            break;
        }
        JsonValue_Delete(json);
    }

    if (ok) Product_TryInvokeAction(device->product, op);

    uint16_t feedback = ok ? map_action_status(op->status)
                           : GB_FEEDBACK_FORMAT_ERROR;
    if (feedback == GB_FEEDBACK_SUCCESS && outputs && output_count > 0) {
        size_t count = action->output_count;
        if (count > output_count) count = output_count;
        for (size_t i = 0; i < count; ++i) {
            const gb_property_def *prop = gb_service_property_for_urn(
                service, action->output[i].type_urn);
            if (!prop) {
                feedback = GB_FEEDBACK_FORMAT_ERROR;
                break;
            }
            ArgumentOperation *arg = ActionOperation_GetOut(op, prop->iid);
            if (arg && JsonArray_GetSize(&arg->values) > 0) {
                JsonValue *json = JsonArray_GetValue(&arg->values, 0);
                outputs[i] = json_to_gb_value(prop, json);
                if (!outputs[i]) {
                    feedback = GB_FEEDBACK_FORMAT_ERROR;
                    break;
                }
            }
        }
    }

    ActionOperation_Delete(op);
    return feedback;
}

/* ------------------------------------------------------------------ */
/* TinySpec -> GB notifications                                       */
/* ------------------------------------------------------------------ */

static void handle_properties_changed(gb_device *device, JsonObject *iq)
{
    const char *method = JsonObject_GetStringValue(iq, "method");
    if (!method || strcmp(method, "urn:xiot:properties-changed") != 0) return;

    JsonObject *content = JsonObject_GetObject(iq, "content");
    if (!content) return;
    JsonArray *properties = JsonObject_GetArray(content, "properties");
    if (!properties) return;

    uint32_t count = JsonArray_GetSize(properties);
    for (uint32_t i = 0; i < count; ++i) {
        JsonObject *item = JsonArray_GetObject(properties, i);
        if (!item) continue;
        const char *pid_text = JsonObject_GetStringValue(item, "pid");
        JsonValue *value = JsonObject_GetValue(item, "value");
        if (!pid_text || !value) continue;

        XID3 id;
        memset(&id, 0, sizeof(id));
        if (XID3_FromString(&id, pid_text) != TINY_RET_OK) continue;
        if (strcmp(id.did, device->did) != 0) continue;
        if (id.siid > 255u || id.iid > 255u) continue;

        const gb_property_def *prop = find_property(
            device, (uint8_t)id.siid, (uint8_t)id.iid);
        if (!prop) continue;
        gb_value *gbv = json_to_gb_value(prop, value);
        if (!gbv) continue;
        (void)gb_server_set_property(device->server, prop->service_iid,
                                     prop->iid, gbv, true);
        gb_value_free(gbv);
    }
}

static void handle_event_occurred(gb_device *device, JsonObject *payload)
{
    const char *eid_text = JsonObject_GetStringValue(payload, "eid");
    if (!eid_text) return;

    XID3 id;
    memset(&id, 0, sizeof(id));
    if (XID3_FromString(&id, eid_text) != TINY_RET_OK) return;
    if (strcmp(id.did, device->did) != 0) return;
    if (id.siid > 255u || id.iid > 255u) return;

    const gb_event_def *event = gb_model_find_event(
        device->model, (uint8_t)id.siid, (uint8_t)id.iid);
    const gb_service_def *service = gb_model_find_service(
        device->model, (uint8_t)id.siid);
    if (!event || !service) return;

    size_t argc = event->argument_count;
    gb_value **argv = NULL;
    if (argc > 0) {
        argv = (gb_value **)calloc(argc, sizeof(*argv));
        if (!argv) return;
    }

    JsonArray *arguments = JsonObject_GetArray(payload, "arguments");
    if (argc > 0 && arguments) {
        uint32_t arg_count = JsonArray_GetSize(arguments);
        for (size_t i = 0; i < argc; ++i) {
            const gb_property_def *prop = gb_service_property_for_urn(
                service, event->arguments[i].type_urn);
            if (!prop) continue;
            for (uint32_t k = 0; k < arg_count; ++k) {
                JsonObject *item = JsonArray_GetObject(arguments, k);
                if (!item) continue;
                JsonNumber *piid = JsonObject_GetNumber(item, "piid");
                if (!piid || !JsonNumber_IsInteger(piid) ||
                    JsonNumber_GetInteger(piid) != (int32_t)prop->iid) {
                    continue;
                }
                JsonArray *values = JsonObject_GetArray(item, "values");
                if (values && JsonArray_GetSize(values) > 0) {
                    argv[i] = json_to_gb_value(
                        prop, JsonArray_GetValue(values, 0));
                }
                break;
            }
        }
    }

    (void)gb_server_emit_event(device->server, (uint8_t)id.siid,
                               (uint8_t)id.iid,
                               (const gb_value *const *)argv);
    if (argv) {
        for (size_t i = 0; i < argc; ++i) gb_value_free(argv[i]);
        free(argv);
    }
}

static TinyRet device_send(JsonObject *root, void *product, void *ctx)
{
    (void)product;
    gb_device *device = (gb_device *)ctx;
    if (!device || !root) return TINY_RET_E_NULL_PTR;

    JsonObject *iq = JsonObject_GetObject(root, "iq");
    if (iq) {
        handle_properties_changed(device, iq);
        return TINY_RET_OK;
    }

    JsonObject *message = JsonObject_GetObject(root, "message");
    if (message) {
        const char *type = JsonObject_GetStringValue(message, "type");
        JsonObject *payload = JsonObject_GetObject(message, "payload");
        if (type && payload && strcmp(type, "event-occurred") == 0) {
            handle_event_occurred(device, payload);
        }
        return TINY_RET_OK;
    }

    return TINY_RET_OK;
}

/* ------------------------------------------------------------------ */
/* Public API                                                         */
/* ------------------------------------------------------------------ */

static gb_device *device_attach(gb_server *server,
                                gb_device_product_factory_fn factory)
{
    if (!server || !factory) return NULL;
    const gb_server_config *config = gb_server_get_config(server);
    const gb_model_instance *instance = gb_server_model_const(server);
    if (!config || !instance || !instance->def) return NULL;

    gb_device *device = (gb_device *)calloc(1, sizeof(*device));
    if (!device) return NULL;
    device->server = server;
    device->model = instance->def;
    gb_hex_encode(config->did, 11, device->did, false);

    Product *product = factory(device->did);
    if (!product) {
        free(device);
        return NULL;
    }
    device->product = product;

    snprintf(product->config.did, sizeof(product->config.did), "%s",
             device->did);
    snprintf(product->config.serialNumber,
             sizeof(product->config.serialNumber), "%s", device->did);
    const char *type = config->type_urn[0] != '\0'
        ? config->type_urn
        : (device->model->type_urn ? device->model->type_urn : "");
    snprintf(product->config.type, sizeof(product->config.type), "%s", type);
    product->send = device_send;
    product->sendCtx = device;
    product->context = device;

    gb_server_set_property_hooks(server, device_get_property,
                                 device_set_property, device);

    bool ok = true;
    for (size_t s = 0; s < device->model->service_count && ok; ++s) {
        const gb_service_def *service = &device->model->services[s];
        for (size_t a = 0; a < service->action_count; ++a) {
            if (device->action_count >= GB_SERVER_MAX_ACTION_HANDLERS ||
                !gb_server_set_action_handler(server,
                                              service->iid,
                                              service->actions[a].iid,
                                              device_invoke_action,
                                              device)) {
                ok = false;
                break;
            }
            device->action_services[device->action_count] = service->iid;
            device->action_iids[device->action_count] =
                service->actions[a].iid;
            device->action_count++;
        }
    }
    if (!ok) {
        for (size_t i = 0; i < device->action_count; ++i) {
            (void)gb_server_set_action_handler(server,
                                               device->action_services[i],
                                               device->action_iids[i],
                                               NULL, NULL);
        }
        gb_server_set_property_hooks(server, NULL, NULL, NULL);
        Product_Delete(product);
        free(device);
        return NULL;
    }

    return device;
}

gb_device *gb_device_create(const gb_server_config *config,
                            const gb_model_def *model,
                            gb_device_product_factory_fn factory,
                            void *server_user,
                            gb_server_send_fn send)
{
    if (!config || !model || !factory) return NULL;
    gb_server *server = gb_server_create(config, model, server_user, send);
    if (!server) return NULL;
    gb_device *device = device_attach(server, factory);
    if (!device) {
        gb_server_destroy(server);
        return NULL;
    }
    device->owns_server = true;
    return device;
}

void gb_device_destroy(gb_device *device)
{
    if (!device) return;
    gb_server *owned_server = device->owns_server ? device->server : NULL;
    if (device->server) {
        gb_server_set_property_hooks(device->server, NULL, NULL, NULL);
        for (size_t i = 0; i < device->action_count; ++i) {
            (void)gb_server_set_action_handler(device->server,
                                               device->action_services[i],
                                               device->action_iids[i],
                                               NULL, NULL);
        }
    }
    if (device->product) Product_Delete(device->product);
    if (owned_server) gb_server_destroy(owned_server);
    free(device);
}

gb_server *gb_device_server(const gb_device *device)
{
    return device ? device->server : NULL;
}

Product *gb_device_product(const gb_device *device)
{
    return device ? device->product : NULL;
}

bool gb_device_sync_properties(gb_device *device)
{
    if (!device || !device->server || !device->model) return false;
    gb_model_instance *instance = gb_server_model(device->server);
    if (!instance) return false;

    size_t count = gb_model_property_count(device->model);
    for (size_t i = 0; i < count; ++i) {
        const gb_property_def *prop = gb_model_property_at(device->model, i);
        if (!prop || !(prop->access & GB_ACCESS_READ)) continue;
        gb_value *value = device_get_property(device, prop->service_iid,
                                              prop->iid);
        if (!value) continue;
        (void)gb_model_set_property_value(instance, prop->service_iid,
                                          prop->iid, value, false);
        gb_value_free(value);
    }
    return true;
}

bool gb_device_notify_property(gb_device *device, uint8_t service_iid,
                               uint8_t property_iid)
{
    if (!device || !device->product) return false;
    const gb_property_def *prop = find_property(device, service_iid,
                                                property_iid);
    if (!prop || !(prop->access & GB_ACCESS_NOTIFY)) return false;

    JsonValue *json = NULL;
    if (!device_read_json(device, prop, &json)) return false;
    Product_ChangePropertyValue(device->product, (int)prop->service_iid,
                                (int)prop->iid, json);
    JsonValue_Delete(json);
    return true;
}
