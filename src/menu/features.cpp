#include "menu/features.hpp"

#include <cstdio>
#include <cstring>

#include "menu/menu_ui.hpp"
#include "natives/natives.hpp"

// ---------------------------------------------------------------------------
// Funcionalidades do menu (Story Mode / offline).
//
// Convencoes de seguranca aplicadas aqui:
//  * Toda opcao "toggle" que e desligada restaura o valor padrao do jogo
//    na hora (ex.: multiplicadores de volta para 1.0) - nada fica preso.
//  * Itens que dependem de veiculo so agem se o jogador estiver num
//    veiculo e a entidade existir.
//  * Teleporte so chama SET_ENTITY_COORDS uma vez por acao, com o Z do
//    chao resolvido por GET_GROUND_Z_FOR_3D_COORD sem mover a entidade.
//  * Spawn de veiculo so continua se o modelo existir na CDIMAGE desta
//    versao 1.05 (modelos de updates posteriores sao rejeitados com aviso).
// ---------------------------------------------------------------------------

namespace Features {

namespace {

Settings   g_settings;
PluginInfo g_info{};

uint32_t g_frame = 0;

Natives::Vehicle g_last_spawned = 0;
Natives::Hash    g_pending_model = 0;
int              g_pending_ticks = 0;

int   g_frozen_hour = 12;
int   g_rainbow_tick = 0;
uint32_t g_vehicle_gun_cooldown = 0;
bool     g_teleport_gun_armed = true;

struct VehicleEntry { const char* display; const char* model; };
struct VehicleCategory { const char* name; const VehicleEntry* items; int count; };

constexpr VehicleEntry kSupercars[] = {
    {"Adder", "adder"}, {"Zentorno", "zentorno"}, {"Entity XF", "entityxf"},
    {"Cheetah", "cheetah"}, {"Infernus", "infernus"}, {"Vacca", "vacca"}, {"Bullet", "bullet"},
};
constexpr VehicleEntry kSports[] = {
    {"Elegy RH8", "elegy2"}, {"Coquette", "coquette"}, {"Comet", "comet2"},
    {"F620", "f620"}, {"Rapid GT", "rapidgt"}, {"Surano", "surano"}, {"Felon GT", "felon2"},
};
constexpr VehicleEntry kMotorcycles[] = {
    {"Bati 801", "bati"}, {"Hakuchou", "hakuchou"}, {"Carbon RS", "carbonrs"},
    {"Hexer", "hexer"}, {"Innovation", "innovation"}, {"Ruffian", "ruffian"},
};
constexpr VehicleEntry kAircraft[] = {
    {"Buzzard", "buzzard"}, {"P-996 Lazer", "lazer"}, {"Titan", "titan"},
    {"Vestige", "vestige"}, {"Maverick", "maverick"}, {"Jetmax (barco)", "jetmax"},
};
constexpr VehicleEntry kEmergency[] = {
    {"Police Cruiser", "police"}, {"Police Buffalo", "police3"}, {"FIB Buffalo", "fbi"},
    {"FIB Granger", "fbi2"}, {"Fire Truck", "firetruk"}, {"Ambulance", "ambulance"}, {"Riot", "riot"},
};
constexpr VehicleEntry kMilitary[] = {
    {"Rhino (tanque)", "rhino"}, {"Barracks", "barracks"}, {"Crusader", "crusader"},
    {"Patriot", "patriot"}, {"Mesa", "mesa"},
};
constexpr VehicleEntry kOffroad[] = {
    {"Sandking XL", "sandking2"}, {"Monster", "monster"}, {"Dubsta 6x6", "dubsta3"},
    {"Bodhi", "bodhi2"}, {"BF Injection", "bfinjection"}, {"Rancher XL", "rancherxl"},
};

constexpr VehicleCategory kCategories[] = {
    {"Supercars",   kSupercars,   static_cast<int>(sizeof(kSupercars) / sizeof(kSupercars[0]))},
    {"Esportivos",  kSports,      static_cast<int>(sizeof(kSports) / sizeof(kSports[0]))},
    {"Motos",       kMotorcycles, static_cast<int>(sizeof(kMotorcycles) / sizeof(kMotorcycles[0]))},
    {"Aviacao",     kAircraft,    static_cast<int>(sizeof(kAircraft) / sizeof(kAircraft[0]))},
    {"Emergencia",  kEmergency,   static_cast<int>(sizeof(kEmergency) / sizeof(kEmergency[0]))},
    {"Militar",     kMilitary,    static_cast<int>(sizeof(kMilitary) / sizeof(kMilitary[0]))},
    {"Off-Road",    kOffroad,     static_cast<int>(sizeof(kOffroad) / sizeof(kOffroad[0]))},
};

struct TeleportSpot { const char* name; float x, y, z; };
constexpr TeleportSpot kSpots[] = {
    {"Maze Bank (telhado)",   -75.01f,  -818.21f, 326.17f},
    {"Monte Chiliad",         501.77f,  5604.85f, 797.91f},
    {"Aeroporto LSIA",       -1336.00f, -3044.00f,  13.94f},
    {"Fort Zancudo",         -2047.40f,  3132.10f,  32.81f},
    {"Casa do Michael",       -813.60f,   179.47f,  72.15f},
    {"Casa do Franklin",        7.12f,   536.61f, 176.03f},
    {"Trailer do Trevor",    1972.61f,  3817.04f,  33.43f},
    {"Pier Del Perro",       -1850.12f, -1231.75f,  13.02f},
};

// Armas que ja existiam no GTA V 1.00/1.05 (evita hashes de DLC futuro).
constexpr const char* kWeaponNames[] = {
    "WEAPON_KNIFE", "WEAPON_NIGHTSTICK", "WEAPON_BAT", "WEAPON_CROWBAR", "WEAPON_HAMMER",
    "WEAPON_PISTOL", "WEAPON_COMBATPISTOL", "WEAPON_APPISTOL", "WEAPON_PISTOL50",
    "WEAPON_MICROSMG", "WEAPON_SMG", "WEAPON_ASSAULTSMG",
    "WEAPON_PUMPSHOTGUN", "WEAPON_SAWNOFFSHOTGUN", "WEAPON_ASSAULTSHOTGUN", "WEAPON_BULLPUPSHOTGUN",
    "WEAPON_ASSAULTRIFLE", "WEAPON_CARBINERIFLE", "WEAPON_ADVANCEDRIFLE", "WEAPON_SPECIALCARBINE",
    "WEAPON_SNIPERRIFLE", "WEAPON_HEAVYSNIPER",
    "WEAPON_GRENADELAUNCHER", "WEAPON_RPG", "WEAPON_MINIGUN",
    "WEAPON_GRENADE", "WEAPON_STICKYBOMB", "WEAPON_MOLOTOV", "WEAPON_SMOKEGRENADE",
    "GADGET_PARACHUTE",
};

Natives::Entity PlayerTarget(Natives::Ped ped) {
    return PED::IS_PED_IN_ANY_VEHICLE(ped, false) ? PED::GET_VEHICLE_PED_IS_IN(ped, false) : ped;
}

void GiveAllWeapons(Natives::Ped ped) {
    for (const char* name : kWeaponNames) {
        WEAPON::GIVE_DELAYED_WEAPON_TO_PED(ped, Natives::Joaat(name), 9999, false);
    }
    MenuUI::Toast("~g~Todas as armas adicionadas.");
}

void MaxUpgradeVehicle(Natives::Vehicle veh) {
    VEHICLE::SET_VEHICLE_MOD_KIT(veh, 0);
    const int slots[] = { 11, 12, 13, 15, 16 }; // motor, freio, transmissao, suspensao, armadura
    for (int slot : slots) {
        const int count = VEHICLE::GET_NUM_VEHICLE_MODS(veh, slot);
        if (count > 0) VEHICLE::SET_VEHICLE_MOD(veh, slot, count - 1, false);
    }
    VEHICLE::TOGGLE_VEHICLE_MOD(veh, 18, true); // turbo
    VEHICLE::SET_VEHICLE_TYRES_CAN_BURST(veh, false);
}

void QueueVehicleSpawn(const char* model_name) {
    const Natives::Hash model = Natives::Joaat(model_name);
    if (!STREAMING::IS_MODEL_IN_CDIMAGE(model) || !STREAMING::IS_MODEL_A_VEHICLE(model)) {
        MenuUI::Toast("~r~Modelo nao existe na versao 1.05.");
        return;
    }
    STREAMING::REQUEST_MODEL(model);
    g_pending_model = model;
    g_pending_ticks = 0;
}

void ProcessPendingSpawn() {
    if (g_pending_model == 0) return;

    if (!STREAMING::HAS_MODEL_LOADED(g_pending_model)) {
        STREAMING::REQUEST_MODEL(g_pending_model);
        if (++g_pending_ticks > 180) {
            g_pending_model = 0;
            MenuUI::Toast("~r~Tempo esgotado carregando o veiculo.");
        }
        return;
    }

    const Natives::Hash model = g_pending_model;
    g_pending_model = 0;

    if (g_settings.delete_prev_veh && ENTITY::DOES_ENTITY_EXIST(g_last_spawned)) {
        ENTITY::SET_ENTITY_AS_MISSION_ENTITY(g_last_spawned, true, true);
        VEHICLE::DELETE_VEHICLE(&g_last_spawned);
        g_last_spawned = 0;
    }

    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
    if (!ENTITY::DOES_ENTITY_EXIST(ped)) return;

    const Natives::Vector3 pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 5.0f, 0.5f);
    const float heading = ENTITY::GET_ENTITY_HEADING(ped);
    const Natives::Vehicle veh = VEHICLE::CREATE_VEHICLE(model, pos.x, pos.y, pos.z, heading, true, false);

    if (ENTITY::DOES_ENTITY_EXIST(veh)) {
        g_last_spawned = veh;
        if (g_settings.spawn_maxed) MaxUpgradeVehicle(veh);
        if (g_settings.spawn_inside) PED::SET_PED_INTO_VEHICLE(ped, veh, -1);
        VEHICLE::SET_VEHICLE_ENGINE_ON(veh, true, true, false);
        MenuUI::Toast("~g~Veiculo criado.");
    } else {
        MenuUI::Toast("~r~Falha ao criar o veiculo.");
    }
    STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);
}

void TeleportEntityTo(Natives::Entity ent, float x, float y, float z) {
    if (!ENTITY::DOES_ENTITY_EXIST(ent)) return;
    ENTITY::SET_ENTITY_COORDS_NO_OFFSET(ent, x, y, z, false, false, false, true);
}

void TeleportToWaypoint() {
    const Natives::Blip blip = HUD::GET_FIRST_BLIP_INFO_ID(8); // 8 = marcador de destino
    if (!HUD::DOES_BLIP_EXIST(blip)) {
        MenuUI::Toast("~y~Coloque um marcador no mapa primeiro.");
        return;
    }
    const Natives::Vector3 wp = HUD::GET_BLIP_INFO_ID_COORD(blip);
    float ground_z = wp.z;
    const bool found = MISC::GET_GROUND_Z_FOR_3D_COORD(wp.x, wp.y, 1000.0f, &ground_z, false);
    const float z = found ? ground_z + 1.5f : wp.z + 1.5f;

    TeleportEntityTo(PlayerTarget(PLAYER::PLAYER_PED_ID()), wp.x, wp.y, z);
    MenuUI::Toast("~g~Teletransportado ao marcador.");
}

void AddStoryModeCash(int amount) {
    const char* stats[] = { "SP0_TOTAL_CASH", "SP1_TOTAL_CASH", "SP2_TOTAL_CASH" };
    for (const char* stat : stats) {
        const Natives::Hash h = Natives::Joaat(stat);
        int current = 0;
        if (STATS::STAT_GET_INT(h, &current, -1)) {
            STATS::STAT_SET_INT(h, current + amount, true);
        }
    }
    MenuUI::Toast("~g~Dinheiro adicionado (modo historia).");
}

void ApplyPlayerMods(Natives::Player player, Natives::Ped ped) {
    if (g_settings.god_mode) {
        PLAYER::SET_PLAYER_INVINCIBLE(player, true);
        ENTITY::SET_ENTITY_INVINCIBLE(ped, true);
    }
    if (g_settings.never_wanted) {
        PLAYER::CLEAR_PLAYER_WANTED_LEVEL(player);
        PLAYER::SET_MAX_WANTED_LEVEL(0);
    }
    if (g_settings.super_jump)      MISC::SET_SUPER_JUMP_THIS_FRAME(player);
    if (g_settings.explosive_melee) MISC::SET_EXPLOSIVE_MELEE_THIS_FRAME(player);
    if (g_settings.inf_stamina)     PLAYER::RESET_PLAYER_STAMINA(player);
    if (g_settings.fast_run)        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, 1.49f);
    if (g_settings.fast_swim)       PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, 1.49f);
    if (g_settings.invisible)       ENTITY::SET_ENTITY_VISIBLE(ped, false, false);
    if (g_settings.no_ragdoll)      PED::SET_PED_CAN_RAGDOLL(ped, false);
}

void ApplyNeverWantedFix() {
    // Mantido separado de ApplyPlayerMods para deixar claro que "never
    // wanted" continua limpando a estrela mesmo com o menu fechado.
    if (!g_settings.never_wanted) return;
    const Natives::Player player = PLAYER::PLAYER_ID();
    PLAYER::CLEAR_PLAYER_WANTED_LEVEL(player);
    PLAYER::SET_MAX_WANTED_LEVEL(0);
}

void ApplyWeaponMods(Natives::Player player, Natives::Ped ped) {
    const Natives::Hash cur_wep = WEAPON::GET_SELECTED_PED_WEAPON(ped);

    if (g_settings.inf_ammo)  WEAPON::SET_PED_INFINITE_AMMO(ped, true, cur_wep);
    if (g_settings.no_reload) WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, true);
    if (g_settings.explosive_ammo) MISC::SET_EXPLOSIVE_AMMO_THIS_FRAME(player);
    if (g_settings.fire_ammo)      MISC::SET_FIRE_AMMO_THIS_FRAME(player);

    if (g_settings.one_hit_kill) {
        PLAYER::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(player, 999.0f);
        PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(player, 999.0f);
    }

    // Cadencia rapida: segurar R2/R2 dispara projéteis extras à frente.
    if (g_settings.rapid_fire && PAD::IS_CONTROL_PRESSED(0, 24) &&
        cur_wep != Natives::Joaat("WEAPON_UNARMED") && cur_wep != 0) {
        const Natives::Vector3 start = PED::GET_PED_BONE_COORDS(ped, 57005 /* SKEL_R_Hand */, 0.0f, 0.0f, 0.0f);
        const Natives::Vector3 ahead = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 150.0f, 0.0f);
        MISC::SHOOT_SINGLE_BULLET_BETWEEN_COORDS(start.x, start.y, start.z, ahead.x, ahead.y, ahead.z,
                                                 250, true, cur_wep, ped, true, false, 1500.0f);
    }

    const bool shooting = PED::IS_PED_SHOOTING(ped);

    if (g_settings.teleport_gun) {
        if (!shooting) {
            g_teleport_gun_armed = true;
        } else if (g_teleport_gun_armed) {
            Natives::Vector3Out impact{};
            if (PED::GET_PED_LAST_WEAPON_IMPACT_COORD(ped, &impact) &&
                (impact.x != 0.0f || impact.y != 0.0f || impact.z != 0.0f)) {
                TeleportEntityTo(PlayerTarget(ped), impact.x, impact.y, impact.z + 1.0f);
                g_teleport_gun_armed = false; // nao teleporta de novo no mesmo tiro
            }
        }
    }

    if (g_settings.delete_gun && shooting) {
        Natives::Entity aimed = 0;
        if (PLAYER::GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(player, &aimed) && ENTITY::DOES_ENTITY_EXIST(aimed)) {
            ENTITY::SET_ENTITY_AS_MISSION_ENTITY(aimed, true, true);
            ENTITY::DELETE_ENTITY(&aimed);
        }
    }

    if (g_settings.vehicle_gun && shooting && g_frame >= g_vehicle_gun_cooldown) {
        g_vehicle_gun_cooldown = g_frame + 15;
        const Natives::Hash model = Natives::Joaat("adder");
        STREAMING::REQUEST_MODEL(model);
        if (STREAMING::HAS_MODEL_LOADED(model)) {
            const Natives::Vector3 pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(ped, 0.0f, 4.0f, 0.8f);
            const Natives::Vehicle v = VEHICLE::CREATE_VEHICLE(model, pos.x, pos.y, pos.z,
                                                               ENTITY::GET_ENTITY_HEADING(ped), true, false);
            if (ENTITY::DOES_ENTITY_EXIST(v)) VEHICLE::SET_VEHICLE_FORWARD_SPEED(v, 70.0f);
            STREAMING::SET_MODEL_AS_NO_LONGER_NEEDED(model);
        }
    }
}

void ApplyVehicleMods(Natives::Ped ped) {
    // Cinto: flag 32 = CAN_FLY_THRU_WINDSCREEN (inverte a logica).
    PED::SET_PED_CONFIG_FLAG(ped, 32, !g_settings.seatbelt);

    if (!PED::IS_PED_IN_ANY_VEHICLE(ped, false)) return;
    const Natives::Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, false);
    if (!ENTITY::DOES_ENTITY_EXIST(veh)) return;

    ENTITY::SET_ENTITY_INVINCIBLE(veh, g_settings.veh_god_mode);
    VEHICLE::SET_VEHICLE_GRAVITY(veh, !g_settings.no_veh_gravity);

    if (g_settings.horn_boost && PAD::IS_CONTROL_PRESSED(0, 86 /* L3 */)) {
        VEHICLE::SET_VEHICLE_FORWARD_SPEED(veh, 65.0f);
    }

    if (g_settings.rainbow_paint) {
        g_rainbow_tick = (g_rainbow_tick + 3) % 765;
        const auto wave = [](int phase) {
            const int x = phase % 765;
            if (x < 255) return x;
            if (x < 510) return 510 - x;
            return 0;
        };
        VEHICLE::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(veh, wave(g_rainbow_tick), wave(g_rainbow_tick + 255), wave(g_rainbow_tick + 510));
        VEHICLE::SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(veh, wave(g_rainbow_tick + 510), wave(g_rainbow_tick), wave(g_rainbow_tick + 255));
    }

    if (g_settings.speedometer) {
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%.0f KM/H", ENTITY::GET_ENTITY_SPEED(veh) * 3.6f);
        MenuUI::DrawText(buf, 0.90f, 0.88f, 0.55f, MenuUI::Color{255, 220, 80, 255}, 4, false, false);
    }
}

// ------------------------- telas -------------------------

void RenderSelfMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "JOGADOR");
    const Natives::Player player = PLAYER::PLAYER_ID();
    const Natives::Ped ped       = PLAYER::PLAYER_PED_ID();

    if (MenuUI::Toggle("Modo Deus", g_settings.god_mode, "Invencivel a tiros, quedas e explosoes.")) {
        if (!g_settings.god_mode) {
            PLAYER::SET_PLAYER_INVINCIBLE(player, false);
            ENTITY::SET_ENTITY_INVINCIBLE(ped, false);
        }
    }
    if (MenuUI::Toggle("Nunca Procurado", g_settings.never_wanted, "Limpa as estrelas e trava em zero.")) {
        if (!g_settings.never_wanted) PLAYER::SET_MAX_WANTED_LEVEL(5);
    }
    if (MenuUI::Option("Limpar Procurado")) PLAYER::CLEAR_PLAYER_WANTED_LEVEL(player);
    if (MenuUI::Option("Procurado: 5 estrelas")) {
        PLAYER::SET_PLAYER_WANTED_LEVEL(player, 5, false);
        PLAYER::SET_PLAYER_WANTED_LEVEL_NOW(player, false);
    }
    MenuUI::Toggle("Super Pulo", g_settings.super_jump);
    if (MenuUI::Toggle("Corrida Rapida", g_settings.fast_run)) {
        if (!g_settings.fast_run) PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, 1.0f);
    }
    if (MenuUI::Toggle("Natacao Rapida", g_settings.fast_swim)) {
        if (!g_settings.fast_swim) PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, 1.0f);
    }
    MenuUI::Toggle("Stamina Infinita", g_settings.inf_stamina);
    MenuUI::Toggle("Soco Explosivo", g_settings.explosive_melee);
    if (MenuUI::Toggle("Invisivel", g_settings.invisible)) {
        if (!g_settings.invisible) ENTITY::SET_ENTITY_VISIBLE(ped, true, false);
    }
    if (MenuUI::Toggle("Sem Ragdoll", g_settings.no_ragdoll)) {
        if (!g_settings.no_ragdoll) PED::SET_PED_CAN_RAGDOLL(ped, true);
    }
    if (MenuUI::Option("Curar + Colete")) {
        ENTITY::SET_ENTITY_HEALTH(ped, ENTITY::GET_ENTITY_MAX_HEALTH(ped));
        PED::SET_PED_ARMOUR(ped, 100);
        MenuUI::Toast("~g~Vida e colete restaurados.");
    }
    if (MenuUI::Option("Limpar Jogador")) {
        PED::CLEAR_PED_BLOOD_DAMAGE(ped);
        PED::RESET_PED_VISIBLE_DAMAGE(ped);
    }
    if (MenuUI::Option("+ $1.000.000 (historia)")) AddStoryModeCash(1000000);
    MenuUI::EndFrame();
}

void RenderWeaponsMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "ARMAS");
    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();

    if (MenuUI::Option("Dar Todas as Armas", "Armas da versao 1.05 com 9999 de municao.")) {
        GiveAllWeapons(ped);
    }
    if (MenuUI::Toggle("Municao Infinita", g_settings.inf_ammo)) {
        if (!g_settings.inf_ammo) WEAPON::SET_PED_INFINITE_AMMO(ped, false, WEAPON::GET_SELECTED_PED_WEAPON(ped));
    }
    if (MenuUI::Toggle("Sem Recarga (clip)", g_settings.no_reload)) {
        if (!g_settings.no_reload) WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, false);
    }
    MenuUI::Toggle("Municao Explosiva", g_settings.explosive_ammo);
    MenuUI::Toggle("Municao de Fogo", g_settings.fire_ammo);
    if (MenuUI::Toggle("Matar com 1 tiro", g_settings.one_hit_kill)) {
        if (!g_settings.one_hit_kill) {
            const Natives::Player p = PLAYER::PLAYER_ID();
            PLAYER::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(p, 1.0f);
            PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(p, 1.0f);
        }
    }
    MenuUI::Toggle("Cadencia Rapida (segurar R2)", g_settings.rapid_fire);
    MenuUI::Toggle("Arma do Teleporte", g_settings.teleport_gun, "Atire num lugar para ir ate la.");
    MenuUI::Toggle("Arma de Deletar", g_settings.delete_gun, "Atire numa entidade para apaga-la.");
    MenuUI::Toggle("Arma de Veiculos", g_settings.vehicle_gun, "Cada tiro joga um Adder para a frente.");
    MenuUI::EndFrame();
}

void RenderVehiclesMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "VEICULOS");
    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();

    MenuUI::SubmenuLink("Criar Veiculo (Spawner)", MenuUI::SubmenuId::VehicleSpawner, "Modelos da versao 1.05.");
    MenuUI::Toggle("Veiculo: Modo Deus", g_settings.veh_god_mode);
    if (MenuUI::Option("Reparar e Lavar")) {
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            const Natives::Vehicle v = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            VEHICLE::SET_VEHICLE_FIXED(v);
            VEHICLE::SET_VEHICLE_DIRT_LEVEL(v, 0.0f);
            MenuUI::Toast("~g~Veiculo reparado.");
        } else {
            MenuUI::Toast("~y~Entre num veiculo primeiro.");
        }
    }
    if (MenuUI::Option("Turbinar Veiculo Atual")) {
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            MaxUpgradeVehicle(PED::GET_VEHICLE_PED_IS_IN(ped, false));
            MenuUI::Toast("~g~Veiculo turbinado.");
        } else {
            MenuUI::Toast("~y~Entre num veiculo primeiro.");
        }
    }
    MenuUI::Toggle("Buzina Turbo (L3)", g_settings.horn_boost, "Segure L3 dirigindo para disparar.");
    MenuUI::Toggle("Pintura Arco-Iris", g_settings.rainbow_paint);
    MenuUI::Toggle("Cinto de Seguranca", g_settings.seatbelt);
    MenuUI::Toggle("Sem Gravidade no Veiculo", g_settings.no_veh_gravity);
    MenuUI::Toggle("Velocimetro HUD", g_settings.speedometer);
    MenuUI::EndFrame();
}

void RenderVehicleSpawnerMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "CRIAR VEICULO");
    MenuUI::Toggle("Entrar no Veiculo Criado", g_settings.spawn_inside);
    MenuUI::Toggle("Criar ja Turbinado", g_settings.spawn_maxed);
    MenuUI::Toggle("Apagar o Anterior Criado", g_settings.delete_prev_veh);

    const int count = static_cast<int>(sizeof(kCategories) / sizeof(kCategories[0]));
    for (int i = 0; i < count; ++i) {
        if (MenuUI::SubmenuLink(kCategories[i].name, MenuUI::SubmenuId::VehicleSpawnList)) {
            MenuUI::GetState().vehicle_cat = i;
        }
    }
    MenuUI::EndFrame();
}

void RenderVehicleSpawnListMenu() {
    const int count = static_cast<int>(sizeof(kCategories) / sizeof(kCategories[0]));
    int cat = MenuUI::GetState().vehicle_cat;
    if (cat < 0 || cat >= count) cat = 0;

    MenuUI::BeginFrame("GTAV MENU 1.05", kCategories[cat].name);
    for (int i = 0; i < kCategories[cat].count; ++i) {
        if (MenuUI::Option(kCategories[cat].items[i].display, "X: criar veiculo.")) {
            QueueVehicleSpawn(kCategories[cat].items[i].model);
        }
    }
    MenuUI::EndFrame();
}

void RenderTeleportMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "TELEPORTE");
    if (MenuUI::Option("Ir ao Marcador do Mapa", "Usa o marcador roxo de destino.")) {
        TeleportToWaypoint();
    }
    if (MenuUI::Option("Pular 50m a Frente")) {
        const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
        const Natives::Entity target = PlayerTarget(ped);
        const Natives::Vector3 pos = ENTITY::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(target, 0.0f, 50.0f, 0.0f);
        TeleportEntityTo(target, pos.x, pos.y, pos.z);
    }
    for (const auto& spot : kSpots) {
        if (MenuUI::Option(spot.name)) {
            TeleportEntityTo(PlayerTarget(PLAYER::PLAYER_PED_ID()), spot.x, spot.y, spot.z);
        }
    }
    MenuUI::EndFrame();
}

void RenderWorldMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "MUNDO E HORA");

    if (MenuUI::Option("Avancar +1 hora")) {
        CLOCK::SET_CLOCK_TIME((CLOCK::GET_CLOCK_HOURS() + 1) % 24, 0, 0);
    }
    if (MenuUI::Option("Hora: 06:00 (amanha)"))   { g_frozen_hour = 6;  CLOCK::SET_CLOCK_TIME(6, 0, 0); }
    if (MenuUI::Option("Hora: 12:00 (meio-dia)")) { g_frozen_hour = 12; CLOCK::SET_CLOCK_TIME(12, 0, 0); }
    if (MenuUI::Option("Hora: 19:00 (por do sol)")) { g_frozen_hour = 19; CLOCK::SET_CLOCK_TIME(19, 0, 0); }
    if (MenuUI::Option("Hora: 00:00 (meia-noite)")) { g_frozen_hour = 0;  CLOCK::SET_CLOCK_TIME(0, 0, 0); }

    if (MenuUI::Toggle("Congelar a Hora", g_settings.freeze_time)) {
        if (g_settings.freeze_time) g_frozen_hour = CLOCK::GET_CLOCK_HOURS();
        CLOCK::PAUSE_CLOCK(g_settings.freeze_time);
    }

    static constexpr const char* kWeathers[] = { "EXTRASUNNY", "CLEAR", "CLOUDS", "FOGGY", "OVERCAST", "RAIN", "THUNDER", "XMAS" };
    static int weather_idx = 0;
    if (MenuUI::ListOption("Clima", kWeathers, static_cast<int>(sizeof(kWeathers) / sizeof(kWeathers[0])), weather_idx)) {
        MISC::SET_WEATHER_TYPE_NOW_PERSIST(kWeathers[weather_idx]);
    }

    static constexpr const char* kGravities[] = { "Normal", "Baixa", "Lua", "Zero" };
    if (MenuUI::ListOption("Gravidade", kGravities, 4, g_settings.gravity_index)) {
        MISC::SET_GRAVITY_LEVEL(g_settings.gravity_index);
    }

    static constexpr const char* kScales[] = { "1.0x (normal)", "0.5x (lento)", "0.25x (bullet time)" };
    static constexpr float kScaleVals[] = { 1.0f, 0.5f, 0.25f };
    if (MenuUI::ListOption("Escala de Tempo", kScales, 3, g_settings.timescale_index)) {
        MISC::SET_TIME_SCALE(kScaleVals[g_settings.timescale_index]);
    }
    MenuUI::EndFrame();
}

void RenderSettingsMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "DEFINICOES");

    static constexpr const char* kThemes[] = { "GoldHEN Dourado", "Neon Ciano", "Vermelho", "Esmeralda" };
    MenuUI::ListOption("Tema do Menu", kThemes, 4, MenuUI::GetState().theme_index);

    static constexpr const char* kKeybinds[] = { "Touchpad", "L1 + Direita", "Direita + Quadrado", "R1 + Quadrado" };
    MenuUI::ListOption("Tecla para Abrir", kKeybinds, 4, MenuUI::GetState().keybind_index,
                       "Touchpad e L1+Direita sempre abrem; aqui vai o atalho extra.");

    MenuUI::Toggle("Sons do Menu", g_settings.menu_sound);
    MenuUI::Toggle("Diagnostico de Botoes (tela)", g_settings.probe_overlay,
                   "Mostra na tela os IDs de controle disparados, para conferencia.");

    if (MenuUI::Option("Resetar Todas as Mods")) {
        ResetAll();
        MenuUI::Toast("~y~Todas as mods foram resetadas.");
    }
    MenuUI::SubmenuLink("Sobre este Plugin", MenuUI::SubmenuId::About);
    if (MenuUI::Option("Descarregar Menu (Unload)", "Restaura o jogo e remove o gancho.")) {
        ResetAll();
        MenuUI::GetState().Close();
        MenuUI::RequestPluginUnhook();
    }
    MenuUI::EndFrame();
}

void RenderAboutMenu() {
    MenuUI::BeginFrame("GTAV MENU 1.05", "SOBRE");

    char line[96]{};
    std::snprintf(line, sizeof(line), "Titulo: %s", g_info.title_id[0] ? g_info.title_id : "?");
    if (MenuUI::Option(line)) MenuUI::Toast(line);

    std::snprintf(line, sizeof(line), "Versao do jogo: %s (alvo 01.05)", g_info.game_version[0] ? g_info.game_version : "?");
    if (MenuUI::Option(line)) MenuUI::Toast(line);

    std::snprintf(line, sizeof(line), "Natives resolvidas: %d", g_info.natives_found);
    if (MenuUI::Option(line)) MenuUI::Toast(line);

    std::snprintf(line, sizeof(line), "Tabela: 0x%llX", static_cast<unsigned long long>(g_info.native_table));
    if (MenuUI::Option(line)) MenuUI::Toast(line);

    MenuUI::Option("Story Mode apenas - nunca no Online!");
    MenuUI::Option("GoldHEN (FW 13.52) - Plugin Loader ON");
    MenuUI::EndFrame();
}

} // namespace

Settings& GetSettings() { return g_settings; }

void SetPluginInfo(const PluginInfo& info) { g_info = info; }
const PluginInfo& GetPluginInfo() { return g_info; }

void Tick() {
    ++g_frame;

    const Natives::Ped ped = PLAYER::PLAYER_PED_ID();
    if (!ENTITY::DOES_ENTITY_EXIST(ped)) return;
    const Natives::Player player = PLAYER::PLAYER_ID();

    ProcessPendingSpawn();
    ApplyPlayerMods(player, ped);
    ApplyNeverWantedFix();
    ApplyWeaponMods(player, ped);
    ApplyVehicleMods(ped);

    if (g_settings.freeze_time) {
        CLOCK::SET_CLOCK_TIME(g_frozen_hour, 0, 0);
    }
}

void RenderMenu() {
    switch (MenuUI::GetState().current) {
        case MenuUI::SubmenuId::Main:
            MenuUI::BeginFrame("GTAV MENU 1.05", "MENU PRINCIPAL");
            MenuUI::SubmenuLink("Jogador",    MenuUI::SubmenuId::Self);
            MenuUI::SubmenuLink("Armas",      MenuUI::SubmenuId::Weapons);
            MenuUI::SubmenuLink("Veiculos",   MenuUI::SubmenuId::Vehicles);
            MenuUI::SubmenuLink("Teleporte",  MenuUI::SubmenuId::Teleport);
            MenuUI::SubmenuLink("Mundo e Hora", MenuUI::SubmenuId::World);
            MenuUI::SubmenuLink("Definicoes", MenuUI::SubmenuId::Settings);
            MenuUI::EndFrame();
            break;
        case MenuUI::SubmenuId::Self:             RenderSelfMenu(); break;
        case MenuUI::SubmenuId::Weapons:          RenderWeaponsMenu(); break;
        case MenuUI::SubmenuId::Vehicles:         RenderVehiclesMenu(); break;
        case MenuUI::SubmenuId::VehicleSpawner:   RenderVehicleSpawnerMenu(); break;
        case MenuUI::SubmenuId::VehicleSpawnList: RenderVehicleSpawnListMenu(); break;
        case MenuUI::SubmenuId::Teleport:         RenderTeleportMenu(); break;
        case MenuUI::SubmenuId::World:            RenderWorldMenu(); break;
        case MenuUI::SubmenuId::Settings:         RenderSettingsMenu(); break;
        case MenuUI::SubmenuId::About:            RenderAboutMenu(); break;
        default: break;
    }
}

void ResetAll() {
    const Natives::Player player = PLAYER::PLAYER_ID();
    const Natives::Ped ped       = PLAYER::PLAYER_PED_ID();

    const bool menu_sound = g_settings.menu_sound; // preferencias de UI ficam
    const bool probe_overlay = g_settings.probe_overlay;
    g_settings = Settings{};
    g_settings.menu_sound = menu_sound;
    g_settings.probe_overlay = probe_overlay;
    g_pending_model = 0;
    g_teleport_gun_armed = true;

    if (ENTITY::DOES_ENTITY_EXIST(ped)) {
        PLAYER::SET_PLAYER_INVINCIBLE(player, false);
        ENTITY::SET_ENTITY_INVINCIBLE(ped, false);
        PLAYER::SET_MAX_WANTED_LEVEL(5);
        PLAYER::SET_PLAYER_WEAPON_DAMAGE_MODIFIER(player, 1.0f);
        PLAYER::SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(player, 1.0f);
        PLAYER::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(player, 1.0f);
        PLAYER::SET_SWIM_MULTIPLIER_FOR_PLAYER(player, 1.0f);
        ENTITY::SET_ENTITY_VISIBLE(ped, true, false);
        PED::SET_PED_CAN_RAGDOLL(ped, true);
        PED::SET_PED_CONFIG_FLAG(ped, 32, true);
        WEAPON::SET_PED_INFINITE_AMMO(ped, false, WEAPON::GET_SELECTED_PED_WEAPON(ped));
        WEAPON::SET_PED_INFINITE_AMMO_CLIP(ped, false);
        if (PED::IS_PED_IN_ANY_VEHICLE(ped, false)) {
            const Natives::Vehicle veh = PED::GET_VEHICLE_PED_IS_IN(ped, false);
            if (ENTITY::DOES_ENTITY_EXIST(veh)) {
                ENTITY::SET_ENTITY_INVINCIBLE(veh, false);
                VEHICLE::SET_VEHICLE_GRAVITY(veh, true);
            }
        }
    }

    CLOCK::PAUSE_CLOCK(false);
    MISC::CLEAR_WEATHER_TYPE_PERSIST();
    MISC::SET_GRAVITY_LEVEL(0);
    MISC::SET_TIME_SCALE(1.0f);
}

} // namespace Features
