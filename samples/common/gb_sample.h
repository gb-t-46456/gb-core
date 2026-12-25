#ifndef GB_SAMPLE_H
#define GB_SAMPLE_H

#include "gbcore/gb_server.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Shared runtime for the sample devices: UDP socket loop, command-line
 * options, credential loading, log output and Appendix E.1 QR printing. */
typedef struct gb_sample_device {
    const char *title;          /* display name, e.g. "Dimmable Lighting" */
    const gb_model_def *model;
    /* Registers action handlers and initializes property values. */
    void (*setup)(gb_server *server, void *user);
    /* Optional periodic device simulation (sensor updates, motion, ...). */
    void (*tick)(gb_server *server, void *user, uint64_t now_ms);
    void *user;
} gb_sample_device;

/* Runs until SIGINT/SIGTERM. Returns process exit code. */
int gb_sample_run(const gb_sample_device *device, int argc, char **argv);

#ifdef __cplusplus
}
#endif

#endif /* GB_SAMPLE_H */
