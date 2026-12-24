/* plugin_common - shared helpers for the Cuphead menu plugin.
 * Based on GoldHEN/GoldHEN_Plugins_Repository common/plugin_common.c (MIT).
 * Notification code thanks to OSM (PS4-Notify). */
#include "plugin_common.h"
#include <Common.h>

/* Tried in order; every path that opens receives the log lines (the game
 * process may not be allowed to create files under /data/GoldHEN). */
static const char *const PLUGIN_LOG_PATHS[] = {
    "/data/GoldHEN/cuphead_prx.log",
    "/tmp/cuphead_prx.log",
    "/data/GoldHEN/plugins/cuphead_prx.log",
};
#define PLUGIN_LOG_N (sizeof(PLUGIN_LOG_PATHS) / sizeof(PLUGIN_LOG_PATHS[0]))

static FILE *s_logs[PLUGIN_LOG_N];
static int s_logs_opened;

void plugin_log_file(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    klog("%s", buf);

    if (!s_logs_opened) {
        s_logs_opened = 1;
        for (size_t i = 0; i < PLUGIN_LOG_N; i++)
            s_logs[i] = fopen(PLUGIN_LOG_PATHS[i], "a");
    }
    for (size_t i = 0; i < PLUGIN_LOG_N; i++) {
        if (s_logs[i]) {
            fputs(buf, s_logs[i]);
            fflush(s_logs[i]);
        }
    }
}

uint64_t get_time_ms(void)
{
    uint64_t freq = sceKernelGetProcessTimeCounterFrequency();
    if (!freq)
        return 0;
    return (sceKernelGetProcessTimeCounter() * 1000ULL) / freq;
}

void NotifyStatic(const char *IconUri, const char *text)
{
    OrbisNotificationRequest Buffer;
    final_printf("Notify text:\n%s\n", text);
    Buffer.type = NotificationRequest;
    Buffer.unk3 = 0;
    Buffer.useIconImageUri = 1;
    Buffer.targetId = -1;
    strcpy(Buffer.message, text);
    strcpy(Buffer.iconUri, IconUri);
    sceKernelSendNotificationRequest(0, &Buffer, sizeof(Buffer), 0);
}

void Notify(const char *IconUri, const char *FMT, ...)
{
    OrbisNotificationRequest Buffer;
    va_list args;
    va_start(args, FMT);
    vsprintf(Buffer.message, FMT, args);
    va_end(args);
    final_printf("Notify message:\n%s\n", Buffer.message);
    Buffer.type = NotificationRequest;
    Buffer.unk3 = 0;
    Buffer.useIconImageUri = 1;
    Buffer.targetId = -1;
    strcpy(Buffer.iconUri, IconUri);
    sceKernelSendNotificationRequest(0, &Buffer, sizeof(Buffer), 0);
}
