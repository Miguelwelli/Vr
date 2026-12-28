#ifndef POJARUSH_HORIZON_H
#define POJARUSH_HORIZON_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Pojarush_Test3 iOS: C ABI over the Horizon engine (Rust area) and over
// horizon-prepare's Java-free assembly. This is the exact twin of the
// Android app's HorizonBridge JNI surface (same names, same semantics);
// the stub build (PojarushHorizon.xcframework built without the engine
// sources) exports the same symbols with available() == false.
//
// Ownership: every `const char*` input is borrowed for the call only.
// `compiling_mod` returns a thread-local buffer valid until the next call
// on the same thread (copy it immediately).

typedef void (*PojarushLogFn)(void *ctx, const char *line);
typedef void (*PojarushProgressFn)(void *ctx, double fraction);

// True when this build carries the real engine (false in the stub build).
bool pojarush_horizon_available(void);

// Starts the game on a worker thread (the Android library's android_main
// twin). `args` is the U+001F-joined command line, as in
// HORIZON_ANDROID_ARGS. Nullable strings may be NULL (treated as empty).
// Environment (HOME=/home, HORIZON_HOME, POJARUSH_GAME_DIR,
// POJARUSH_EXIT_FILE, HORIZON_LOGS_ROOT, HORIZON_CACHE_DIR, TMPDIR,
// POJARUSH_MODS_DIR, POJARUSH_MOD_DATA_DIR, optional
// HORIZON_GRAPHICS_API / POJARUSH_REFRESH_RATE) is set process-wide before
// spawning, mirroring HorizonActivity's Os.setenv calls.
// Returns 0 started, 1 already started this process (the engine is
// one-shot per process on iOS, like the Android game's per-process
// activity), -1 unavailable or bad arguments.
int pojarush_horizon_start(const char *game_dir,
                           const char *home_dir,
                           const char *args,
                           const char *exit_file,
                           const char *logs_root,
                           const char *cache_dir,
                           const char *mods_dir,
                           const char *mod_data_dir,
                           const char *graphics_api,
                           double refresh_rate);

// Whether the game asked to end (finished() fired): Swift then hides the
// engine window, brings the launcher forward and reads `exit_file` / its
// `exit-reason` sibling, exactly like Android's HorizonActivity.
bool pojarush_horizon_exited(void);
int pojarush_horizon_exit_code(void);

// Overlay input (mirrors HorizonBridge natives).
void pojarush_horizon_command(const char *line);
void pojarush_horizon_look(float dx, float dy);
void pojarush_horizon_wheel(float lines);
void pojarush_horizon_cursor(float x, float y);
void pojarush_horizon_button(int button, bool down);
void pojarush_horizon_set_scale(float x, float y);
int pojarush_horizon_hotbar_slot(float x, float y);
bool pojarush_horizon_is_captured(void);
bool pojarush_horizon_is_ready(void);
const char *pojarush_horizon_compiling_mod(void);
void pojarush_horizon_set_background(bool background);
void pojarush_horizon_quit(void);
bool pojarush_horizon_is_typing(void);
float pojarush_horizon_field_bottom(void);
float pojarush_horizon_field_top(void);
bool pojarush_horizon_hud_drag_start(float x, float y);
void pojarush_horizon_hud_drag_move(float x, float y, bool done);

// horizon-prepare without Java: assemble prepared resources from the
// published facts archive + the player's own pinned client jar and asset
// store (docs/prepare-without-java.md upstream). Synchronous on the
// calling thread; progress/log callbacks may arrive from it directly.
// `assets_dir` may be NULL (store taken from the index's place).
// Returns 0 on success, 1 on failure (the error is reported via log_fn).
int pojarush_prepare_assemble(const char *facts_zip,
                              const char *client_jar,
                              const char *asset_index,
                              const char *assets_dir,
                              const char *output_dir,
                              void *ctx,
                              PojarushLogFn log_fn,
                              PojarushProgressFn progress_fn);

// Copies the pinned version's sounds from the asset store in
// `minecraft_dir` into the prepared resources under `root`
// (horizon-prepare's `sounds` step). Returns 0 on success, 1 on failure.
int pojarush_prepare_sounds(const char *root,
                            const char *minecraft_dir,
                            void *ctx,
                            PojarushLogFn log_fn);

#ifdef __cplusplus
}
#endif

#endif // POJARUSH_HORIZON_H
