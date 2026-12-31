//! The official game executable (docs/layers.md, "How a Horizon crate plugs in").
#![forbid(unsafe_code)]

mod boot_trace;

// Boot tracing is checkpoint-only: one line per startup stage to
// Documents/horizon-boot.txt, so a pre-log exit is visible on iOS.
// (cargo build runs light opt-level to stay under the runner memory limit on a cold cache).
/// The game identity marker for launcher imports, retained by `main`.
static GAME_IDENTITY: [u8; horizon_game::GAME_IDENTITY.len()] = horizon_game::GAME_IDENTITY;

fn main() {
    boot_trace::checkpoint("main: start");
    horizon_game::prepare_main_stack();
    boot_trace::checkpoint("main: stack ready");
    std::hint::black_box(&GAME_IDENTITY);
    horizon_official::register();
    boot_trace::checkpoint("main: register done");
    horizon_game::main();
    boot_trace::checkpoint("main: game main returned");
}
