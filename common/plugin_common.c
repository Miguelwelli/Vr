/* plugin_common - shared helpers for the Cuphead menu plugin.
 * Based on GoldHEN/GoldHEN_Plugins_Repository common/plugin_common.c (MIT).
 * Notification code thanks to OSM (PS4-Notify). */
#include "plugin_common.h"
#include <Common.h>

#define PLUGIN_LOG_PATH "/data/GoldHEN/cuphead_prx.log"

static FILE *s_logfile;

void plugin_log_file(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    klog("%s", buf);

    if (!s_logfile)
        s_logfile = fopen(PLUGIN_LOG_PATH, "a");
    if (s_logfile) {
        fputs(buf, s_logfile);
        fflush(s_logfile);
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
