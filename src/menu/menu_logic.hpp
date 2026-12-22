#pragma once

#include <cstdint>

// Maquina de estado pura da navegacao do menu (sem dependencia de
// natives/PS4 - testavel no host). O desenho e o input ficam em
// menu_ui.cpp; aqui ficam so: submenu atual, pilha de volta, indice
// selecionado (com wrap), tema e combinacao de teclas escolhida.

enum class SubmenuId : int {
    Closed = 0,
    Main,
    Self,
    Weapons,
    Vehicles,
    VehicleSpawner,
    VehicleSpawnList,
    Teleport,
    World,
    Settings,
    About,
};

struct MenuLogicState {
    static constexpr int kMaxHistory = 8;
    static constexpr int kMaxVisibleDefault = 12;

    SubmenuId current = SubmenuId::Closed;
    SubmenuId history[kMaxHistory]{};
    int       history_depth = 0;

    int option_index  = 0;  // selecao atual dentro do submenu
    int option_count  = 0;  // preenchido a cada frame durante o desenho
    int max_visible   = kMaxVisibleDefault;

    int theme_index    = 0; // 0..3 (ver menu_ui.cpp)
    int keybind_index  = 0; // atalho extra: 0/1 = nenhum, 2 = Direita+Quadrado, 3 = R1+Quadrado (Touchpad e L1+Direita sao sempre ativos)
    int vehicle_cat    = 0;

    uint32_t frame_counter = 0;
    uint32_t last_nav_frame = 0;

    bool IsOpen() const { return current != SubmenuId::Closed; }

    void OpenRoot() {
        current = SubmenuId::Main;
        history_depth = 0;
        option_index = 0;
    }
    void Close() {
        current = SubmenuId::Closed;
        history_depth = 0;
        option_index = 0;
    }
    void OpenSubmenu(SubmenuId id) {
        if (history_depth < kMaxHistory) {
            history[history_depth++] = current;
        }
        current = id;
        option_index = 0;
    }
    void GoBack() {
        if (history_depth > 0) {
            current = history[--history_depth];
        } else {
            current = SubmenuId::Closed;
        }
        option_index = 0;
    }

    // Navegacao circular; `count` e o total de itens do submenu atual
    // detectado no frame anterior (0 = nada para navegar).
    void MoveDown(int count) {
        if (count <= 0) return;
        option_index = (option_index + 1) % count;
    }
    void MoveUp(int count) {
        if (count <= 0) return;
        option_index = (option_index - 1 + count) % count;
    }
    // Garante selecao valida depois que o desenho contou os itens.
    void ClampToCount(int count) {
        if (count <= 0) { option_index = 0; return; }
        if (option_index < 0) option_index = 0;
        if (option_index >= count) option_index = count - 1;
    }
};
