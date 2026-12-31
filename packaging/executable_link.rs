//! Executable link policy shared by source executables and prebuilt SDK metadata.
#[path = "../crates/horizon-guest-stack/src/guest_stack_constants.rs"]
mod stack;

pub fn arguments(target_os: &str, target_env: &str) -> Vec<String> {
    let bytes = stack::GUEST_STACK_BYTES + stack::HOST_HEADROOM;
    match (target_os, target_env) {
        ("windows", "msvc") => vec![format!("/STACK:{bytes}")],
        ("windows", _) => vec![format!("-Wl,--stack,{bytes}")],
        ("macos", _) => vec![format!("-Wl,-stack_size,{bytes:#x}")],
        // iOS ignores -stack_size for the main thread (fixed ~1 MiB); the guest stack is
        // reserved on builder() threads instead (see horizon-guest-stack prepare()).
        _ => Vec::new(),
    }
}
