#ifndef GB_SAMPLE_MODELS_H
#define GB_SAMPLE_MODELS_H

#include "gbcore/gb_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Dimmable Lighting */
const gb_model_def *gb_sample_model_lighting(void);

/* Smart Socket */
const gb_model_def *gb_sample_model_smart_socket(void);

/* Temperature & Humidity Sensor */
const gb_model_def *gb_sample_model_temperature_sensor(void);

/* Electric Curtain */
const gb_model_def *gb_sample_model_curtain(void);

#ifdef __cplusplus
}
#endif

#endif /* GB_SAMPLE_MODELS_H */
