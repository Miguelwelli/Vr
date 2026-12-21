#include "notify.hpp"

#include <cstdarg>
#include <cstdio>
#include <cstring>

#include <orbis/libkernel.h>

int NotifyText(const char* text) {
    if (!text || !*text) return -1;
    OrbisNotificationRequest req;
    std::memset(&req, 0, sizeof(req));
    req.type = NotificationRequest;
    req.targetId = -1;
    req.useIconImageUri = 1;
    std::snprintf(req.message, sizeof(req.message), "%s", text);
    std::snprintf(req.iconUri, sizeof(req.iconUri), "%s",
                  "cxml://psnotification/tex_icon_system");
    return sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

int NotifyFmt(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return NotifyText(buf);
}
