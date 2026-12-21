#pragma once

#include <cstdint>

#include "menu/menu_logic.hpp"

// UI em jogo desenhada com natives do GTA V (DRAW_RECT + texto).
// Roda dentro do thread de script do jogo, a partir do gancho em
// IS_PLAYER_ONLINE - e esse contexto que faz as natives de desenho
// aparecerem na tela.

namespace MenuUI {

using SubmenuId = ::SubmenuId;
using State = MenuLogicState;

struct Color {
    int r, g, b, a;
};

State& GetState();

// Chamado em main.cpp (plugin): pede o desligamento seguro do gancho.
void RequestPluginUnhook();

// Um tick por frame: le o controle, navega e (se aberto) desenha.
void Tick();

void OpenSubmenu(SubmenuId id);
void GoBack();

// Moldura do menu. BeginFrame zera a contagem; cada Option/Toggle/
// ListOption/SubmenuLink desenha uma linha; EndFrame desenha o
// cabecalho/rodape e limita o indice ao total real.
void BeginFrame(const char* title, const char* subtitle);
void EndFrame(const char* active_desc = nullptr);

bool Option(const char* label, const char* desc = nullptr);
bool Toggle(const char* label, bool& value, const char* desc = nullptr);
bool ListOption(const char* label, const char* const* items, int count, int& index, const char* desc = nullptr);
bool SubmenuLink(const char* label, SubmenuId target, const char* desc = nullptr);

// Mensagem temporaria no feed do GTA (canto superior) e texto livre.
void Toast(const char* msg);
void DrawText(const char* text, float x, float y, float scale, Color color, int font = 0, bool center = false, bool right_align = false);

} // namespace MenuUI
