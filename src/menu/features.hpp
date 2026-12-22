#pragma once

#include <cstdint>

namespace Features {

// Estado persistente das opcoes ligadas pelo usuario.
struct Settings {
    // Jogador
    bool god_mode        = false;
    bool never_wanted    = false;
    bool super_jump      = false;
    bool fast_run        = false;
    bool fast_swim       = false;
    bool inf_stamina     = false;
    bool explosive_melee = false;
    bool invisible       = false;
    bool no_ragdoll      = false;

    // Armas
    bool inf_ammo        = false;
    bool no_reload       = false;
    bool explosive_ammo  = false;
    bool fire_ammo       = false;
    bool one_hit_kill    = false;
    bool rapid_fire      = false;
    bool teleport_gun    = false;
    bool delete_gun      = false;
    bool vehicle_gun     = false;

    // Veiculos
    bool veh_god_mode    = false;
    bool horn_boost      = false;
    bool rainbow_paint   = false;
    bool seatbelt        = false;
    bool no_veh_gravity  = false;
    bool speedometer     = false;
    bool spawn_inside    = true;
    bool spawn_maxed     = true;
    bool delete_prev_veh = false;

    // Mundo
    bool freeze_time     = false;
    int  gravity_index   = 0; // 0=Normal 1=Baixa 2=Lua 3=Zero
    int  timescale_index = 0; // 0=1.0x 1=0.5x 2=0.25x

    // Menu
    bool menu_sound = true;
    bool probe_overlay = true; // diagnostico de entrada desenhado na tela
};

Settings& GetSettings();

// Informacoes preenchidas na inicializacao (para a tela "Sobre").
struct PluginInfo {
    char     title_id[16] = {};
    char     game_version[8] = {};
    uintptr_t native_table = 0;
    int      natives_found = 0;
};
void SetPluginInfo(const PluginInfo& info);
const PluginInfo& GetPluginInfo();

// Chamado uma vez por frame (a partir do hook de script), com ou sem o
// menu aberto: aplica as opcoes ligadas e processa spawns pendentes.
void Tick();

// Desenha o submenu atual e executa as acoes selecionadas.
void RenderMenu();

// Desliga TODAS as modificacoes aplicadas (usado no unload e no
// "Resetar tudo" das Definicoes). Seguro de chamar com o jogador morto.
void ResetAll();

} // namespace Features
