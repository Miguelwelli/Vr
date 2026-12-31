//! Visible startup tracing. On iOS stderr is not captured, so a launch that
//! stops before logging is up would close silently. Each checkpoint writes one
//! line to Documents/horizon-boot.txt (openable in Files) so the next launch
//! says how far startup got.
use std::io::Write;

fn trace_path() -> std::path::PathBuf {
    #[cfg(target_os = "ios")]
    {
        if let Some(home) = std::env::var_os("HOME") {
            return std::path::PathBuf::from(home)
                .join("Documents")
                .join("horizon-boot.txt");
        }
    }
    std::path::PathBuf::from("horizon-boot.txt")
}

/// Record one checkpoint. Never fails the caller: diagnostics must not change startup.
pub fn checkpoint(message: &str) {
    if let Ok(mut file) = std::fs::OpenOptions::new()
        .create(true)
        .append(true)
        .open(trace_path())
    {
        let _ = writeln!(file, "{}", message);
    }
}
