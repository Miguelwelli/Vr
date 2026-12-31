//! Executable link policy shared by source executables and prebuilt SDK metadata.
#[path = "../crates/horizon-guest-stack/src/guest_stack_constants.rs"]
mod stack;

pub fn arguments(target_os: &str, target_env: &str) -> Vec<String> {
    let bytes = stack::GUEST_STACK_BYTES + stack::HOST_HEADROOM;
    match (target_os, target_env) {
        ("windows", "msvc") => vec![format!("/STACK:{bytes}")],
        ("windows", _) => vec![format!("-Wl,--stack,{bytes}")],
        ("macos", _) => vec![format!("-Wl,-stack_size,{bytes:#x}")],
        // ld64, the linker for iOS too, sizes the main thread's stack with the same flag.
        // Without it the main thread keeps iOS's default (~1 MiB) and the game's
        // `prepare_main_stack()` refuses to start before it creates any file.
        ("ios", _) => vec![format!("-Wl,-stack_size,{bytes:#x}")],
        _ => Vec::new(),
    }
}
