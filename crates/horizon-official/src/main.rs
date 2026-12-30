//! The official game executable (docs/layers.md, "How a Horizon crate plugs in").
#![forbid(unsafe_code)]

/// The game identity marker for launcher imports, retained by `main`.
static GAME_IDENTITY: [u8; horizon_game::GAME_IDENTITY.len()] = horizon_game::GAME_IDENTITY;

fn main() {
    // Install the panic hook first, before any startup code can panic: on iOS stderr is
    // not captured, so a panic would otherwise close the app silently with no trace. The
    // hook writes the panic message and backtrace into Documents/horizon-boot.txt, which
    // the player can open in Files.
    horizon_boot_trace::install_panic_hook();
    horizon_boot_trace::checkpoint("main: start");
    horizon_game::prepare_main_stack();
    horizon_boot_trace::checkpoint("main: stack ready");
    std::hint::black_box(&GAME_IDENTITY);
    horizon_official::register();
    horizon_boot_trace::checkpoint("main: register done");
    horizon_game::main();
    horizon_boot_trace::checkpoint("main: horizon_game::main returned");
}
