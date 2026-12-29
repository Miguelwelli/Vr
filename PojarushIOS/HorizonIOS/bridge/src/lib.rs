//! Pojarush_Test3's iOS library: the SwiftUI launcher calls
//! `pojarush_horizon_start` (the twin of Android's `android_main`) and talks
//! to the running game through the same bridge state the Android overlay
//! uses (`horizon_client::android`, compiled for iOS by the launcher patch
//! in ../patches/horizon-client-ios.patch). Resource preparation uses
//! horizon-prepare's Java-free `assemble`/`sounds` steps in-process.
//!
//! Lifecycle notes (iOS-specific):
//! - The game runs on a worker thread; winit (patched, see
//!   ../patches/winit-ios-embed.patch) registers its handler with the
//!   already-running UIKit run loop instead of calling UIApplicationMain.
//! - `finished()` cannot `_exit` the process (the launcher owns it): the
//!   EXIT hook records the exit, asks the game threads to stop, and parks
//!   the calling thread forever (the Android `_exit` contract: no static
//!   destructors while driver threads hold mutexes). Swift polls
//!   `pojarush_horizon_exited`, hides the engine window and returns to the
//!   launcher. The engine is one-shot per process (winit allows one event
//!   loop); relaunching the app starts it again.
#![allow(unsafe_code)]

use horizon_client::android::{self, Input};
use std::ffi::{c_char, c_double, c_float, c_int, c_void, CStr};
use std::path::PathBuf;
use std::sync::atomic::{AtomicBool, AtomicI32, Ordering};

type LogFn = unsafe extern "C" fn(*mut c_void, *const c_char);
type ProgressFn = unsafe extern "C" fn(*mut c_void, c_double);

static STARTED: AtomicBool = AtomicBool::new(false);
static EXITED: AtomicBool = AtomicBool::new(false);
static EXIT_CODE: AtomicI32 = AtomicI32::new(0);

/// Ends the game's start without running static destructors: records the
/// exit for the launcher and parks forever (see module docs).
fn exit_hook(code: i32) -> ! {
    EXIT_CODE.store(code, Ordering::Relaxed);
    EXITED.store(true, Ordering::Relaxed);
    horizon_threads::request_stop();
    loop {
        std::thread::park();
    }
}

/// Where panic reports go (beside the exit file), for the launcher to show
/// after an engine crash instead of dying with the game.
static CRASH_LOG: std::sync::OnceLock<PathBuf> = std::sync::OnceLock::new();

fn append_crash_log(text: &str) {
    if let Some(path) = CRASH_LOG.get() {
        use std::io::Write;
        if let Ok(mut f) = std::fs::OpenOptions::new().create(true).append(true).open(path) {
            let _ = writeln!(f, "{text}");
        }
    }
}

/// Logs every engine panic (thread, location, payload, backtrace) to the
/// crash file. Panics still unwind from here; the game thread's catch
/// below turns its own into a recorded launcher exit.
fn install_panic_hook() {
    let previous = std::panic::take_hook();
    std::panic::set_hook(Box::new(move |info| {
        let thread = std::thread::current();
        let name = thread.name().unwrap_or("<unnamed>").to_string();
        let location = info
            .location()
            .map(|l| format!("{}:{}:{}", l.file(), l.line(), l.column()))
            .unwrap_or_else(|| "<unknown>".to_string());
        let payload = info
            .payload()
            .downcast_ref::<&str>()
            .map(|s| (*s).to_string())
            .or_else(|| info.payload().downcast_ref::<String>().cloned())
            .unwrap_or_else(|| "<non-string payload>".to_string());
        let backtrace = std::backtrace::Backtrace::force_capture();
        append_crash_log(&format!(
            "PANIC thread={name} at {location}: {payload}\n{backtrace}"
        ));
        previous(info);
    }));
}

fn text(ptr: *const c_char) -> String {
    if ptr.is_null() {
        return String::new();
    }
    // SAFETY: the Swift caller passes NUL-terminated UTF-8 for the call.
    unsafe { CStr::from_ptr(ptr) }.to_string_lossy().into_owned()
}

fn set_env(key: &str, value: &str) {
    // SAFETY: single-threaded at start time (before the game thread spawns);
    // setenv is the same mechanism HorizonActivity uses on Android.
    unsafe { std::env::set_var(key, value) };
}

/// The engine's identity mark, as the desktop executable keeps it (also
/// keeps the symbol reachable in the static archive).
#[used]
static GAME_IDENTITY: [u8; horizon_game::GAME_IDENTITY.len()] = horizon_game::GAME_IDENTITY;

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_available() -> bool {
    true
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_start(
    game_dir: *const c_char,
    home_dir: *const c_char,
    args: *const c_char,
    exit_file: *const c_char,
    logs_root: *const c_char,
    cache_dir: *const c_char,
    mods_dir: *const c_char,
    mod_data_dir: *const c_char,
    graphics_api: *const c_char,
    refresh_rate: c_double,
) -> c_int {
    let game_dir = text(game_dir);
    if game_dir.is_empty() {
        return -1;
    }
    if STARTED.swap(true, Ordering::SeqCst) {
        return 1;
    }
    let home_dir = text(home_dir);
    let args = text(args);
    let exit_file = text(exit_file);
    let logs_root = text(logs_root);
    let cache_dir = text(cache_dir);
    let mods_dir = text(mods_dir);
    let mod_data_dir = text(mod_data_dir);
    let graphics_api = text(graphics_api);

    // The launcher's environment, mirroring HorizonActivity's setenv calls.
    set_env("HORIZON_ANDROID_ARGS", &args);
    set_env("POJARUSH_GAME_DIR", &game_dir);
    set_env("POJARUSH_EXIT_FILE", &exit_file);
    set_env("HORIZON_HOME", &home_dir);
    set_env("HOME", &home_dir);
    set_env("HORIZON_LOGS_ROOT", if logs_root.is_empty() { &game_dir } else { &logs_root });
    set_env("HORIZON_KEEP_LOG", "1");
    if !cache_dir.is_empty() {
        set_env("HORIZON_CACHE_DIR", &cache_dir);
        set_env("TMPDIR", &cache_dir);
    }
    if !mods_dir.is_empty() {
        set_env("POJARUSH_MODS_DIR", &mods_dir);
    }
    if !mod_data_dir.is_empty() {
        set_env("POJARUSH_MOD_DATA_DIR", &mod_data_dir);
    }
    if !graphics_api.is_empty() && graphics_api != "auto" {
        set_env("HORIZON_GRAPHICS_API", &graphics_api);
    }
    if refresh_rate >= 20.0 {
        set_env("POJARUSH_REFRESH_RATE", &refresh_rate.to_string());
    }

    let _ = android::EXIT.set(exit_hook);
    let _ = CRASH_LOG.set(
        PathBuf::from(&exit_file)
            .parent()
            .map(|d| d.join("crash.log"))
            .unwrap_or_else(|| PathBuf::from("crash.log")),
    );
    install_panic_hook();

    // horizon_guest_stack::builder() sizes the thread at
    // GUEST_STACK_BYTES + HOST_HEADROOM (136 MiB): horizon-guest-stack
    // refuses smaller stacks, and a 128 MiB thread made prepare_main
    // exit the whole launcher process on tap-to-play.
    let spawned = horizon_guest_stack::builder()
        .name("pojarush-horizon".to_string())
        .spawn(move || {
            let _ = std::fs::create_dir_all(&game_dir);
            let _ = std::env::set_current_dir(&game_dir);
            if horizon_platform::hooks::register(&horizon_friends::game::HOOKS).is_err() {
                log::warn!("Horizon: invite codes can't be joined");
            }
            // A panic must end the session, not the app: record it like
            // finished() (Swift polls EXITED and returns to the launcher
            // with the crash log), then park like the Android _exit.
            let run = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                horizon_game::run_main(|| horizon_game::main());
            }));
            match run {
                Ok(()) => android::finished(0),
                Err(_) => {
                    append_crash_log("game thread unwound after panic; session ended");
                    exit_hook(1)
                }
            }
        });
    match spawned {
        Ok(_) => 0,
        Err(_) => {
            STARTED.store(false, Ordering::SeqCst);
            -1
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_exited() -> bool {
    EXITED.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_exit_code() -> c_int {
    EXIT_CODE.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_command(line: *const c_char) {
    let line = text(line);
    if !line.trim().is_empty() {
        android::push(Input::Command(line));
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_look(dx: c_float, dy: c_float) {
    android::push(Input::Look(f64::from(dx), f64::from(dy)));
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_wheel(lines: c_float) {
    android::push(Input::Wheel(lines));
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_cursor(x: c_float, y: c_float) {
    android::push(Input::Cursor(f64::from(x), f64::from(y)));
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_button(button: c_int, down: bool) {
    android::push(Input::Button(button.clamp(0, 2) as u8, down));
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_set_scale(x: c_float, y: c_float) {
    android::set_scale(f64::from(x), f64::from(y));
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_hotbar_slot(x: c_float, y: c_float) -> c_int {
    android::hotbar_slot(f64::from(x), f64::from(y))
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_is_captured() -> bool {
    android::CAPTURED.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_is_ready() -> bool {
    android::ready()
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_compiling_mod() -> *const c_char {
    // v1 ships without the code-mod runtime, so no mod is ever compiling;
    // keep the Android surface (the loading screen reads it as text).
    b"\0".as_ptr() as *const c_char
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_set_background(background: bool) {
    android::BACKGROUND.store(background, Ordering::Relaxed);
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_quit() {
    android::quit();
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_is_typing() -> bool {
    android::TYPING.load(Ordering::Relaxed)
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_field_bottom() -> c_float {
    f32::from_bits(android::FIELD.load(Ordering::Relaxed))
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_field_top() -> c_float {
    f32::from_bits(android::FIELD_TOP.load(Ordering::Relaxed))
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_hud_drag_start(x: c_float, y: c_float) -> bool {
    android::hud_drag_start(f64::from(x), f64::from(y))
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_horizon_hud_drag_move(x: c_float, y: c_float, done: bool) {
    android::hud_drag_move(f64::from(x), f64::from(y), done);
}

// MARK: - horizon-prepare (Java-free assemble + sounds)

struct Callbacks {
    ctx: usize,
    log_fn: Option<LogFn>,
    progress_fn: Option<ProgressFn>,
}

impl Callbacks {
    fn log(&self, line: &str) {
        let Some(log_fn) = self.log_fn else { return };
        let Ok(c) = std::ffi::CString::new(line) else { return };
        // SAFETY: ctx is the caller's opaque pointer, passed back verbatim;
        // the closure is synchronous with the call that owns the context.
        unsafe { log_fn(self.ctx as *mut c_void, c.as_ptr()) };
    }

    fn progress(&self, fraction: f32) {
        let Some(progress_fn) = self.progress_fn else { return };
        // SAFETY: as above.
        unsafe { progress_fn(self.ctx as *mut c_void, f64::from(fraction)) };
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_prepare_assemble(
    facts_zip: *const c_char,
    client_jar: *const c_char,
    asset_index: *const c_char,
    assets_dir: *const c_char,
    output_dir: *const c_char,
    ctx: *mut c_void,
    log_fn: Option<LogFn>,
    progress_fn: Option<ProgressFn>,
) -> c_int {
    let callbacks = Callbacks { ctx: ctx as usize, log_fn, progress_fn };
    let assets_dir_text = text(assets_dir);
    let facts_buf = PathBuf::from(text(facts_zip));
    let client_buf = PathBuf::from(text(client_jar));
    let index_buf = PathBuf::from(text(asset_index));
    let assets_buf = PathBuf::from(&assets_dir_text);
    let sources = horizon_prepare::facts::Sources {
        facts: &facts_buf,
        client_jar: &client_buf,
        asset_index: &index_buf,
        assets_dir: if assets_dir_text.is_empty() { None } else { Some(&assets_buf) },
    };
    let out = PathBuf::from(text(output_dir));
    let log = |line: &str| callbacks.log(line);
    let progress = |fraction: f32| callbacks.progress(fraction);
    match horizon_prepare::facts::assemble(&sources, &out, &log, &progress) {
        Ok(_) => 0,
        Err(error) => {
            callbacks.log(&format!("error: {error}"));
            1
        }
    }
}

#[unsafe(no_mangle)]
pub extern "C" fn pojarush_prepare_sounds(
    root: *const c_char,
    minecraft_dir: *const c_char,
    ctx: *mut c_void,
    log_fn: Option<LogFn>,
) -> c_int {
    let callbacks = Callbacks { ctx: ctx as usize, log_fn, progress_fn: None };
    let minecraft = text(minecraft_dir);
    let root_buf = PathBuf::from(text(root));
    let minecraft_buf = PathBuf::from(&minecraft);
    let log = |line: &str| callbacks.log(line);
    match horizon_prepare::sounds(
        &root_buf,
        if minecraft.is_empty() { None } else { Some(&minecraft_buf) },
        &log,
    ) {
        Ok(_) => 0,
        Err(error) => {
            callbacks.log(&format!("error: {error}"));
            1
        }
    }
}
