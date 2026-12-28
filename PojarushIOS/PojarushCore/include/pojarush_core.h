#ifndef POJARUSH_CORE_H
#define POJARUSH_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/// Version of the native core ("<major>.<minor>.<patch>").
/// The returned string is owned by the caller: release it with pojarush_free_string.
char *pojarush_version(void);

/// Mojang offline UUID for a player name:
/// UUIDv3 (MD5) of "OfflinePlayer:<name>", formatted with dashes, lowercase.
/// Returns NULL for a NULL or non-UTF-8 name. Caller frees with pojarush_free_string.
char *pojarush_offline_uuid(const char *name);

/// Validates a Pojarush control-layout JSON document.
/// Returns NULL when the layout is acceptable, otherwise a malloc'd message
/// describing the first problem found (caller frees with pojarush_free_string).
char *pojarush_controls_error(const char *json);

/// Frees a string returned by any function above. NULL is a no-op.
void pojarush_free_string(char *s);

#ifdef __cplusplus
}
#endif

#endif /* POJARUSH_CORE_H */
