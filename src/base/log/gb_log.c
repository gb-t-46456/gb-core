/*
 * gb-core base - cross-platform core library
 *
 * Copyright (c) 2017 loachtech
 * Copyright (c) 2024-2026 openxiot contributors
 *
 * SPDX-License-Identifier: MIT
 */

#include <gbcore/base/log/gb_log.h>
#include <gbcore/base/portable/gb_snprintf.h>
#include <gbcore/base/portable/gb_time.h>

#include <stdio.h>
#include <string.h>

#if GB_HAS_PTHREAD
#  include <pthread.h>
#endif

#if defined(GB_BASE_PLATFORM_WINDOWS)
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <io.h>
#  include <windows.h>
#elif defined(GB_BASE_PLATFORM_POSIX)
#  include <unistd.h>
#endif

#define GB_BASE_LOG_TAG_LEN   32
#define GB_BASE_LOG_LINE_LEN  512

typedef struct
{
    GbBaseLogLevel level;
    FILE *file;
    bool owns_file;
    bool console;
    char tag[GB_BASE_LOG_TAG_LEN];
#if GB_HAS_PTHREAD
    pthread_mutex_t mutex;
    bool mutex_ready;
#endif
} GbBaseLogState;

static GbBaseLogState g_log_state =
{
    GB_BASE_LOG_LEVEL_INFO,
    NULL,
    false,
    false,
    "gb-core base",
#if GB_HAS_PTHREAD
    PTHREAD_MUTEX_INITIALIZER,
    false
#endif
};

static const char *gb_log_level_name(GbBaseLogLevel level)
{
    switch (level)
    {
        case GB_BASE_LOG_LEVEL_VERBOSE: return "VERBOSE";
        case GB_BASE_LOG_LEVEL_DEBUG:   return "DEBUG";
        case GB_BASE_LOG_LEVEL_INFO:    return "INFO";
        case GB_BASE_LOG_LEVEL_WARN:    return "WARN";
        case GB_BASE_LOG_LEVEL_ERROR:   return "ERROR";
        default:                     return "UNKNOWN";
    }
}

static const char *gb_log_level_color(GbBaseLogLevel level)
{
#if defined(GB_BASE_PLATFORM_WINDOWS)
    GB_UNUSED(level);
    return "";
#else
    switch (level)
    {
        case GB_BASE_LOG_LEVEL_DEBUG:   return "\033[36m";
        case GB_BASE_LOG_LEVEL_INFO:    return "\033[32m";
        case GB_BASE_LOG_LEVEL_WARN:    return "\033[33m";
        case GB_BASE_LOG_LEVEL_ERROR:   return "\033[31m";
        default:                     return "";
    }
#endif
}

static bool gb_log_console_color_supported(void)
{
#if defined(GB_BASE_PLATFORM_WINDOWS)
    HANDLE output = GetStdHandle(STD_ERROR_HANDLE);
    DWORD mode = 0;

    if (output == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    return GetConsoleMode(output, &mode) != 0;
#elif defined(GB_BASE_PLATFORM_POSIX)
    return isatty(fileno(stderr)) != 0;
#else
    return false;
#endif
}

static void gb_log_lock(void)
{
#if GB_HAS_PTHREAD
    if (g_log_state.mutex_ready)
    {
        pthread_mutex_lock(&g_log_state.mutex);
    }
#endif
}

static void gb_log_unlock(void)
{
#if GB_HAS_PTHREAD
    if (g_log_state.mutex_ready)
    {
        pthread_mutex_unlock(&g_log_state.mutex);
    }
#endif
}

static void gb_log_reset(void)
{
    if (g_log_state.file != NULL && g_log_state.owns_file)
    {
        fflush(g_log_state.file);
        fclose(g_log_state.file);
    }

    g_log_state.file = NULL;
    g_log_state.owns_file = false;
    g_log_state.console = false;
}

GbRet gb_base_log_init(const char *tag, GbBaseLogLevel level)
{
    gb_log_lock();
    gb_log_reset();

    g_log_state.console = true;
    g_log_state.level = level;
    if (tag != NULL)
    {
        gb_snprintf(g_log_state.tag, sizeof(g_log_state.tag), "%s", tag);
    }

#if GB_HAS_PTHREAD
    if (!g_log_state.mutex_ready)
    {
        if (pthread_mutex_init(&g_log_state.mutex, NULL) == 0)
        {
            g_log_state.mutex_ready = true;
        }
    }
#endif
    gb_log_unlock();

    return GB_BASE_RET_OK;
}

GbRet gb_base_log_init_file(const char *tag, GbBaseLogLevel level, const char *path)
{
    FILE *file = NULL;

    GB_RETURN_VAL_IF_FAIL(path != NULL, GB_BASE_RET_E_NULL_PTR);

    file = fopen(path, "a");
    if (file == NULL)
    {
        return GB_BASE_RET_E_IO;
    }

    gb_log_lock();
    gb_log_reset();

    g_log_state.file = file;
    g_log_state.owns_file = true;
    g_log_state.console = false;
    g_log_state.level = level;
    if (tag != NULL)
    {
        gb_snprintf(g_log_state.tag, sizeof(g_log_state.tag), "%s", tag);
    }

#if GB_HAS_PTHREAD
    if (!g_log_state.mutex_ready)
    {
        if (pthread_mutex_init(&g_log_state.mutex, NULL) == 0)
        {
            g_log_state.mutex_ready = true;
        }
    }
#endif
    gb_log_unlock();

    return GB_BASE_RET_OK;
}

void gb_base_log_close(void)
{
    gb_log_lock();
    gb_log_reset();
    gb_log_unlock();
}

void gb_base_log_set_level(GbBaseLogLevel level)
{
    g_log_state.level = level;
}

GbBaseLogLevel gb_base_log_get_level(void)
{
    return g_log_state.level;
}

static FILE *gb_log_output(void)
{
    if (g_log_state.file != NULL)
    {
        return g_log_state.file;
    }

    return stderr;
}

void gb_base_log_vwrite(GbBaseLogLevel level,
                     const char *file,
                     int line,
                     const char *format,
                     va_list args)
{
    char message[GB_BASE_LOG_LINE_LEN];
    char stamp[32];
    const char *name = gb_log_level_name(level);
    const char *color = "";
    const char *reset = "";
    bool use_color = false;
    FILE *output = NULL;

    if (format == NULL)
    {
        return;
    }

    if (level < g_log_state.level || level == GB_BASE_LOG_LEVEL_UNKNOWN)
    {
        return;
    }

    message[0] = '\0';
    gb_vsnprintf(message, sizeof(message), format, args);

    stamp[0] = '\0';
    if (gb_getstrtime(stamp, sizeof(stamp)) != GB_BASE_RET_OK)
    {
        gb_snprintf(stamp, sizeof(stamp), "%s", "0000-00-00 00:00:00");
    }

    gb_log_lock();

    output = gb_log_output();
    use_color = g_log_state.console && gb_log_console_color_supported();
    if (use_color)
    {
        color = gb_log_level_color(level);
        reset = "\033[0m";
    }

    if (file != NULL && line > 0)
    {
        fprintf(output, "%s %s[%s]%s [%s] %s:%d: %s\n",
                stamp, color, name, reset, g_log_state.tag, file, line, message);
    }
    else
    {
        fprintf(output, "%s %s[%s]%s [%s] %s\n",
                stamp, color, name, reset, g_log_state.tag, message);
    }

    fflush(output);
    gb_log_unlock();
}

void gb_base_log_write(GbBaseLogLevel level,
                    const char *file,
                    int line,
                    const char *format,
                    ...)
{
    va_list args;

    va_start(args, format);
    gb_base_log_vwrite(level, file, line, format, args);
    va_end(args);
}
