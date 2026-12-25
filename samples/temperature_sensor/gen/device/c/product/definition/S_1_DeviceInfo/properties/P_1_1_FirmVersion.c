#include "P_1_1_FirmVersion.h"
#include "product/iid/IID.h"
#include <gbcore/base/json/gb_json_value.h>
#include <gbcore/model/device/gb_value_range.h>
#include <gbcore/model/device/gb_value_list.h>

GbProperty * P_1_1_FirmVersion(void)
{
    GbProperty *thiz = NULL;

    do
    {
        thiz = GbProperty_NewInstance(IID_1_1_FirmVersion, "gb-t-46456", "firm-version", 0x00000005, NULL, GB_MODEL_FORMAT_STRING, GB_ACCESS_READ, NULL);
        if (thiz == NULL)
        {
            break;
        }
        GbProperty_SetTypeUrn(thiz, "urn:gb-t-46456:property:firm-version:00000005:gb:temperature-humidity-sensor:1");
        GbProperty_SetDescription(thiz, "Firmware version");

    } while (false);

    return thiz;
}
