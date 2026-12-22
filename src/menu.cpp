// ---------------------------------------------------------------------------
// In-game menu (VR Menu) for GTA V PS4 1.00 -- GoldHEN plugin
//
// Everything here runs on the game's script thread, called once per frame
// from the IS_PLAYER_ONLINE detour (see main.cpp), which is the same place
// classic PS4 1.00 menus hooked to draw with DRAW_RECT / text natives.
//
// Controls (PS4 control IDs, group 0):
//   Open menu : D-Pad Right + Square       (just pressed, same frame)
//   Navigate  : D-Pad Up / Down
//   Value     : D-Pad Left / Right
//   Confirm   : Cross (X)
//   Back/Close: Circle (O)
//
// Story Mode only. This build intentionally has no network features:
// GTA V 1.00 predates GTA Online on PS4, and modding online accounts
// would put the console/account at risk of a ban.
// ---------------------------------------------------------------------------

#include "menu.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "natives.hpp"
#include "notify.hpp"

volatile bool g_requestUnload = false;

namespace MenuUi {
namespace {

using namespace Natives;
using Invoker::Vector3;

// ---------------------------------------------------------------- mods state
struct Mods {
    // Player
    bool godMode = false;
    bool invisible = false;
    bool neverWanted = false;
    bool noRagdoll = false;
    bool superJump = false;
    bool fastRun = false;
    bool fastSwim = false;
    bool explosiveMelee = false;
    // Weapons
    bool infiniteAmmoClip = false;
    bool explosiveAmmo = false;
    bool fireAmmo = false;
    bool oneHitKill = false;
    // Vehicles
    bool vehicleGod = false;
    bool rainbowPaint = false;
    bool deletePreviousVehicle = true;
    bool enterSpawnedVehicle = true;
    // World
    bool freezeClock = false;
    int gravityIdx = 0;     // 0 normal, 1 low, 2 moon, 3 zero
    int weatherIdx = 0;
    int timeScaleIdx = 0;   // 1.0x / 0.5x / 0.25x / 0.1x
    // Menu
    bool sounds = true;
};

Mods g_mods;

const char* const kGravityLabels[] = {"Normal", "Baixa", "Lua", "Zero"};
const char* const kWeatherLabels[] = {
    "EXTRASUNNY", "CLEAR", "NEUTRAL", "SMOG", "FOGGY",
    "OVERCAST", "RAIN", "THUNDER", "CLEARING",
};
const char* const kTimeScaleLabels[] = {"1.0x", "0.5x", "0.25x", "0.1x"};
const float kTimeScaleValues[] = {1.0f, 0.5f, 0.25f, 0.1f};

struct ModelEntry { const char* label; const char* model; };

// Base-game (1.00) weapons. Model names are hashed by the game itself
// (GET_HASH_KEY), so no per-version hash table is hardcoded.
const ModelEntry kWeapons[] = {
    {"Pistola",            "weapon_pistol"},
    {"Pistola de combate", "weapon_combatpistol"},
    {"AP Pistol",          "weapon_appistol"},
    {"Pistol .50",         "weapon_pistol50"},
    {"Micro SMG",          "weapon_microsmg"},
    {"SMG",                "weapon_smg"},
    {"SMG de assalto",     "weapon_assaultsmg"},
    {"Fuzil de assalto",   "weapon_assaultrifle"},
    {"Carabina",           "weapon_carbinerifle"},
    {"Fuzil avancado",     "weapon_advancedrifle"},
    {"Metralhadora (MG)",  "weapon_mg"},
    {"MG de combate",      "weapon_combatmg"},
    {"Escopeta",           "weapon_pumpshotgun"},
    {"Escopeta serrada",   "weapon_sawnoffshotgun"},
    {"Escopeta de assalto","weapon_assaultshotgun"},
    {"Sniper",             "weapon_sniperrifle"},
    {"Sniper pesado",      "weapon_heavysniper"},
    {"Lanca-granadas",     "weapon_grenadelauncher"},
    {"RPG",                "weapon_rpg"},
    {"Minigun",            "weapon_minigun"},
    {"Granada",            "weapon_grenade"},
    {"Bomba adesiva",      "weapon_stickybomb"},
    {"Granada de fumaca",  "weapon_smokegrenade"},
    {"Coquetel molotov",   "weapon_molotov"},
    {"Galao de gasolina",  "weapon_petrolcan"},
    {"Extintor",           "weapon_fireextinguisher"},
    {"Faca",               "weapon_knife"},
    {"Cacetete",           "weapon_nightstick"},
    {"Martelo",            "weapon_hammer"},
    {"Bastao de beisebol", "weapon_bat"},
    {"Pe-de-cabra",        "weapon_crowbar"},
};

// Base-game (1.00) vehicles: everything here shipped on the disc.
// Anything injected from a later update/DLC is filtered out at spawn
// time by IS_MODEL_IN_CDIMAGE / IS_MODEL_A_VEHICLE.
const ModelEntry kVehicles[] = {
    {"Adder",         "adder"},
    {"Turismo R",     "turismo"},
    {"Zentorno",      "zentorno"},
    {"Infernus",      "infernus"},
    {"Entity XF",     "entityxf"},
    {"Cheetah",       "cheetah"},
    {"Vacca",         "vacca"},
    {"Bullet",        "bullet"},
    {"Voltic",        "voltic"},
    {"Comet",         "comet"},
    {"Buffalo",       "buffalo"},
    {"Sultan",        "sultan"},
    {"Dune",          "dune"},
    {"Bifta",         "bifta"},
    {"Police Cruiser","police"},
    {"FIB Buffalo",   "fbi2"},
    {"Rhino (tanque)","rhino"},
    {"Buzzard",       "buzzard"},
    {"Lazer",         "lazer"},
    {"Maverick",      "maverick"},
    {"Sanchez",       "sanchez"},
    {"Bati 801",      "bati"},
    {"PCJ-600",       "pcj"},
    {"Daemon",        "daemon"},
};

struct TimePreset { const char* label; int h, m, s; };
const TimePreset kTimePresets[] = {
    {"Manha (09:00)",   9,  0, 0},
    {"Meio-dia",       12,  0, 0},
    {"Entardecer",     18, 30, 0},
    {"Por do sol",     19, 30, 0},
    {"Meia-noite",      0,  0, 0},
};

// ------------------------------------------------------------- pending spawn
struct PendingSpawn {
    bool active = false;
    bool validModel = false;
    uint32_t model = 0;
    int waitedFrames = 0;
    int vehicleIdx = -1;
};
PendingSpawn g_pending;
Vehicle g_lastSpawned = 0;

// ------------------------------------------------------------------ options
enum class MenuId { Main, Player, Weapons, Vehicles, VehicleSpawn,
                    Teleport, World, Settings };

enum class OptKind { Action, Toggle, List, Submenu, Info };

using ActionFn = void (*)(int);

struct Option {
    const char* label = "";
    char right[32] = "";
    OptKind kind = OptKind::Info;
    bool* toggle = nullptr;
    int* listIndex = nullptr;
    const char* const* listLabels = nullptr;
    int listCount = 0;
    ActionFn listApply = nullptr;   // called after the list value changes
    ActionFn action = nullptr;      // called on Cross (Action/List)
    int actionArg = 0;
    MenuId submenu = MenuId::Main;
};

constexpr int kMaxOptions = 40;
constexpr int kMaxVisible = 12;

struct MenuState {
    bool open = false;
    MenuId stack[8] = {MenuId::Main};
    int depth = 0;
    int selected[8] = {0};
    int scroll[8] = {0};
};
MenuState g_menu;
int g_comboCooldown = 0; // frames restantes apos abrir/fechar (debounce)

void PlaySound(const char* name) {
    if (g_mods.sounds) PLAY_SOUND_FRONTEND(name);
}
void PlayNav()   { PlaySound("NAV_UP_DOWN"); }
void PlayYes()   { PlaySound("YES"); }
void PlayBack()  { PlaySound("BACK"); }
void PlaySelect(){ PlaySound("SELECT"); }

// ------------------------------------------------------------------- actions
Ped PlayerPed() { return PLAYER_PED_ID(); }

void ActHeal(int) {
    Ped ped = PlayerPed();
    if (!ped) return;
    int maxHp = GET_ENTITY_MAX_HEALTH(ped);
    if (maxHp > 0) SET_ENTITY_HEALTH(ped, maxHp);
    SET_PED_ARMOUR(ped, 100);
    NotifyText("VR Menu: Vida e colete restaurados.");
}

void ActClearWanted(int) {
    Player p = PLAYER_ID();
    SET_PLAYER_WANTED_LEVEL(p, 0, true);
    CLEAR_PLAYER_WANTED_LEVEL(p);
    NotifyText("VR Menu: Procurado limpo.");
}

void ActGiveAllWeapons(int) {
    Ped ped = PlayerPed();
    if (!ped) return;
    for (const auto& w : kWeapons) {
        Hash h = GET_HASH_KEY(w.model);
        GIVE_DELAYED_WEAPON_TO_PED(ped, h, 9999, false);
    }
    NotifyText("VR Menu: Todas as armas adicionadas.");
}

void ActGiveWeapon(int idx) {
    Ped ped = PlayerPed();
    if (!ped || idx < 0 || idx >= (int)(sizeof(kWeapons) / sizeof(kWeapons[0]))) return;
    Hash h = GET_HASH_KEY(kWeapons[idx].model);
    GIVE_DELAYED_WEAPON_TO_PED(ped, h, 9999, true);
    NotifyText("VR Menu: Arma recebida.");
}

Vehicle CurrentVehicle(Ped ped) {
    return IS_PED_IN_ANY_VEHICLE(ped) ? GET_VEHICLE_PED_IS_USING(ped) : 0;
}

void ActRepairVehicle(int) {
    Vehicle v = CurrentVehicle(PlayerPed());
    if (!v) { NotifyText("VR Menu: Voce nao esta em um veiculo."); return; }
    SET_VEHICLE_FIXED(v);
    SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
    NotifyText("VR Menu: Veiculo reparado e lavado.");
}

void ActMaxUpgradeVehicle(int) {
    Vehicle v = CurrentVehicle(PlayerPed());
    if (!v) { NotifyText("VR Menu: Voce nao esta em um veiculo."); return; }
    SET_VEHICLE_MOD_KIT(v, 0);
    // modTypes: 11 engine, 12 brakes, 13 transmission, 15 suspension,
    // 16 armour, 17 turbo (toggle), 18 xenon (toggle)
    const int types[] = {11, 12, 13, 15, 16};
    for (int t : types) {
        int n = GET_NUM_VEHICLE_MODS(v, t);
        if (n > 0) SET_VEHICLE_MOD(v, t, n - 1, false);
    }
    SET_VEHICLE_MOD(v, 17, 1, false); // turbo on
    SET_VEHICLE_MOD(v, 18, 1, false); // xenon on
    NotifyText("VR Menu: Upgrades maximos aplicados.");
}

void ActDeleteVehicle(int) {
    Vehicle v = CurrentVehicle(PlayerPed());
    if (!v) { NotifyText("VR Menu: Voce nao esta em um veiculo."); return; }
    DELETE_VEHICLE(&v);
    NotifyText("VR Menu: Veiculo excluido.");
}

void ActSpawnVehicle(int idx) {
    if (idx < 0 || idx >= (int)(sizeof(kVehicles) / sizeof(kVehicles[0]))) return;
    Hash model = GET_HASH_KEY(kVehicles[idx].model);
    if (!IS_MODEL_IN_CDIMAGE(model) || !IS_MODEL_A_VEHICLE(model)) {
        NotifyFmt("VR Menu: '%s' nao existe no GTA V 1.00.", kVehicles[idx].label);
        return;
    }
    g_pending.active = true;
    g_pending.validModel = true;
    g_pending.model = model;
    g_pending.waitedFrames = 0;
    g_pending.vehicleIdx = idx;
}

void TickPendingSpawn(Ped ped) {
    if (!g_pending.active || !ped) return;
    if (!HAS_MODEL_LOADED(g_pending.model)) {
        if (++g_pending.waitedFrames > 600) {
            g_pending.active = false;
            NotifyText("VR Menu: Tempo esgotado carregando o veiculo.");
            return;
        }
        REQUEST_MODEL(g_pending.model);
        return;
    }
    Vector3 c = GET_ENTITY_COORDS(ped, true);
    Vector3 f = GET_ENTITY_FORWARD_VECTOR(ped);
    float heading = GET_ENTITY_HEADING(ped);
    const float dist = 4.0f;
    if (g_mods.deletePreviousVehicle && g_lastSpawned &&
        DOES_ENTITY_EXIST(g_lastSpawned)) {
        DELETE_VEHICLE(&g_lastSpawned);
        g_lastSpawned = 0;
    }
    Vehicle veh = CREATE_VEHICLE(g_pending.model,
                                 c.x + f.x * dist, c.y + f.y * dist, c.z + 1.0f,
                                 heading, false, false);
    SET_MODEL_AS_NO_LONGER_NEEDED(g_pending.model);
    g_pending.active = false;
    if (!DOES_ENTITY_EXIST(veh)) {
        NotifyText("VR Menu: Falha ao criar o veiculo.");
        return;
    }
    g_lastSpawned = veh;
    if (g_mods.enterSpawnedVehicle) SET_PED_INTO_VEHICLE(ped, veh, -1);
    NotifyFmt("VR Menu: %s spawnado!", kVehicles[g_pending.vehicleIdx].label);
}

void ActTeleportWaypoint(int) {
    Ped ped = PlayerPed();
    if (!ped) return;
    Blip blip = GET_FIRST_BLIP_INFO_ID(8); // sprite 8 = waypoint
    if (!DOES_BLIP_EXIST(blip)) {
        NotifyText("VR Menu: Nenhum marcador no mapa.");
        return;
    }
    Vector3 c = GET_BLIP_INFO_ID_COORD(blip);
    float groundZ = c.z;
    const float tries[] = {1000.0f, 500.0f, 250.0f, 100.0f};
    for (float z : tries) {
        if (GET_GROUND_Z_FOR_3D_COORD(c.x, c.y, z, &groundZ)) break;
    }
    SET_ENTITY_COORDS_NO_OFFSET(ped, c.x, c.y, groundZ + 1.0f);
    NotifyText("VR Menu: Teleportado para o marcador.");
}

void ActTeleportForward(int meters) {
    Ped ped = PlayerPed();
    if (!ped) return;
    Vector3 c = GET_ENTITY_COORDS(ped, true);
    Vector3 f = GET_ENTITY_FORWARD_VECTOR(ped);
    float x = c.x + f.x * (float)meters;
    float y = c.y + f.y * (float)meters;
    float groundZ = c.z;
    if (!GET_GROUND_Z_FOR_3D_COORD(x, y, c.z + 50.0f, &groundZ)) {
        groundZ = c.z;
    }
    SET_ENTITY_COORDS_NO_OFFSET(ped, x, y, groundZ + 1.0f);
    NotifyFmt("VR Menu: +%dm para frente.", meters);
}

void ActSetTime(int idx) {
    if (idx < 0 || idx >= (int)(sizeof(kTimePresets) / sizeof(kTimePresets[0]))) return;
    const auto& t = kTimePresets[idx];
    PAUSE_CLOCK(false);
    SET_CLOCK_TIME(t.h, t.m, t.s);
    NotifyFmt("VR Menu: Horario -> %s", t.label);
}

void ActApplyWeather(int idx) {
    if (idx < 0 || idx >= (int)(sizeof(kWeatherLabels) / sizeof(kWeatherLabels[0]))) return;
    SET_WEATHER_TYPE_NOW_PERSIST(kWeatherLabels[idx]);
}

void ActApplyGravity(int idx) {
    if (idx < 0 || idx > 3) return;
    SET_GRAVITY_LEVEL(idx);
}

void ActResetMods(int) {
    g_mods = Mods{};
    SET_GRAVITY_LEVEL(0);
    PAUSE_CLOCK(false);
    SET_TIME_SCALE(1.0f);
    Ped ped = PlayerPed();
    if (ped) {
        SET_PLAYER_INVINCIBLE(PLAYER_ID(), false);
        SET_ENTITY_VISIBLE(ped, true);
        SET_PED_CAN_RAGDOLL(ped, true);
    }
    NotifyText("VR Menu: Todos os mods desativados.");
}

void ActUnloadPlugin(int) { g_requestUnload = true; }

void ActInfo(int) {
    NotifyText("VR Menu v1.2.4 | GTA V 1.00/1.05 (CUSA00411/419/880)\n"
               "Story Mode offline. Segure Direita + Quadrado.");
}

// --------------------------------------------------------------- per-frame loops
void ApplyLoops(int frame) {
    Player player = PLAYER_ID();
    Ped ped = PlayerPed();
    if (!ped || !DOES_ENTITY_EXIST(ped)) return;

    // Persistent player states (applied every frame so they survive
    // respawns and can also be turned back off cleanly).
    SET_PLAYER_INVINCIBLE(player, g_mods.godMode);
    SET_ENTITY_VISIBLE(ped, !g_mods.invisible);
    SET_PED_CAN_RAGDOLL(ped, !g_mods.noRagdoll);
    SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, g_mods.fastRun ? 1.49f : 1.0f);
    SET_SWIM_MULTIPLIER_FOR_PLAYER(player, g_mods.fastSwim ? 1.49f : 1.0f);
    SET_PLAYER_WEAPON_DAMAGE_MODIFIER(player, g_mods.oneHitKill ? 10.0f : 1.0f);

    if (g_mods.neverWanted) {
        SET_MAX_WANTED_LEVEL(0);
        SET_PLAYER_WANTED_LEVEL(player, 0, true);
    } else {
        SET_MAX_WANTED_LEVEL(5);
    }

    // "This frame" natives.
    if (g_mods.superJump)      SET_SUPER_JUMP_THIS_FRAME(player);
    if (g_mods.explosiveMelee) SET_EXPLOSIVE_MELEE_THIS_FRAME(player);
    if (g_mods.explosiveAmmo)  SET_EXPLOSIVE_AMMO_THIS_FRAME(player);
    if (g_mods.fireAmmo)       SET_FIRE_AMMO_THIS_FRAME(player);
    SET_PED_INFINITE_AMMO_CLIP(ped, g_mods.infiniteAmmoClip);

    // World settings.
    PAUSE_CLOCK(g_mods.freezeClock);
    SET_TIME_SCALE(kTimeScaleValues[g_mods.timeScaleIdx]);

    // Vehicle loops.
    Vehicle veh = CurrentVehicle(ped);
    if (veh) {
        if (g_mods.vehicleGod) SET_ENTITY_INVINCIBLE(veh, true);
        if (g_mods.rainbowPaint && (frame % 12 == 0)) {
            int r = (frame * 37) % 256;
            int g = (frame * 91 + 80) % 256;
            int b = (frame * 53 + 160) % 256;
            SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(veh, r, g, b);
        }
    }

    TickPendingSpawn(ped);
}

// ------------------------------------------------------------- menu builders
Option MakeToggle(const char* label, bool* flag) {
    Option o;
    o.label = label;
    o.kind = OptKind::Toggle;
    o.toggle = flag;
    std::snprintf(o.right, sizeof(o.right), "%s", *flag ? "ON" : "OFF");
    return o;
}
Option MakeAction(const char* label, ActionFn fn, int arg = 0) {
    Option o;
    o.label = label;
    o.kind = OptKind::Action;
    o.action = fn;
    o.actionArg = arg;
    return o;
}
Option MakeSubmenu(const char* label, MenuId id) {
    Option o;
    o.label = label;
    o.kind = OptKind::Submenu;
    o.submenu = id;
    std::snprintf(o.right, sizeof(o.right), ">");
    return o;
}
Option MakeList(const char* label, int* idx, const char* const* labels,
                int count, ActionFn apply) {
    Option o;
    o.label = label;
    o.kind = OptKind::List;
    o.listIndex = idx;
    o.listLabels = labels;
    o.listCount = count;
    o.listApply = apply;
    if (*idx >= 0 && *idx < count)
        std::snprintf(o.right, sizeof(o.right), "< %s >", labels[*idx]);
    return o;
}
Option MakeInfo(const char* label, const char* right) {
    Option o;
    o.label = label;
    o.kind = OptKind::Info;
    std::snprintf(o.right, sizeof(o.right), "%s", right);
    return o;
}

int BuildMenu(MenuId id, Option* out) {
    int n = 0;
    auto add = [&](const Option& o) { if (n < kMaxOptions) out[n++] = o; };

    switch (id) {
    case MenuId::Main:
        add(MakeSubmenu("Jogador", MenuId::Player));
        add(MakeSubmenu("Armas", MenuId::Weapons));
        add(MakeSubmenu("Veiculos", MenuId::Vehicles));
        add(MakeSubmenu("Teleporte", MenuId::Teleport));
        add(MakeSubmenu("Mundo e tempo", MenuId::World));
        add(MakeSubmenu("Configuracoes", MenuId::Settings));
        break;

    case MenuId::Player: {
        add(MakeToggle("God Mode (invencivel)", &g_mods.godMode));
        add(MakeAction("Curar vida + colete max", &ActHeal));
        add(MakeToggle("Invisivel", &g_mods.invisible));
        add(MakeToggle("Nunca procurado", &g_mods.neverWanted));
        add(MakeAction("Limpar procurado agora", &ActClearWanted));
        add(MakeToggle("Super pulo", &g_mods.superJump));
        add(MakeToggle("Corrida rapida", &g_mods.fastRun));
        add(MakeToggle("Natacao rapida", &g_mods.fastSwim));
        add(MakeToggle("Sem ragdoll", &g_mods.noRagdoll));
        add(MakeToggle("Murros explosivos", &g_mods.explosiveMelee));
        char hpInfo[40];
        Ped ped = PlayerPed();
        if (ped) std::snprintf(hpInfo, sizeof(hpInfo), "Vida %d/%d",
                               GET_ENTITY_HEALTH(ped), GET_ENTITY_MAX_HEALTH(ped));
        else std::snprintf(hpInfo, sizeof(hpInfo), "--");
        add(MakeInfo("Status do jogador", hpInfo));
        break;
    }

    case MenuId::Weapons:
        add(MakeAction("Todas as armas", &ActGiveAllWeapons));
        add(MakeToggle("Municao infinita no pente", &g_mods.infiniteAmmoClip));
        add(MakeToggle("Municao explosiva", &g_mods.explosiveAmmo));
        add(MakeToggle("Municao incendiada", &g_mods.fireAmmo));
        add(MakeToggle("One-hit kill (dano x10)", &g_mods.oneHitKill));
        for (int i = 0; i < (int)(sizeof(kWeapons) / sizeof(kWeapons[0])); ++i)
            add(MakeAction(kWeapons[i].label, &ActGiveWeapon, i));
        break;

    case MenuId::Vehicles:
        add(MakeSubmenu("Spawn de veiculos", MenuId::VehicleSpawn));
        add(MakeAction("Reparar e lavar veiculo", &ActRepairVehicle));
        add(MakeAction("Upgrades maximos", &ActMaxUpgradeVehicle));
        add(MakeToggle("Veiculo invencivel", &g_mods.vehicleGod));
        add(MakeToggle("Pintura arco-iris", &g_mods.rainbowPaint));
        add(MakeAction("Excluir veiculo atual", &ActDeleteVehicle));
        break;

    case MenuId::VehicleSpawn:
        add(MakeToggle("Entrar no veiculo spawnado", &g_mods.enterSpawnedVehicle));
        add(MakeToggle("Excluir spawn anterior", &g_mods.deletePreviousVehicle));
        for (int i = 0; i < (int)(sizeof(kVehicles) / sizeof(kVehicles[0])); ++i)
            add(MakeAction(kVehicles[i].label, &ActSpawnVehicle, i));
        break;

    case MenuId::Teleport:
        add(MakeAction("Teleportar para o marcador", &ActTeleportWaypoint));
        add(MakeAction("Pular +5m para frente", &ActTeleportForward, 5));
        add(MakeAction("Pular +25m para frente", &ActTeleportForward, 25));
        add(MakeAction("Pular +100m para frente", &ActTeleportForward, 100));
        break;

    case MenuId::World:
        for (int i = 0; i < (int)(sizeof(kTimePresets) / sizeof(kTimePresets[0])); ++i)
            add(MakeAction(kTimePresets[i].label, &ActSetTime, i));
        add(MakeToggle("Congelar relogio", &g_mods.freezeClock));
        add(MakeList("Clima", &g_mods.weatherIdx, kWeatherLabels,
                     (int)(sizeof(kWeatherLabels) / sizeof(kWeatherLabels[0])),
                     &ActApplyWeather));
        add(MakeList("Gravidade", &g_mods.gravityIdx, kGravityLabels, 4,
                     &ActApplyGravity));
        add(MakeList("Escala de tempo", &g_mods.timeScaleIdx, kTimeScaleLabels, 4,
                     nullptr));
        break;

    case MenuId::Settings:
        add(MakeToggle("Sons do menu", &g_mods.sounds));
        add(MakeAction("Desativar todos os mods", &ActResetMods));
        add(MakeAction("Sobre este plugin", &ActInfo));
        add(MakeAction("Descarregar plugin (unhook)", &ActUnloadPlugin));
        break;
    }
    return n;
}

const char* MenuTitle(MenuId id) {
    switch (id) {
    case MenuId::Main:         return "VR MENU";
    case MenuId::Player:       return "JOGADOR";
    case MenuId::Weapons:      return "ARMAS";
    case MenuId::Vehicles:     return "VEICULOS";
    case MenuId::VehicleSpawn: return "SPAWN DE VEICULOS";
    case MenuId::Teleport:     return "TELEPORTE";
    case MenuId::World:        return "MUNDO E TEMPO";
    case MenuId::Settings:     return "CONFIGURACOES";
    }
    return "VR MENU";
}

// ------------------------------------------------------------------- drawing
struct Rgba { int r, g, b, a; };
constexpr Rgba kAccent   = {212, 160, 32, 255};   // GoldHEN-style gold
constexpr Rgba kBannerBg = {18, 18, 22, 235};
constexpr Rgba kBodyBg   = {10, 10, 12, 205};
constexpr Rgba kTextOn   = {212, 175, 55, 255};
constexpr Rgba kTextOff  = {235, 235, 235, 255};

void DrawText(const char* text, float x, float y, float scale, int font,
              Rgba col, bool centre, bool rightJustify) {
    SET_TEXT_FONT(font);
    SET_TEXT_SCALE(scale, scale);
    SET_TEXT_COLOUR(col.r, col.g, col.b, col.a);
    SET_TEXT_DROPSHADOW();
    SET_TEXT_OUTLINE();
    SET_TEXT_WRAP(0.0f, 1.0f);
    if (centre) SET_TEXT_CENTRE(true);
    else if (rightJustify) {
        // right-justify against the menu's right edge
        SET_TEXT_WRAP(0.0f, x);
    }
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
    ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text);
    END_TEXT_COMMAND_DISPLAY_TEXT(x, y);
}

void DrawMenuFrame(MenuId id, Option* opts, int count, int selected, int scroll) {
    const float cx = 0.815f;
    const float w = 0.27f;
    const float bannerH = 0.07f;
    const float rowH = 0.033f;
    const float top = 0.045f;

    int visible = count < kMaxVisible ? count : kMaxVisible;

    // Banner
    DRAW_RECT(cx, top + bannerH * 0.5f, w, bannerH,
              kBannerBg.r, kBannerBg.g, kBannerBg.b, kBannerBg.a);
    DRAW_RECT(cx, top + bannerH, w, 0.004f, kAccent.r, kAccent.g, kAccent.b, 255);
    DrawText(MenuTitle(id), cx, top + 0.014f, 0.55f, 7, kTextOn, true, false);
    DrawText("GTA V 1.00 | Story Mode", cx, top + 0.045f, 0.28f, 0, kTextOff, true, false);

    // Body
    float bodyTop = top + bannerH + 0.006f;
    float bodyH = rowH * (float)visible + 0.012f;
    DRAW_RECT(cx, bodyTop + bodyH * 0.5f, w, bodyH,
              kBodyBg.r, kBodyBg.g, kBodyBg.b, kBodyBg.a);

    for (int i = 0; i < visible; ++i) {
        int idx = scroll + i;
        if (idx >= count) break;
        const Option& o = opts[idx];
        float y = bodyTop + 0.006f + (float)i * rowH;
        bool sel = (idx == selected);

        if (sel) {
            DRAW_RECT(cx, y + rowH * 0.5f, w - 0.004f, rowH - 0.002f,
                      kAccent.r, kAccent.g, kAccent.b, 255);
        }
        Rgba col = sel ? Rgba{20, 20, 20, 255} : kTextOff;
        DrawText(o.label, cx - w * 0.5f + 0.012f, y + 0.004f, 0.34f, 0,
                 col, false, false);
        if (o.right[0]) {
            DrawText(o.right, cx + w * 0.5f - 0.012f, y + 0.004f, 0.34f, 0,
                     col, false, true);
        }
    }

    // Scroll hints + footer
    float footY = bodyTop + bodyH + 0.008f;
    if (count > visible) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "%d/%d  (%d-%d)", selected + 1, count,
                      scroll + 1, scroll + visible);
        DrawText(buf, cx, footY, 0.26f, 0, kTextOff, true, false);
        footY += 0.028f;
    }
    DrawText("X confirmar   O voltar   Direita+Quadro fecha", cx, footY,
             0.24f, 0, kTextOff, true, false);
}

// ---------------------------------------------------------------------- tick
void HandleInput(Option* opts, int count) {
    MenuId cur = g_menu.stack[g_menu.depth];
    int& sel = g_menu.selected[g_menu.depth];
    int& scr = g_menu.scroll[g_menu.depth];

    if (sel >= count) sel = 0;
    if (count == 0) return;

    // Same combo that opens also closes. Kept forgiving on purpose:
    // hold D-Pad Right and tap Square, instead of demanding both
    // buttons land on the exact same frame.
    if (g_comboCooldown == 0 &&
        IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_SQUARE) &&
        IS_DISABLED_CONTROL_PRESSED(CTRL_DPAD_RIGHT)) {
        PlayBack();
        g_menu.open = false;
        g_comboCooldown = 20;
        return;
    }
    if (IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_CIRCLE)) {
        PlayBack();
        if (g_menu.depth > 0) {
            g_menu.depth--;
        } else {
            g_menu.open = false;
        }
        return;
    }
    if (IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_DPAD_UP)) {
        PlayNav();
        sel = (sel - 1 + count) % count;
    } else if (IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_DPAD_DOWN)) {
        PlayNav();
        sel = (sel + 1) % count;
    } else if (IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_DPAD_LEFT) ||
               IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_DPAD_RIGHT)) {
        bool left = IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_DPAD_LEFT);
        Option& o = opts[sel];
        if (o.kind == OptKind::Toggle && o.toggle) {
            *o.toggle = !*o.toggle;
            PlaySelect();
        } else if (o.kind == OptKind::List && o.listIndex && o.listCount > 0) {
            int v = *o.listIndex + (left ? -1 : 1);
            v = (v % o.listCount + o.listCount) % o.listCount;
            *o.listIndex = v;
            if (o.listApply) o.listApply(v);
            PlaySelect();
        }
        return;
    } else if (IS_DISABLED_CONTROL_JUST_PRESSED(CTRL_CROSS)) {
        Option& o = opts[sel];
        if (o.kind == OptKind::Submenu) {
            PlayYes();
            if (g_menu.depth < 7) {
                g_menu.depth++;
                g_menu.stack[g_menu.depth] = o.submenu;
            }
        } else if (o.kind == OptKind::Toggle && o.toggle) {
            *o.toggle = !*o.toggle;
            PlaySelect();
        } else if (o.kind == OptKind::List) {
            if (o.listApply) o.listApply(*o.listIndex);
            PlaySelect();
        } else if (o.kind == OptKind::Action && o.action) {
            PlaySelect();
            o.action(o.actionArg);
        }
        return;
    }

    // Keep the selection inside the visible window.
    if (sel < scr) scr = sel;
    if (sel >= scr + kMaxVisible) scr = sel - kMaxVisible + 1;
    if (scr < 0) scr = 0;
    (void)cur;
}

} // namespace

void Tick() {
    if (g_comboCooldown > 0) --g_comboCooldown;
    // One visible confirmation once the player ped exists (i.e. we are
    // actually in Story Mode free roam). The earlier notification fired
    // from the init thread could be missed behind the loading screens.
    static bool s_notifiedLoaded = false;
    if (!s_notifiedLoaded) {
        Ped ped = PLAYER_PED_ID();
        if (ped && DOES_ENTITY_EXIST(ped)) {
            s_notifiedLoaded = true;
            NotifyText("VR Menu carregado! Segure Direita + toque Quadrado.");
        }
    }

    int frame = GET_FRAME_COUNT();
    ApplyLoops(frame);

    if (!g_menu.open) {
        // Open combo: hold D-Pad Right and tap Square. (Requiring both
        // buttons to be *just* pressed on the identical frame was too
        // finicky to hit reliably at 30 fps.)
        if (g_comboCooldown == 0 &&
            IS_CONTROL_JUST_PRESSED(CTRL_SQUARE) &&
            IS_CONTROL_PRESSED(CTRL_DPAD_RIGHT)) {
            g_menu.open = true;
            g_comboCooldown = 20;
            g_menu.depth = 0;
            PlayYes();
        }
        return;
    }

    // Block the game from reacting to the keys the menu uses.
    const int block[] = {CTRL_DPAD_UP, CTRL_DPAD_DOWN, CTRL_DPAD_LEFT,
                         CTRL_DPAD_RIGHT, CTRL_CIRCLE, CTRL_CROSS, CTRL_SQUARE};
    for (int c : block) DISABLE_CONTROL_ACTION(c, true);
    SET_INPUT_EXCLUSIVE(CTRL_CIRCLE);

    Option opts[kMaxOptions];
    int count = BuildMenu(g_menu.stack[g_menu.depth], opts);
    HandleInput(opts, count);
    if (!g_menu.open) return;

    // Rebuild after possible submenu/toggle changes so labels/right text
    // and the drawn list always match the current state.
    int depth = g_menu.depth;
    count = BuildMenu(g_menu.stack[depth], opts);
    DrawMenuFrame(g_menu.stack[depth], opts, count,
                  g_menu.selected[depth], g_menu.scroll[depth]);
}

void RequestUnload() { g_requestUnload = true; }

} // namespace MenuUi
