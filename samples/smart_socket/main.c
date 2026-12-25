/* Sample device: smart socket (smart-socket template). */
#include "gb_sample.h"

#include "gb_model.h"
#include "product/ProductCreate.h"

void gb_sample_app_setup(gb_device *device, void *user);
void gb_sample_app_tick(gb_device *device, void *user, uint64_t now_ms);

int main(int argc, char **argv)
{
    const gb_sample_device device = {
        .title = "Smart Socket",
        .model = gb_sample_model_smart_socket(),
        .factory = Product_Create,
        .setup = gb_sample_app_setup,
        .tick = gb_sample_app_tick,
        .user = NULL
    };
    return gb_sample_run(&device, argc, argv);
}
