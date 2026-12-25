#ifndef GBCORE_GB_PLATFORM_H
#define GBCORE_GB_PLATFORM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Fill buffer with cryptographically secure random bytes. */
void gb_platform_random(uint8_t *buffer, size_t length);

/** Monotonic millisecond clock (must not wrap during normal device lifetime). */
uint64_t gb_platform_monotonic_ms(void);

/** Wall clock seconds since Unix epoch (best effort, may be unsynchronised). */
uint64_t gb_platform_wall_seconds(void);

void gb_platform_sleep_ms(uint32_t milliseconds);

#ifdef GB_PLATFORM_USER
/* Implement these two hooks in the application for bare-metal/RTOS ports. */
void gb_port_random_bytes(uint8_t *buffer, size_t length);
uint64_t gb_port_monotonic_ms(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* GBCORE_GB_PLATFORM_H */
