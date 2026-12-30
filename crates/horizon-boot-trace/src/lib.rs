//! Boot diagnostics: a visible trace of where startup reaches before it stops.
//! On iOS the game's Documents folder is the one the player can open in Files, so
//! every checkpoint here lands in `Documents/horizon-boot.txt`, and a panic writes
//! its message and backtrace to the same place. This exists so a launch that stops
//! before logging is up can say where, instead of closing silently.
use std::io::Write;
use std::path::PathBuf;

static FILE: std::sync::OnceLock<PathBuf> = std::sync::OnceLock::new();

/// The file the trace writes to: the game's Documents folder on iOS, the current
/// directory elsewhere (the game has already entered its sandbox by the time the
/// checkpoints run).
fn path() -> PathBuf {
    *FILE.get_or_init(|| {
        #[cfg(target_os = "ios")]
        {
            if let Some(home) = std::env::var_os("HOME") {
                let documents = std::path::PathBuf::from(home).join("Documents");
                std::fs::create_dir_all(&documents).ok();
                return documents.join("horizon-boot.txt");
            }
        }
        std::env::current_dir()
            .unwrap_or_else(|_| PathBuf::from("."))
            .join("horizon-boot.txt")
    })
}

/// Record one checkpoint. Never fails the caller: diagnostics must not change startup.
pub fn checkpoint(message: &str) {
    if let Ok(mut file) = std::fs::OpenOptions::new()
        .create(true)
        .append(true)
        .open(path())
    {
        let _ = writeln!(file, "{}", message);
    }
}

/// Install the panic hook that names where a panic happened, in the trace file.
pub fn install_panic_hook() {
    use std::backtrace::BacktraceStatus;
    std::panic::set_hook(Box::new(|info| {
        let mut line = format!("PANIC: {}\n", info);
        let backtrace = std::backtrace::Backtrace::capture();
        match backtrace.status() {
            BacktraceStatus::Captured => line.push_str(&format!("{}\n", backtrace)),
            _ => line.push_str("(backtrace unavailable)\n"),
        }
        checkpoint(&line);
        eprintln!("{}", line);
    }));
}
