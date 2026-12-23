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

// --- multi-perfil ------------------------------------------------------------
// Era 0 (classico: 1.00/1.05/1.55): hashes do conjunto unico (identicos entre
// 1.00 e 1.55, conferido contra o menu de referencia da 1.55). Era 1 (1.57
// mascarada): resolucao pelo mapa do walk mascarado quando o hash 1.57 e
// conhecido, senao direto pelo RVA do eboot 1.57.
enum class Nid : int {
    GET_HASH_KEY,
    PLAYER_ID,
    PLAYER_PED_ID,
    SET_PLAYER_INVINCIBLE,
    SET_PLAYER_WANTED_LEVEL,
    CLEAR_PLAYER_WANTED_LEVEL,
    SET_MAX_WANTED_LEVEL,
    SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER,
    SET_SWIM_MULTIPLIER_FOR_PLAYER,
    SET_SUPER_JUMP_THIS_FRAME,
    SET_EXPLOSIVE_MELEE_THIS_FRAME,
    SET_EXPLOSIVE_AMMO_THIS_FRAME,
    SET_FIRE_AMMO_THIS_FRAME,
    SET_PLAYER_WEAPON_DAMAGE_MODIFIER,
    SET_ENTITY_HEALTH,
    GET_ENTITY_MAX_HEALTH,
    GET_ENTITY_HEALTH,
    SET_PED_ARMOUR,
    SET_PED_CAN_RAGDOLL,
    SET_ENTITY_VISIBLE,
    SET_ENTITY_INVINCIBLE,
    DOES_ENTITY_EXIST,
    GET_ENTITY_COORDS,
    GET_ENTITY_FORWARD_VECTOR,
    GET_ENTITY_HEADING,
    SET_ENTITY_COORDS_NO_OFFSET,
    IS_PED_IN_ANY_VEHICLE,
    GET_VEHICLE_PED_IS_USING,
    SET_PED_INTO_VEHICLE,
    REQUEST_MODEL,
    HAS_MODEL_LOADED,
    IS_MODEL_IN_CDIMAGE,
    IS_MODEL_A_VEHICLE,
    SET_MODEL_AS_NO_LONGER_NEEDED,
    GIVE_DELAYED_WEAPON_TO_PED,
    SET_PED_INFINITE_AMMO_CLIP,
    CREATE_VEHICLE,
    SET_VEHICLE_FIXED,
    SET_VEHICLE_DIRT_LEVEL,
    SET_VEHICLE_CUSTOM_PRIMARY_COLOUR,
    SET_VEHICLE_MOD_KIT,
    GET_NUM_VEHICLE_MODS,
    SET_VEHICLE_MOD,
    DELETE_VEHICLE,
    GET_FIRST_BLIP_INFO_ID,
    DOES_BLIP_EXIST,
    GET_BLIP_INFO_ID_COORD,
    GET_GROUND_Z_FOR_3D_COORD,
    IS_CONTROL_JUST_PRESSED,
    IS_CONTROL_PRESSED,
    IS_DISABLED_CONTROL_PRESSED,
    IS_DISABLED_CONTROL_JUST_PRESSED,
    DISABLE_CONTROL_ACTION,
    SET_INPUT_EXCLUSIVE,
    GET_FRAME_COUNT,
    PLAY_SOUND_FRONTEND,
    SET_CLOCK_TIME,
    PAUSE_CLOCK,
    SET_WEATHER_TYPE_NOW_PERSIST,
    SET_GRAVITY_LEVEL,
    SET_TIME_SCALE,
    DRAW_RECT,
    SET_TEXT_FONT,
    SET_TEXT_SCALE,
    SET_TEXT_COLOUR,
    SET_TEXT_CENTRE,
    SET_TEXT_WRAP,
    SET_TEXT_DROPSHADOW,
    SET_TEXT_OUTLINE,
    BEGIN_TEXT_COMMAND_DISPLAY_TEXT,
    ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME,
    END_TEXT_COMMAND_DISPLAY_TEXT,
    COUNT
};
inline constexpr uint64_t kHashClassic[] = {0xd24d37cc275948ccULL, 0x4f8644af03d0e0d6ULL, 0xd80958fc74e988a6ULL, 0x239528eacdc3e7deULL, 0x39ff19c64ef7da5bULL, 0xb302540597885499ULL, 0xaa5f02db48d704b9ULL, 0x6db47aa77fd94e09ULL, 0xa91c6f0ff7d16a13ULL, 0x57fff03e423a4c0bULL, 0xff1bed81bfdc0fe0ULL, 0xa66c71c98d5f2cfbULL, 0x11879cdd803d30f4ULL, 0xce07b9f7817aada3ULL, 0x6b76dc1f3ae6e6a3ULL, 0x15d757606d170c3cULL, 0xeef059fad016d209ULL, 0xcea04d83135264ccULL, 0xb128377056a54e2aULL, 0xea1c610a04db6bbbULL, 0x3882114bde571ad4ULL, 0x7239b21a38f536baULL, 0x3fef770d40960d5aULL, 0x0a794a5a57f8df91ULL, 0xe83d4f9ba2a38914ULL, 0x239a3351ac1da385ULL, 0x997abd671d25ca0bULL, 0x6094ad011a2ea87dULL, 0xf75b0d629e1c063dULL, 0x963d27a58df860acULL, 0x98a4eb5d89a0c952ULL, 0x35b9e0803292b641ULL, 0x19aac8f07bfec53eULL, 0xe532f5d78798daabULL, 0xb282dc6ebd803c75ULL, 0x183dadc6aa953186ULL, 0xaf35d0d2583051b0ULL, 0x115722b1b9c14c1cULL, 0x79d3b596fe44ee8bULL, 0x7141766f91d15beaULL, 0x1f2aa07f00b3217aULL, 0xe38e9162a2500646ULL, 0x6af0636ddedcb6ddULL, 0xea386986e786a54fULL, 0x1bede233e6cd2a1fULL, 0xa6db27d19ecbb7daULL, 0xfa7c7f0aadf25d09ULL, 0xc906a7dab05c8d2bULL, 0x580417101ddb492fULL, 0xf3a21bcd95725a4aULL, 0xe2587f8cbbd87b1dULL, 0x91aef906bca88877ULL, 0xfe99b66d079cf6bcULL, 0xede476e5ee29edb1ULL, 0xfc8202efc642e6f2ULL, 0x67c540aa08e4a6f5ULL, 0x47c3b5848c3e45d8ULL, 0x4055e40bd2dbec1dULL, 0xed712ca327900c8aULL, 0x740e14fad5842351ULL, 0x1d408577d440e81eULL, 0x3a618a217e5154f0ULL, 0x66e0276cc5f6b9daULL, 0x07c837f9a01c34c9ULL, 0xbe6b23ffa53fb442ULL, 0xc02f4dbfb51d988bULL, 0x63145d9c883a1a70ULL, 0x465c84bc39f1c351ULL, 0x2513dfb0fb8400feULL, 0x25fbb336df1804cbULL, 0x6c188be134e074aaULL, 0xcd015e5bb0d96a57ULL};
inline constexpr uint64_t kHash157[] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x90d0e0397d3f7690ULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x7dfe6973ae84b6edULL, 0xb1eaadcb692d69ceULL, 0, 0, 0, 0, 0, 0, 0, 0xbf3d28ca44f3be2dULL, 0xcbe10a13619b9faaULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
inline constexpr uint64_t kRva157[] = {0x9f6de0, 0xaaafc0, 0xaab000, 0xaab320, 0xaa97a0, 0xaa9b40, 0xaa9cd0, 0xaab800, 0xaab7a0, 0x9fab20, 0x9faae0, 0x9faa50, 0x9faa90, 0xaac7f0, 0x9b5d00, 0x9b3060, 0x9b3010, 0xa90930, 0xa980f0, 0x9b66c0, 0x9b5d20, 0x9b2290, 0x9b2bc0, 0, 0x9b2df0, 0x9b5c40, 0xa8ff40, 0xa94300, 0xa90a10, 0xad9290, 0xad92c0, 0xad9480, 0xad95d0, 0xad9400, 0xb39000, 0xb38ee0, 0xb1afb0, 0xb22410, 0xb21250, 0xb1caa0, 0xb26830, 0xb27210, 0xb26f80, 0xb1b000, 0x9e1f80, 0x9e30f0, 0, 0, 0xa6a530, 0xa6a450, 0xa6a880, 0xa6a9c0, 0xa6b220, 0xa6b1d0, 0x9f6430, 0, 0, 0x9969e0, 0x9f5cb0, 0x9f9830, 0x9f57c0, 0x9ccac0, 0x9e19f0, 0x9e18d0, 0x9e18f0, 0x9e1930, 0x9e19a0, 0x9e1a20, 0x9e1a40, 0x9e0690, 0x9e08f0, 0x9e06c0};

inline Invoker::Handler ResolveId(Nid id) {
    if (Invoker::g_era == 1) {
        const uint64_t h = kHash157[static_cast<int>(id)];
        if (h) {
            Invoker::Handler fn = Invoker::FindMasked(h);
            if (fn) return fn;
        }
        const uint64_t r = kRva157[static_cast<int>(id)];
        if (r && Invoker::g_ebootBase) {
            const uint64_t a = Invoker::g_ebootBase + r;
            if (Invoker::IsMappedExecutable(a))
                return reinterpret_cast<Invoker::Handler>(a);
        }
        return nullptr;
    }
    return Invoker::GetHandler(kHashClassic[static_cast<int>(id)]);
}

template <typename R, typename... Args>
inline R InvokeId(Nid id, Args... args) {
    return Invoker::CallHandler<R>(ResolveId(id), args...);
}


inline Hash GET_HASH_KEY(const char* str) {
    return InvokeId<Hash>(Nid::GET_HASH_KEY, str);
}

// --- player ---------------------------------------------------------------
inline Player PLAYER_ID()   { return InvokeId<Player>(Nid::PLAYER_ID); }
inline Ped PLAYER_PED_ID()  { return InvokeId<Ped>(Nid::PLAYER_PED_ID); }
inline void SET_PLAYER_INVINCIBLE(Player p, bool t) {
    InvokeId<void>(Nid::SET_PLAYER_INVINCIBLE, p, t ? 1 : 0);
}
inline void SET_PLAYER_WANTED_LEVEL(Player p, int lvl, bool noMission) {
    InvokeId<void>(Nid::SET_PLAYER_WANTED_LEVEL, p, lvl, noMission ? 1 : 0);
}
inline void CLEAR_PLAYER_WANTED_LEVEL(Player p) {
    InvokeId<void>(Nid::CLEAR_PLAYER_WANTED_LEVEL, p);
}
inline void SET_MAX_WANTED_LEVEL(int lvl) {
    InvokeId<void>(Nid::SET_MAX_WANTED_LEVEL, lvl);
}
inline void SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(Player p, float m) {
    InvokeId<void>(Nid::SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER, p, m);
}
inline void SET_SWIM_MULTIPLIER_FOR_PLAYER(Player p, float m) {
    InvokeId<void>(Nid::SET_SWIM_MULTIPLIER_FOR_PLAYER, p, m);
}
inline void SET_SUPER_JUMP_THIS_FRAME(Player p) {
    InvokeId<void>(Nid::SET_SUPER_JUMP_THIS_FRAME, p);
}
inline void SET_EXPLOSIVE_MELEE_THIS_FRAME(Player p) {
    InvokeId<void>(Nid::SET_EXPLOSIVE_MELEE_THIS_FRAME, p);
}
inline void SET_EXPLOSIVE_AMMO_THIS_FRAME(Player p) {
    InvokeId<void>(Nid::SET_EXPLOSIVE_AMMO_THIS_FRAME, p);
}
inline void SET_FIRE_AMMO_THIS_FRAME(Player p) {
    InvokeId<void>(Nid::SET_FIRE_AMMO_THIS_FRAME, p);
}
inline void SET_PLAYER_WEAPON_DAMAGE_MODIFIER(Player p, float m) {
    InvokeId<void>(Nid::SET_PLAYER_WEAPON_DAMAGE_MODIFIER, p, m);
}

// --- ped / entity ---------------------------------------------------------
inline void SET_ENTITY_HEALTH(Entity e, int hp) {
    InvokeId<void>(Nid::SET_ENTITY_HEALTH, e, hp);
}
inline int GET_ENTITY_MAX_HEALTH(Entity e) {
    return InvokeId<int>(Nid::GET_ENTITY_MAX_HEALTH, e);
}
inline int GET_ENTITY_HEALTH(Entity e) {
    return InvokeId<int>(Nid::GET_ENTITY_HEALTH, e);
}
inline void SET_PED_ARMOUR(Ped p, int v) {
    InvokeId<void>(Nid::SET_PED_ARMOUR, p, v);
}
inline void SET_PED_CAN_RAGDOLL(Ped p, bool t) {
    InvokeId<void>(Nid::SET_PED_CAN_RAGDOLL, p, t ? 1 : 0);
}
inline void SET_ENTITY_VISIBLE(Entity e, bool t) {
    InvokeId<void>(Nid::SET_ENTITY_VISIBLE, e, t ? 1 : 0, 0);
}
inline void SET_ENTITY_INVINCIBLE(Entity e, bool t) {
    InvokeId<void>(Nid::SET_ENTITY_INVINCIBLE, e, t ? 1 : 0);
}
inline bool DOES_ENTITY_EXIST(Entity e) {
    return InvokeId<Bool>(Nid::DOES_ENTITY_EXIST, e) != 0;
}
inline Invoker::Vector3 GET_ENTITY_COORDS(Entity e, bool alive) {
    return InvokeId<Invoker::Vector3>(Nid::GET_ENTITY_COORDS, e, alive ? 1 : 0);
}
inline Invoker::Vector3 GET_ENTITY_FORWARD_VECTOR(Entity e) {
    return InvokeId<Invoker::Vector3>(Nid::GET_ENTITY_FORWARD_VECTOR, e);
}
inline float GET_ENTITY_HEADING(Entity e) {
    return InvokeId<float>(Nid::GET_ENTITY_HEADING, e);
}
inline void SET_ENTITY_COORDS_NO_OFFSET(Entity e, float x, float y, float z) {
    InvokeId<void>(Nid::SET_ENTITY_COORDS_NO_OFFSET, e, x, y, z, 1, 1, 1);
}
inline bool IS_PED_IN_ANY_VEHICLE(Ped p) {
    return InvokeId<Bool>(Nid::IS_PED_IN_ANY_VEHICLE, p, 0) != 0;
}
inline Vehicle GET_VEHICLE_PED_IS_USING(Ped p) {
    return InvokeId<Vehicle>(Nid::GET_VEHICLE_PED_IS_USING, p);
}
inline void SET_PED_INTO_VEHICLE(Ped p, Vehicle v, int seat) {
    InvokeId<void>(Nid::SET_PED_INTO_VEHICLE, p, v, seat);
}

// --- streaming / models ---------------------------------------------------
inline void REQUEST_MODEL(Hash m) { InvokeId<void>(Nid::REQUEST_MODEL, m); }
inline bool HAS_MODEL_LOADED(Hash m) {
    return InvokeId<Bool>(Nid::HAS_MODEL_LOADED, m) != 0;
}
inline bool IS_MODEL_IN_CDIMAGE(Hash m) {
    return InvokeId<Bool>(Nid::IS_MODEL_IN_CDIMAGE, m) != 0;
}
inline bool IS_MODEL_A_VEHICLE(Hash m) {
    return InvokeId<Bool>(Nid::IS_MODEL_A_VEHICLE, m) != 0;
}
inline void SET_MODEL_AS_NO_LONGER_NEEDED(Hash m) {
    InvokeId<void>(Nid::SET_MODEL_AS_NO_LONGER_NEEDED, m);
}

// --- weapons --------------------------------------------------------------
inline void GIVE_DELAYED_WEAPON_TO_PED(Ped p, Hash w, int ammo, bool equip) {
    InvokeId<void>(Nid::GIVE_DELAYED_WEAPON_TO_PED, p, w, ammo, equip ? 1 : 0);
}
inline void SET_PED_INFINITE_AMMO_CLIP(Ped p, bool t) {
    InvokeId<void>(Nid::SET_PED_INFINITE_AMMO_CLIP, p, t ? 1 : 0);
}

// --- vehicles -------------------------------------------------------------
inline Vehicle CREATE_VEHICLE(Hash model, float x, float y, float z,
                              float heading, bool network, bool mission) {
    return InvokeId<Vehicle>(Nid::CREATE_VEHICLE, model, x, y, z,
                                    heading, network ? 1 : 0, mission ? 1 : 0);
}
inline void SET_VEHICLE_FIXED(Vehicle v) {
    InvokeId<void>(Nid::SET_VEHICLE_FIXED, v);
}
inline void SET_VEHICLE_DIRT_LEVEL(Vehicle v, float d) {
    InvokeId<void>(Nid::SET_VEHICLE_DIRT_LEVEL, v, d);
}
inline void SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(Vehicle v, int r, int g, int b) {
    InvokeId<void>(Nid::SET_VEHICLE_CUSTOM_PRIMARY_COLOUR, v, r, g, b);
}
inline void SET_VEHICLE_MOD_KIT(Vehicle v, int kit) {
    InvokeId<void>(Nid::SET_VEHICLE_MOD_KIT, v, kit);
}
inline int GET_NUM_VEHICLE_MODS(Vehicle v, int type) {
    return InvokeId<int>(Nid::GET_NUM_VEHICLE_MODS, v, type);
}
inline void SET_VEHICLE_MOD(Vehicle v, int type, int idx, bool customTires) {
    InvokeId<void>(Nid::SET_VEHICLE_MOD, v, type, idx, customTires ? 1 : 0);
}
inline void DELETE_VEHICLE(Vehicle* v) {
    InvokeId<void>(Nid::DELETE_VEHICLE, v);
}

// --- blips / teleport -----------------------------------------------------
inline Blip GET_FIRST_BLIP_INFO_ID(int sprite) {
    return InvokeId<Blip>(Nid::GET_FIRST_BLIP_INFO_ID, sprite);
}
inline bool DOES_BLIP_EXIST(Blip b) {
    return InvokeId<Bool>(Nid::DOES_BLIP_EXIST, b) != 0;
}
inline Invoker::Vector3 GET_BLIP_INFO_ID_COORD(Blip b) {
    return InvokeId<Invoker::Vector3>(Nid::GET_BLIP_INFO_ID_COORD, b);
}
inline bool GET_GROUND_Z_FOR_3D_COORD(float x, float y, float z, float* outZ) {
    return InvokeId<Bool>(Nid::GET_GROUND_Z_FOR_3D_COORD, x, y, z, outZ, 0) != 0;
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
    return InvokeId<Bool>(Nid::IS_CONTROL_JUST_PRESSED, 0, ctrl) != 0;
}
inline bool IS_CONTROL_PRESSED(int ctrl) {
    return InvokeId<Bool>(Nid::IS_CONTROL_PRESSED, 0, ctrl) != 0;
}
inline bool IS_DISABLED_CONTROL_PRESSED(int ctrl) {
    return InvokeId<Bool>(Nid::IS_DISABLED_CONTROL_PRESSED, 0, ctrl) != 0;
}
inline bool IS_DISABLED_CONTROL_JUST_PRESSED(int ctrl) {
    return InvokeId<Bool>(Nid::IS_DISABLED_CONTROL_JUST_PRESSED, 0, ctrl) != 0;
}
inline void DISABLE_CONTROL_ACTION(int ctrl, bool disable) {
    InvokeId<void>(Nid::DISABLE_CONTROL_ACTION, 0, ctrl, disable ? 1 : 0);
}
inline void SET_INPUT_EXCLUSIVE(int ctrl) {
    InvokeId<void>(Nid::SET_INPUT_EXCLUSIVE, 0, ctrl);
}

// --- misc / game loop -----------------------------------------------------
inline int GET_FRAME_COUNT() {
    return InvokeId<int>(Nid::GET_FRAME_COUNT);
}
inline void PLAY_SOUND_FRONTEND(const char* name) {
    InvokeId<void>(Nid::PLAY_SOUND_FRONTEND, -1, name,
                          "HUD_FRONTEND_DEFAULT_SOUNDSET", 1);
}

// --- clock / weather / world ----------------------------------------------
inline void SET_CLOCK_TIME(int h, int m, int s) {
    InvokeId<void>(Nid::SET_CLOCK_TIME, h, m, s);
}
inline void PAUSE_CLOCK(bool t) {
    InvokeId<void>(Nid::PAUSE_CLOCK, t ? 1 : 0);
}
inline void SET_WEATHER_TYPE_NOW_PERSIST(const char* w) {
    InvokeId<void>(Nid::SET_WEATHER_TYPE_NOW_PERSIST, w);
}
inline void SET_GRAVITY_LEVEL(int lvl) {
    InvokeId<void>(Nid::SET_GRAVITY_LEVEL, lvl);
}
inline void SET_TIME_SCALE(float s) {
    InvokeId<void>(Nid::SET_TIME_SCALE, s);
}

// --- HUD / drawing ----------------------------------------------------------
inline void DRAW_RECT(float x, float y, float w, float h, int r, int g, int b, int a) {
    InvokeId<void>(Nid::DRAW_RECT, x, y, w, h, r, g, b, a);
}
inline void SET_TEXT_FONT(int f)        { InvokeId<void>(Nid::SET_TEXT_FONT, f); }
inline void SET_TEXT_SCALE(float s, float sz) { InvokeId<void>(Nid::SET_TEXT_SCALE, s, sz); }
inline void SET_TEXT_COLOUR(int r, int g, int b, int a) {
    InvokeId<void>(Nid::SET_TEXT_COLOUR, r, g, b, a);
}
inline void SET_TEXT_CENTRE(bool c)     { InvokeId<void>(Nid::SET_TEXT_CENTRE, c ? 1 : 0); }
inline void SET_TEXT_WRAP(float a, float b) { InvokeId<void>(Nid::SET_TEXT_WRAP, a, b); }
inline void SET_TEXT_DROPSHADOW()       { InvokeId<void>(Nid::SET_TEXT_DROPSHADOW, 0, 0, 0, 0, 0); }
inline void SET_TEXT_OUTLINE()          { InvokeId<void>(Nid::SET_TEXT_OUTLINE); }
inline void BEGIN_TEXT_COMMAND_DISPLAY_TEXT(const char* label) {
    InvokeId<void>(Nid::BEGIN_TEXT_COMMAND_DISPLAY_TEXT, label);
}
inline void ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(const char* text) {
    InvokeId<void>(Nid::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME, text);
}
inline void END_TEXT_COMMAND_DISPLAY_TEXT(float x, float y) {
    InvokeId<void>(Nid::END_TEXT_COMMAND_DISPLAY_TEXT, x, y);
}

} // namespace Natives
