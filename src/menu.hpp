#pragma once

namespace MenuUi {

// Called once per rendered frame from the game script thread
// (see the IS_PLAYER_ONLINE tick hook in main.cpp).
void Tick();

// Set by the "Descarregar plugin" option; consumed by the tick hook,
// which restores the original native handler before returning.
void RequestUnload();

} // namespace MenuUi
