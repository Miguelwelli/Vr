#pragma once
// Typed wrappers around the GTA V PS4 1.00 natives used by this menu.
// Every hash below was checked against the GTA V 1.00 native list
// (the same hashes NativeDB lists for game version 1.00 on PC).

#include "invoker.hpp"

namespace Natives {

using i32 = int32_t;
using u32 = uint32_t;
using Bool = int32_t;      // RAGE BOOL on PS4 is a 32-bit int
using Hash = uint32_t;     // model/weapon hashes are 32-bit
using Entity = int32_t;
using Ped = int32_t;
using Vehicle = int32_t;
using Player = int32_t;
using Blip = int32_t;

// --- hashes ---------------------------------------------------------------
constexpr uint64_t H_GET_HASH_KEY        = 0xD24D37CC275948CCULL;
constexpr uint64_t H_IS_PLAYER_ONLINE    = 0xF25D331DC2627BBCULL; // tick hook
constexpr uint64_t H_GET_FRAME_COUNT     = 0xFC8202EFC642E6F2ULL;

inline Hash GET_HASH_KEY(const char* str) {
    return Invoker::Invoke<Hash>(H_GET_HASH_KEY, str);
}

// --- player ---------------------------------------------------------------
inline Player PLAYER_ID()   { return Invoker::Invoke<Player>(0x4F8644AF03D0E0D6ULL); }
inline Ped PLAYER_PED_ID()  { return Invoker::Invoke<Ped>(0xD80958FC74E988A6ULL); }
inline void SET_PLAYER_INVINCIBLE(Player p, bool t) {
    Invoker::Invoke<void>(0x239528EACDC3E7DEULL, p, t ? 1 : 0);
}
inline void SET_PLAYER_WANTED_LEVEL(Player p, int lvl, bool noMission) {
    Invoker::Invoke<void>(0x39FF19C64EF7DA5BULL, p, lvl, noMission ? 1 : 0);
}
inline void CLEAR_PLAYER_WANTED_LEVEL(Player p) {
    Invoker::Invoke<void>(0xB302540597885499ULL, p);
}
inline void SET_MAX_WANTED_LEVEL(int lvl) {
    Invoker::Invoke<void>(0xAA5F02DB48D704B9ULL, lvl);
}
inline void SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(Player p, float m) {
    Invoker::Invoke<void>(0x6DB47AA77FD94E09ULL, p, m);
}
inline void SET_SWIM_MULTIPLIER_FOR_PLAYER(Player p, float m) {
    Invoker::Invoke<void>(0xA91C6F0FF7D16A13ULL, p, m);
}
inline void SET_SUPER_JUMP_THIS_FRAME(Player p) {
    Invoker::Invoke<void>(0x57FFF03E423A4C0BULL, p);
}
inline void SET_EXPLOSIVE_MELEE_THIS_FRAME(Player p) {
    Invoker::Invoke<void>(0xFF1BED81BFDC0FE0ULL, p);
}
inline void SET_EXPLOSIVE_AMMO_THIS_FRAME(Player p) {
    Invoker::Invoke<void>(0xA66C71C98D5F2CFBULL, p);
}
inline void SET_FIRE_AMMO_THIS_FRAME(Player p) {
    Invoker::Invoke<void>(0x11879CDD803D30F4ULL, p);
}
inline void SET_PLAYER_WEAPON_DAMAGE_MODIFIER(Player p, float m) {
    Invoker::Invoke<void>(0xCE07B9F7817AADA3ULL, p, m);
}

// --- ped / entity ---------------------------------------------------------
inline void SET_ENTITY_HEALTH(Entity e, int hp) {
    Invoker::Invoke<void>(0x6B76DC1F3AE6E6A3ULL, e, hp);
}
inline int GET_ENTITY_MAX_HEALTH(Entity e) {
    return Invoker::Invoke<int>(0x15D757606D170C3CULL, e);
}
inline int GET_ENTITY_HEALTH(Entity e) {
    return Invoker::Invoke<int>(0xEEF059FAD016D209ULL, e);
}
inline void SET_PED_ARMOUR(Ped p, int v) {
    Invoker::Invoke<void>(0xCEA04D83135264CCULL, p, v);
}
inline void SET_PED_CAN_RAGDOLL(Ped p, bool t) {
    Invoker::Invoke<void>(0xB128377056A54E2AULL, p, t ? 1 : 0);
}
inline void SET_ENTITY_VISIBLE(Entity e, bool t) {
    Invoker::Invoke<void>(0xEA1C610A04DB6BBBULL, e, t ? 1 : 0, 0);
}
inline void SET_ENTITY_INVINCIBLE(Entity e, bool t) {
    Invoker::Invoke<void>(0x3882114BDE571AD4ULL, e, t ? 1 : 0);
}
inline bool DOES_ENTITY_EXIST(Entity e) {
    return Invoker::Invoke<Bool>(0x7239B21A38F536BAULL, e) != 0;
}
inline Invoker::Vector3 GET_ENTITY_COORDS(Entity e, bool alive) {
    return Invoker::Invoke<Invoker::Vector3>(0x3FEF770D40960D5AULL, e, alive ? 1 : 0);
}
inline Invoker::Vector3 GET_ENTITY_FORWARD_VECTOR(Entity e) {
    return Invoker::Invoke<Invoker::Vector3>(0x0A794A5A57F8DF91ULL, e);
}
inline float GET_ENTITY_HEADING(Entity e) {
    return Invoker::Invoke<float>(0xE83D4F9BA2A38914ULL, e);
}
inline void SET_ENTITY_COORDS_NO_OFFSET(Entity e, float x, float y, float z) {
    Invoker::Invoke<void>(0x239A3351AC1DA385ULL, e, x, y, z, 1, 1, 1);
}
inline bool IS_PED_IN_ANY_VEHICLE(Ped p) {
    return Invoker::Invoke<Bool>(0x997ABD671D25CA0BULL, p, 0) != 0;
}
inline Vehicle GET_VEHICLE_PED_IS_USING(Ped p) {
    return Invoker::Invoke<Vehicle>(0x6094AD011A2EA87DULL, p);
}
inline void SET_PED_INTO_VEHICLE(Ped p, Vehicle v, int seat) {
    Invoker::Invoke<void>(0xF75B0D629E1C063DULL, p, v, seat);
}

// --- streaming / models ---------------------------------------------------
inline void REQUEST_MODEL(Hash m) { Invoker::Invoke<void>(0x963D27A58DF860ACULL, m); }
inline bool HAS_MODEL_LOADED(Hash m) {
    return Invoker::Invoke<Bool>(0x98A4EB5D89A0C952ULL, m) != 0;
}
inline bool IS_MODEL_IN_CDIMAGE(Hash m) {
    return Invoker::Invoke<Bool>(0x35B9E0803292B641ULL, m) != 0;
}
inline bool IS_MODEL_A_VEHICLE(Hash m) {
    return Invoker::Invoke<Bool>(0x19AAC8F07BFEC53EULL, m) != 0;
}
inline void SET_MODEL_AS_NO_LONGER_NEEDED(Hash m) {
    Invoker::Invoke<void>(0xE532F5D78798DAABULL, m);
}

// --- weapons --------------------------------------------------------------
inline void GIVE_DELAYED_WEAPON_TO_PED(Ped p, Hash w, int ammo, bool equip) {
    Invoker::Invoke<void>(0xB282DC6EBD803C75ULL, p, w, ammo, equip ? 1 : 0);
}
inline void SET_PED_INFINITE_AMMO_CLIP(Ped p, bool t) {
    Invoker::Invoke<void>(0x183DADC6AA953186ULL, p, t ? 1 : 0);
}

// --- vehicles -------------------------------------------------------------
inline Vehicle CREATE_VEHICLE(Hash model, float x, float y, float z,
                              float heading, bool network, bool mission) {
    return Invoker::Invoke<Vehicle>(0xAF35D0D2583051B0ULL, model, x, y, z,
                                    heading, network ? 1 : 0, mission ? 1 : 0);
}
inline void SET_VEHICLE_FIXED(Vehicle v) {
    Invoker::Invoke<void>(0x115722B1B9C14C1CULL, v);
}
inline void SET_VEHICLE_DIRT_LEVEL(Vehicle v, float d) {
    Invoker::Invoke<void>(0x79D3B596FE44EE8BULL, v, d);
}
inline void SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(Vehicle v, int r, int g, int b) {
    Invoker::Invoke<void>(0x7141766F91D15BEAULL, v, r, g, b);
}
inline void SET_VEHICLE_MOD_KIT(Vehicle v, int kit) {
    Invoker::Invoke<void>(0x1F2AA07F00B3217AULL, v, kit);
}
inline int GET_NUM_VEHICLE_MODS(Vehicle v, int type) {
    return Invoker::Invoke<int>(0xE38E9162A2500646ULL, v, type);
}
inline void SET_VEHICLE_MOD(Vehicle v, int type, int idx, bool customTires) {
    Invoker::Invoke<void>(0x6AF0636DDEDCB6DDULL, v, type, idx, customTires ? 1 : 0);
}
inline void DELETE_VEHICLE(Vehicle* v) {
    Invoker::Invoke<void>(0xEA386986E786A54FULL, v);
}

// --- blips / teleport -----------------------------------------------------
inline Blip GET_FIRST_BLIP_INFO_ID(int sprite) {
    return Invoker::Invoke<Blip>(0x1BEDE233E6CD2A1FULL, sprite);
}
inline bool DOES_BLIP_EXIST(Blip b) {
    return Invoker::Invoke<Bool>(0xA6DB27D19ECBB7DAULL, b) != 0;
}
inline Invoker::Vector3 GET_BLIP_INFO_ID_COORD(Blip b) {
    return Invoker::Invoke<Invoker::Vector3>(0xFA7C7F0AADF25D09ULL, b);
}
inline bool GET_GROUND_Z_FOR_3D_COORD(float x, float y, float z, float* outZ) {
    return Invoker::Invoke<Bool>(0xC906A7DAB05C8D2BULL, x, y, z, outZ, 0) != 0;
}

// --- controls (PS4 control IDs, group 0) ----------------------------------
// IDs follow the DualShock mapping used by PS4 GTA V 1.00 menus:
//   DPad Up 27, DPad Down 19, DPad Left 181, DPad Right 182,
//   Cross(X) 18, Circle 79, Square 22.
constexpr int CTRL_DPAD_UP    = 27;
constexpr int CTRL_DPAD_DOWN  = 19;
constexpr int CTRL_DPAD_LEFT  = 181;
constexpr int CTRL_DPAD_RIGHT = 182;
constexpr int CTRL_CROSS      = 18;
constexpr int CTRL_CIRCLE     = 79;
constexpr int CTRL_SQUARE     = 22;

inline bool IS_CONTROL_JUST_PRESSED(int ctrl) {
    return Invoker::Invoke<Bool>(0x580417101DDB492FULL, 0, ctrl) != 0;
}
inline bool IS_CONTROL_PRESSED(int ctrl) {
    return Invoker::Invoke<Bool>(0xF3A21BCD95725A4AULL, 0, ctrl) != 0;
}
inline bool IS_DISABLED_CONTROL_PRESSED(int ctrl) {
    return Invoker::Invoke<Bool>(0xE2587F8CBBD87B1DULL, 0, ctrl) != 0;
}
inline bool IS_DISABLED_CONTROL_JUST_PRESSED(int ctrl) {
    return Invoker::Invoke<Bool>(0x91AEF906BCA88877ULL, 0, ctrl) != 0;
}
inline void DISABLE_CONTROL_ACTION(int ctrl, bool disable) {
    Invoker::Invoke<void>(0xFE99B66D079CF6BCULL, 0, ctrl, disable ? 1 : 0);
}
inline void SET_INPUT_EXCLUSIVE(int ctrl) {
    Invoker::Invoke<void>(0xEDE476E5EE29EDB1ULL, 0, ctrl);
}

// --- misc / game loop -----------------------------------------------------
inline int GET_FRAME_COUNT() {
    return Invoker::Invoke<int>(H_GET_FRAME_COUNT);
}
inline void PLAY_SOUND_FRONTEND(const char* name) {
    Invoker::Invoke<void>(0x67C540AA08E4A6F5ULL, -1, name,
                          "HUD_FRONTEND_DEFAULT_SOUNDSET", 1);
}

// --- clock / weather / world ----------------------------------------------
inline void SET_CLOCK_TIME(int h, int m, int s) {
    Invoker::Invoke<void>(0x47C3B5848C3E45D8ULL, h, m, s);
}
inline void PAUSE_CLOCK(bool t) {
    Invoker::Invoke<void>(0x4055E40BD2DBEC1DULL, t ? 1 : 0);
}
inline void SET_WEATHER_TYPE_NOW_PERSIST(const char* w) {
    Invoker::Invoke<void>(0xED712CA327900C8AULL, w);
}
inline void SET_GRAVITY_LEVEL(int lvl) {
    Invoker::Invoke<void>(0x740E14FAD5842351ULL, lvl);
}
inline void SET_TIME_SCALE(float s) {
    Invoker::Invoke<void>(0x1D408577D440E81EULL, s);
}

// --- HUD / drawing ----------------------------------------------------------
inline void DRAW_RECT(float x, float y, float w, float h, int r, int g, int b, int a) {
    Invoker::Invoke<void>(0x3A618A217E5154F0ULL, x, y, w, h, r, g, b, a);
}
inline void SET_TEXT_FONT(int f)        { Invoker::Invoke<void>(0x66E0276CC5F6B9DAULL, f); }
inline void SET_TEXT_SCALE(float s, float sz) { Invoker::Invoke<void>(0x07C837F9A01C34C9ULL, s, sz); }
inline void SET_TEXT_COLOUR(int r, int g, int b, int a) {
    Invoker::Invoke<void>(0xBE6B23FFA53FB442ULL, r, g, b, a);
}
inline void SET_TEXT_CENTRE(bool c)     { Invoker::Invoke<void>(0xC02F4DBFB51D988BULL, c ? 1 : 0); }
inline void SET_TEXT_WRAP(float a, float b) { Invoker::Invoke<void>(0x63145D9C883A1A70ULL, a, b); }
inline void SET_TEXT_DROPSHADOW()       { Invoker::Invoke<void>(0x465C84BC39F1C351ULL, 0, 0, 0, 0, 0); }
inline void SET_TEXT_OUTLINE()          { Invoker::Invoke<void>(0x2513DFB0FB8400FEULL); }
inline void BEGIN_TEXT_COMMAND_DISPLAY_TEXT(const char* label) {
    Invoker::Invoke<void>(0x25FBB336DF1804CBULL, label);
}
inline void ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(const char* text) {
    Invoker::Invoke<void>(0x6C188BE134E074AAULL, text);
}
inline void END_TEXT_COMMAND_DISPLAY_TEXT(float x, float y) {
    Invoker::Invoke<void>(0xCD015E5BB0D96A57ULL, x, y);
}

} // namespace Natives
