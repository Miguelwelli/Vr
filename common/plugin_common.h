/* plugin_common - shared helpers for the Cuphead menu plugin.
 * Based on GoldHEN/GoldHEN_Plugins_Repository common/plugin_common.h (MIT). */
#pragma once

#include "git_ver.h"
#include <Common.h>

#define GOLDHEN_PATH "/data/GoldHEN"

#define u8  uint8_t
#define u16 uint16_t
#define u32 uint32_t
#define u64 uint64_t
#define s8  int8_t
#define s16 int16_t
#define s32 int32_t
#define s64 int64_t
#define f32 float
#define f64 double
#define TEX_ICON_SYSTEM "cxml://psnotification/tex_icon_system"
#define MAX_PATH_ 260

#define attr_module_hidden __attribute__((weak)) __attribute__((visibility("hidden")))
#define attr_public __attribute__((visibility("default")))

#if (__FINAL__) == 1
#define BUILD_TYPE "(Release)"
#define debug_printf(a, args...)
#else
#define BUILD_TYPE "(Debug)"
#define debug_printf(a, args...) klog("[%s] (%s:%d) " a, __func__, __FILE__, __LINE__, ##args)
#endif

/* final_printf: writes to the kernel log (klog) AND appends a line to
 * /data/GoldHEN/cuphead_prx.log so plugin activity is visible even when
 * the kernel log is not being watched. */
void plugin_log_file(const char *fmt, ...);
#define final_printf(a, args...) plugin_log_file("(%s:%d) " a, __FILE__, __LINE__, ##args)
#define boot_ver() {                                                                                  \
    final_printf("Commit: %s Branch: %s Build: %i %s\n", GIT_COMMIT, GIT_VER, GIT_NUM, BUILD_TYPE);    \
    final_printf("Built: %s\n", BUILD_DATE);                                                           \
    final_printf("GoldHEN SDK Ver: 0x%08x\n", GOLDHEN_SDK_VERSION);                                    \
    final_printf("GoldHEN System SDK Ver: 0x%08x\n", sys_sdk_version());                               \
}

void NotifyStatic(const char *IconUri, const char *text);
void Notify(const char *IconUri, const char *FMT, ...);
uint64_t get_time_ms(void);

#define startsWith(str1, str2) (strncmp(str1, str2, __builtin_strlen(str2)) == 0)

/* expects a local variable named procInfo (struct proc_info) */
#define print_proc_info()                                                                          \
    {                                                                                              \
        final_printf("pid: %d name: %s\n", procInfo.pid, procInfo.name);                            \
        final_printf("titleid: %s version: %s base: 0x%lx\n", procInfo.titleid,                     \
                     procInfo.version, procInfo.base_address);                                      \
    }
