#include "gbcore/stack/platform/gb_platform.h"

#if defined(GB_PLATFORM_USER)
/* User supplied hooks. */
#include <time.h>
void gb_platform_random(uint8_t *buffer, size_t length)
{
    gb_port_random_bytes(buffer, length);
}
uint64_t gb_platform_monotonic_ms(void) { return gb_port_monotonic_ms(); }
uint64_t gb_platform_wall_seconds(void) { return (uint64_t)time(NULL); }
void gb_platform_sleep_ms(uint32_t ms)
{
    uint64_t end = gb_port_monotonic_ms() + ms;
    while (gb_port_monotonic_ms() < end) { }
}
#elif defined(ESP_PLATFORM) || defined(ESP32)
#include "esp_system.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <time.h>
void gb_platform_random(uint8_t *buffer, size_t length)
{
    size_t i = 0;
    while (i < length) {
        uint32_t v = esp_random();
        size_t n = length - i < 4 ? length - i : 4;
        for (size_t j = 0; j < n; j++) buffer[i + j] = (uint8_t)(v >> (8 * j));
        i += n;
    }
}
uint64_t gb_platform_monotonic_ms(void)
{
    return (uint64_t)(esp_timer_get_time() / 1000);
}
uint64_t gb_platform_wall_seconds(void) { return (uint64_t)time(NULL); }
void gb_platform_sleep_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms) + 1); }
#elif defined(_WIN32)
#include <windows.h>
#include <bcrypt.h>
uint64_t gb_platform_monotonic_ms(void)
{
    static LARGE_INTEGER freq;
    LARGE_INTEGER now;
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    return (uint64_t)((now.QuadPart * 1000) / freq.QuadPart);
}
uint64_t gb_platform_wall_seconds(void)
{
    FILETIME ft;
    ULARGE_INTEGER v;
    GetSystemTimeAsFileTime(&ft);
    v.LowPart = ft.dwLowDateTime;
    v.HighPart = ft.dwHighDateTime;
    return (uint64_t)((v.QuadPart / 10000000ULL) - 11644473600ULL);
}
void gb_platform_random(uint8_t *buffer, size_t length)
{
    NTSTATUS status = BCryptGenRandom(NULL, buffer, (ULONG)length,
                                      BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (status != 0) {
        for (size_t i = 0; i < length; i++) buffer[i] = 0;
    }
}
void gb_platform_sleep_ms(uint32_t ms) { Sleep(ms); }
#else
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>

void gb_platform_random(uint8_t *buffer, size_t length)
{
#if defined(__linux__) && defined(__GLIBC__) && (__GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 25))
    size_t done = 0;
    while (done < length) {
        ssize_t n = getrandom(buffer + done, length - done, 0);
        if (n > 0) { done += (size_t)n; continue; }
        if (n < 0 && errno == EINTR) continue;
        break;
    }
    if (done == length) return;
#endif
    int fd = open("/dev/urandom", O_RDONLY);
    size_t done = 0;
    if (fd >= 0) {
        while (done < length) {
            ssize_t n = read(fd, buffer + done, length - done);
            if (n > 0) { done += (size_t)n; continue; }
            if (n < 0 && errno == EINTR) continue;
            break;
        }
        close(fd);
    }
    /* Last-resort fallback (not intended for production targets without an OS). */
    for (size_t i = done; i < length; i++) {
        static uint32_t state = 0x12345678u;
        state = state * 1664525u + 1013904223u;
        buffer[i] = (uint8_t)(state >> 24);
    }
}

uint64_t gb_platform_monotonic_ms(void)
{
#if defined(CLOCK_MONOTONIC)
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
    }
#endif
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000ULL + (uint64_t)tv.tv_usec / 1000ULL;
}

uint64_t gb_platform_wall_seconds(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec;
}

void gb_platform_sleep_ms(uint32_t ms)
{
    struct timespec ts;
    ts.tv_sec = (time_t)(ms / 1000);
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    while (nanosleep(&ts, &ts) != 0 && errno == EINTR) { }
}
#endif
