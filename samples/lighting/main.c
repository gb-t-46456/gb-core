/* Sample device: dimmable lighting (dimming-lighting template). */
#include "gb_sample.h"

#include "gb_model.h"
#include "product/ProductCreate.h"

void gb_sample_app_setup(gb_bridge *bridge, void *user);

int main(int argc, char **argv)
{
    const gb_sample_device device = {
        .title = "Dimmable Lighting",
        .model = gb_sample_model_lighting(),
        .factory = Product_Create,
        .setup = gb_sample_app_setup,
        .tick = NULL,
        .user = NULL
    };
    return gb_sample_run(&device, argc, argv);
}
