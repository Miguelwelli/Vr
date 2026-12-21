#pragma once
// PS4 system notifications (the little pop-ups from the dashboard).

// Both return the sceKernelSendNotificationRequest result (0 = accepted).
int NotifyText(const char* text);
int NotifyFmt(const char* fmt, ...);
