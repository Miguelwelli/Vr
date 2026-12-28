//! Stub Horizon engine ABI (see ../bridge for the real one and the shared
//! header). Everything is a safe no-op; `available()` is false so the
//! launcher keeps its honest "engine not embedded" status screen.
#![allow(unsafe_code)]

use std::ffi::{c_char, c_double, c_float, c_int, c_void};

type LogFn = unsafe extern "C" fn(*mut c_void, *const c_char);
type ProgressFn = unsafe extern "C" fn(*mut c_void, c_double);

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_available() -> bool {
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_start(
    _game_dir: *const c_char,
    _home_dir: *const c_char,
    _args: *const c_char,
    _exit_file: *const c_char,
    _logs_root: *const c_char,
    _cache_dir: *const c_char,
    _mods_dir: *const c_char,
    _mod_data_dir: *const c_char,
    _graphics_api: *const c_char,
    _refresh_rate: c_double,
) -> c_int {
    -1
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_exited() -> bool {
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_exit_code() -> c_int {
    0
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_command(_line: *const c_char) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_look(_dx: c_float, _dy: c_float) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_wheel(_lines: c_float) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_cursor(_x: c_float, _y: c_float) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_button(_button: c_int, _down: bool) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_set_scale(_x: c_float, _y: c_float) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_hotbar_slot(_x: c_float, _y: c_float) -> c_int {
    -1
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_is_captured() -> bool {
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_is_ready() -> bool {
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_compiling_mod() -> *const c_char {
    b"\0".as_ptr() as *const c_char
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_set_background(_background: bool) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_quit() {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_is_typing() -> bool {
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_field_bottom() -> c_float {
    0.0
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_field_top() -> c_float {
    0.0
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_hud_drag_start(_x: c_float, _y: c_float) -> bool {
    false
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_hud_drag_move(_x: c_float, _y: c_float, _done: bool) {}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_prepare_assemble(
    _facts_zip: *const c_char,
    _client_jar: *const c_char,
    _asset_index: *const c_char,
    _assets_dir: *const c_char,
    _output_dir: *const c_char,
    _ctx: *mut c_void,
    _log_fn: Option<LogFn>,
    _progress_fn: Option<ProgressFn>,
) -> c_int {
    1
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_prepare_sounds(
    _root: *const c_char,
    _minecraft_dir: *const c_char,
    _ctx: *mut c_void,
    _log_fn: Option<LogFn>,
) -> c_int {
    1
}
