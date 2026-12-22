#pragma once

#include "natives/invoker.hpp"

// ---------------------------------------------------------------------------
// Wrappers tipados das natives usadas por este menu.
//
// Todos os hashes abaixo sao os hashes canonicos do GTA V presentes desde
// a versao 1.00 do PS4 (conferidos contra o natives.h historico do
// PS4-GTA-V-Native-Caller, 2much4u) e portanto existem no GTA V 1.05.
// Hashes sao resolvidos em runtime contra a tabela do jogo; se um hash
// nao existir na build instalada, o wrapper vira um no-op seguro
// (INVOKER devolve zero sem chamar handler nulo).
// ---------------------------------------------------------------------------

namespace PLAYER {
inline Natives::Player PLAYER_ID() { return Natives::Invoker::Invoke<Natives::Player>(0x4F8644AF03D0E0D6ULL); }
inline Natives::Ped PLAYER_PED_ID() { return Natives::Invoker::Invoke<Natives::Ped>(0xD80958FC74E988A6ULL); }
inline bool IS_PLAYER_ONLINE() { return Natives::Invoker::Invoke<bool>(0xF25D331DC2627BBCULL); }
inline bool IS_PLAYER_PLAYING(Natives::Player p) { return Natives::Invoker::Invoke<bool>(0x5E9564D8246B909AULL, p); }
inline void SET_PLAYER_INVINCIBLE(Natives::Player p, bool t) { Natives::Invoker::Invoke<void>(0x239528EACDC3E7DEULL, p, t); }
inline void SET_PLAYER_WANTED_LEVEL(Natives::Player p, int lvl, bool disableNoMission) { Natives::Invoker::Invoke<void>(0x39FF19C64EF7DA5BULL, p, lvl, disableNoMission); }
inline void SET_PLAYER_WANTED_LEVEL_NOW(Natives::Player p, bool t) { Natives::Invoker::Invoke<void>(0xE0A7D1E497FFCD6FULL, p, t); }
inline void CLEAR_PLAYER_WANTED_LEVEL(Natives::Player p) { Natives::Invoker::Invoke<void>(0xB302540597885499ULL, p); }
inline void SET_MAX_WANTED_LEVEL(int maxLevel) { Natives::Invoker::Invoke<void>(0xAA5F02DB48D704B9ULL, maxLevel); }
inline void SET_RUN_SPRINT_MULTIPLIER_FOR_PLAYER(Natives::Player p, float m) { Natives::Invoker::Invoke<void>(0x6DB47AA77FD94E09ULL, p, m); }
inline void SET_SWIM_MULTIPLIER_FOR_PLAYER(Natives::Player p, float m) { Natives::Invoker::Invoke<void>(0xA91C6F0FF7D16A13ULL, p, m); }
inline void RESET_PLAYER_STAMINA(Natives::Player p) { Natives::Invoker::Invoke<void>(0xA6F312FCCE9C1DFEULL, p); }
inline void SET_PLAYER_WEAPON_DAMAGE_MODIFIER(Natives::Player p, float m) { Natives::Invoker::Invoke<void>(0xCE07B9F7817AADA3ULL, p, m); }
inline void SET_PLAYER_MELEE_WEAPON_DAMAGE_MODIFIER(Natives::Player p, float m) { Natives::Invoker::Invoke<void>(0x4A3DC7ECCC321032ULL, p, m); }
inline bool GET_ENTITY_PLAYER_IS_FREE_AIMING_AT(Natives::Player p, Natives::Entity* out) { return Natives::Invoker::Invoke<bool>(0x2975C866E6713290ULL, p, out); }
} // namespace PLAYER

namespace PED {
inline bool IS_PED_IN_ANY_VEHICLE(Natives::Ped ped, bool atGetIn) { return Natives::Invoker::Invoke<bool>(0x997ABD671D25CA0BULL, ped, atGetIn); }
inline Natives::Vehicle GET_VEHICLE_PED_IS_IN(Natives::Ped ped, bool includeLast) { return Natives::Invoker::Invoke<Natives::Vehicle>(0x9A9112A0FE9A4713ULL, ped, includeLast); }
inline void SET_PED_INTO_VEHICLE(Natives::Ped ped, Natives::Vehicle veh, int seat) { Natives::Invoker::Invoke<void>(0xF75B0D629E1C063DULL, ped, veh, seat); }
inline void SET_PED_ARMOUR(Natives::Ped ped, int amount) { Natives::Invoker::Invoke<void>(0xCEA04D83135264CCULL, ped, amount); }
inline void CLEAR_PED_BLOOD_DAMAGE(Natives::Ped ped) { Natives::Invoker::Invoke<void>(0x8FE22675A5A45817ULL, ped); }
inline void RESET_PED_VISIBLE_DAMAGE(Natives::Ped ped) { Natives::Invoker::Invoke<void>(0x3AC1F7B898F30C05ULL, ped); }
inline void SET_PED_CAN_RAGDOLL(Natives::Ped ped, bool t) { Natives::Invoker::Invoke<void>(0xB128377056A54E2AULL, ped, t); }
inline void SET_PED_CONFIG_FLAG(Natives::Ped ped, int flagId, bool value) { Natives::Invoker::Invoke<void>(0x1913FE4CBF41C463ULL, ped, flagId, value); }
inline bool IS_PED_SHOOTING(Natives::Ped ped) { return Natives::Invoker::Invoke<bool>(0x34616828CD07F1A1ULL, ped); }
inline bool GET_PED_LAST_WEAPON_IMPACT_COORD(Natives::Ped ped, Natives::Vector3Out* out) { return Natives::Invoker::Invoke<bool>(0x6C4D0409BA1A2BC2ULL, ped, out); }
inline Natives::Vector3 GET_PED_BONE_COORDS(Natives::Ped ped, int boneId, float ox, float oy, float oz) {
    return Natives::Invoker::Invoke<Natives::PaddedVector3>(0x17C07FC640E86B4EULL, ped, boneId, ox, oy, oz).ToVec3();
}
} // namespace PED

namespace ENTITY {
inline bool DOES_ENTITY_EXIST(Natives::Entity e) { return Natives::Invoker::Invoke<bool>(0x7239B21A38F536BAULL, e); }
inline void DELETE_ENTITY(Natives::Entity* e) { Natives::Invoker::Invoke<void>(0xAE3CBE5BF394C9C9ULL, e); }
inline void SET_ENTITY_AS_MISSION_ENTITY(Natives::Entity e, bool p1, bool p2) { Natives::Invoker::Invoke<void>(0xAD738C3085FE7E11ULL, e, p1, p2); }
inline Natives::Vector3 GET_ENTITY_COORDS(Natives::Entity e, bool alive) {
    return Natives::Invoker::Invoke<Natives::PaddedVector3>(0x3FEF770D40960D5AULL, e, alive).ToVec3();
}
inline void SET_ENTITY_COORDS(Natives::Entity e, float x, float y, float z, bool xAxis, bool yAxis, bool zAxis, bool clearArea) {
    Natives::Invoker::Invoke<void>(0x06843DA7060A026BULL, e, x, y, z, xAxis, yAxis, zAxis, clearArea);
}
inline void SET_ENTITY_COORDS_NO_OFFSET(Natives::Entity e, float x, float y, float z, bool xAxis, bool yAxis, bool zAxis, bool clearArea) {
    Natives::Invoker::Invoke<void>(0x239A3351AC1DA385ULL, e, x, y, z, xAxis, yAxis, zAxis, clearArea);
}
inline float GET_ENTITY_HEADING(Natives::Entity e) { return Natives::Invoker::Invoke<float>(0xE83D4F9BA2A38914ULL, e); }
inline void SET_ENTITY_HEADING(Natives::Entity e, float h) { Natives::Invoker::Invoke<void>(0x8E2530AA8ADA980EULL, e, h); }
inline float GET_ENTITY_SPEED(Natives::Entity e) { return Natives::Invoker::Invoke<float>(0xD5037BA82E12416FULL, e); }
inline Natives::Vector3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(Natives::Entity e, float ox, float oy, float oz) {
    return Natives::Invoker::Invoke<Natives::PaddedVector3>(0x1899F328B0E12848ULL, e, ox, oy, oz).ToVec3();
}
inline int GET_ENTITY_MAX_HEALTH(Natives::Entity e) { return Natives::Invoker::Invoke<int>(0x15D757606D170C3CULL, e); }
inline void SET_ENTITY_HEALTH(Natives::Entity e, int health) { Natives::Invoker::Invoke<void>(0x6B76DC1F3AE6E6A3ULL, e, health); }
inline void SET_ENTITY_INVINCIBLE(Natives::Entity e, bool t) { Natives::Invoker::Invoke<void>(0x3882114BDE571AD4ULL, e, t); }
inline void SET_ENTITY_VISIBLE(Natives::Entity e, bool visible, bool unk) { Natives::Invoker::Invoke<void>(0xEA1C610A04DB6BBBULL, e, visible, unk); }
} // namespace ENTITY

namespace VEHICLE {
inline Natives::Vehicle CREATE_VEHICLE(Natives::Hash model, float x, float y, float z, float heading, bool isNetwork, bool netMission) {
    return Natives::Invoker::Invoke<Natives::Vehicle>(0xAF35D0D2583051B0ULL, model, x, y, z, heading, isNetwork, netMission);
}
inline void SET_VEHICLE_FIXED(Natives::Vehicle v) { Natives::Invoker::Invoke<void>(0x115722B1B9C14C1CULL, v); }
inline void SET_VEHICLE_DIRT_LEVEL(Natives::Vehicle v, float dirt) { Natives::Invoker::Invoke<void>(0x79D3B596FE44EE8BULL, v, dirt); }
inline void SET_VEHICLE_CUSTOM_PRIMARY_COLOUR(Natives::Vehicle v, int r, int g, int b) { Natives::Invoker::Invoke<void>(0x7141766F91D15BEAULL, v, r, g, b); }
inline void SET_VEHICLE_CUSTOM_SECONDARY_COLOUR(Natives::Vehicle v, int r, int g, int b) { Natives::Invoker::Invoke<void>(0x36CED73BFED89754ULL, v, r, g, b); }
inline void SET_VEHICLE_FORWARD_SPEED(Natives::Vehicle v, float s) { Natives::Invoker::Invoke<void>(0xAB54A438726D25D5ULL, v, s); }
inline void SET_VEHICLE_MOD_KIT(Natives::Vehicle v, int kit) { Natives::Invoker::Invoke<void>(0x1F2AA07F00B3217AULL, v, kit); }
inline int GET_NUM_VEHICLE_MODS(Natives::Vehicle v, int modType) { return Natives::Invoker::Invoke<int>(0xE38E9162A2500646ULL, v, modType); }
inline void SET_VEHICLE_MOD(Natives::Vehicle v, int modType, int modIndex, bool customTires) { Natives::Invoker::Invoke<void>(0x6AF0636DDEDCB6DDULL, v, modType, modIndex, customTires); }
inline void TOGGLE_VEHICLE_MOD(Natives::Vehicle v, int modType, bool t) { Natives::Invoker::Invoke<void>(0x2A1F4F37F95BAD08ULL, v, modType, t); }
inline void SET_VEHICLE_TYRES_CAN_BURST(Natives::Vehicle v, bool t) { Natives::Invoker::Invoke<void>(0xEB9DC3C7D8596C46ULL, v, t); }
inline void SET_VEHICLE_ENGINE_ON(Natives::Vehicle v, bool on, bool instantly, bool noAutoTurn) { Natives::Invoker::Invoke<void>(0x2497C4717C8B881EULL, v, on, instantly, noAutoTurn); }
inline void SET_VEHICLE_GRAVITY(Natives::Vehicle v, bool t) { Natives::Invoker::Invoke<void>(0x89F149B6131E57DAULL, v, t); }
inline void DELETE_VEHICLE(Natives::Vehicle* v) { Natives::Invoker::Invoke<void>(0xEA386986E786A54FULL, v); }
} // namespace VEHICLE

namespace WEAPON {
inline void GIVE_DELAYED_WEAPON_TO_PED(Natives::Ped ped, Natives::Hash weapon, int ammo, bool equipNow) {
    Natives::Invoker::Invoke<void>(0xB282DC6EBD803C75ULL, ped, weapon, ammo, equipNow);
}
inline void SET_PED_INFINITE_AMMO(Natives::Ped ped, bool t, Natives::Hash weaponHash) {
    Natives::Invoker::Invoke<void>(0x3EDCB0505123623BULL, ped, t, weaponHash);
}
inline void SET_PED_INFINITE_AMMO_CLIP(Natives::Ped ped, bool t) { Natives::Invoker::Invoke<void>(0x183DADC6AA953186ULL, ped, t); }
inline Natives::Hash GET_SELECTED_PED_WEAPON(Natives::Ped ped) { return Natives::Invoker::Invoke<Natives::Hash>(0x0A6DB4965674D243ULL, ped); }
} // namespace WEAPON

namespace STREAMING {
inline bool IS_MODEL_IN_CDIMAGE(Natives::Hash model) { return Natives::Invoker::Invoke<bool>(0x35B9E0803292B641ULL, model); }
inline bool IS_MODEL_A_VEHICLE(Natives::Hash model) { return Natives::Invoker::Invoke<bool>(0x19AAC8F07BFEC53EULL, model); }
inline void REQUEST_MODEL(Natives::Hash model) { Natives::Invoker::Invoke<void>(0x963D27A58DF860ACULL, model); }
inline bool HAS_MODEL_LOADED(Natives::Hash model) { return Natives::Invoker::Invoke<bool>(0x98A4EB5D89A0C952ULL, model); }
inline void SET_MODEL_AS_NO_LONGER_NEEDED(Natives::Hash model) { Natives::Invoker::Invoke<void>(0xE532F5D78798DAABULL, model); }
} // namespace STREAMING

namespace GRAPHICS {
inline void DRAW_RECT(float x, float y, float w, float h, int r, int g, int b, int a) {
    Natives::Invoker::Invoke<void>(0x3A618A217E5154F0ULL, x, y, w, h, r, g, b, a);
}
} // namespace GRAPHICS

namespace HUD {
inline void SET_TEXT_FONT(int font) { Natives::Invoker::Invoke<void>(0x66E0276CC5F6B9DAULL, font); }
inline void SET_TEXT_SCALE(float scaleX, float scaleY) { Natives::Invoker::Invoke<void>(0x07C837F9A01C34C9ULL, scaleX, scaleY); }
inline void SET_TEXT_COLOUR(int r, int g, int b, int a) { Natives::Invoker::Invoke<void>(0xBE6B23FFA53FB442ULL, r, g, b, a); }
inline void SET_TEXT_DROP_SHADOW() { Natives::Invoker::Invoke<void>(0x1CA3E9EAC9D93E5EULL); }
inline void SET_TEXT_CENTRE(bool t) { Natives::Invoker::Invoke<void>(0xC02F4DBFB51D988BULL, t); }
inline void SET_TEXT_RIGHT_JUSTIFY(bool t) { Natives::Invoker::Invoke<void>(0x6B3C4650BC8BEE47ULL, t); }
inline void SET_TEXT_WRAP(float start, float end) { Natives::Invoker::Invoke<void>(0x63145D9C883A1A70ULL, start, end); }
inline void BEGIN_TEXT_COMMAND_DISPLAY_TEXT(const char* text) { Natives::Invoker::Invoke<void>(0x25FBB336DF1804CBULL, text); }
inline void ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(const char* text) { Natives::Invoker::Invoke<void>(0x6C188BE134E074AAULL, text); }
inline void END_TEXT_COMMAND_DISPLAY_TEXT(float x, float y) { Natives::Invoker::Invoke<void>(0xCD015E5BB0D96A57ULL, x, y); }
inline void BEGIN_TEXT_COMMAND_THEFEED_POST(const char* text) { Natives::Invoker::Invoke<void>(0x202709F4C58A0424ULL, text); }
inline int END_TEXT_COMMAND_THEFEED_POST_TICKER(bool important, bool hasTokens) { return Natives::Invoker::Invoke<int>(0x2ED7843F8F801023ULL, important, hasTokens); }
inline Natives::Blip GET_FIRST_BLIP_INFO_ID(int sprite) { return Natives::Invoker::Invoke<Natives::Blip>(0x1BEDE233E6CD2A1FULL, sprite); }
inline bool DOES_BLIP_EXIST(Natives::Blip blip) { return Natives::Invoker::Invoke<bool>(0xA6DB27D19ECBB7DAULL, blip); }
inline Natives::Vector3 GET_BLIP_INFO_ID_COORD(Natives::Blip blip) {
    return Natives::Invoker::Invoke<Natives::PaddedVector3>(0xFA7C7F0AADF25D09ULL, blip).ToVec3();
}
} // namespace HUD

namespace PAD {
inline bool IS_DISABLED_CONTROL_PRESSED(int padIndex, int control) { return Natives::Invoker::Invoke<bool>(0xE2587F8CBBD87B1DULL, padIndex, control); }
inline bool IS_DISABLED_CONTROL_JUST_PRESSED(int padIndex, int control) { return Natives::Invoker::Invoke<bool>(0x91AEF906BCA88877ULL, padIndex, control); }
inline bool IS_CONTROL_PRESSED(int padIndex, int control) { return Natives::Invoker::Invoke<bool>(0xF3A21BCD95725A4AULL, padIndex, control); }
inline bool IS_CONTROL_JUST_PRESSED(int padIndex, int control) { return Natives::Invoker::Invoke<bool>(0x580417101DDB492FULL, padIndex, control); }
inline float GET_CONTROL_VALUE(int padIndex, int control) { return Natives::Invoker::Invoke<float>(0xD95E79E8686D2C27ULL, padIndex, control); }
inline float GET_CONTROL_NORMAL_VALUE(int padIndex, int control) { return Natives::Invoker::Invoke<float>(0xEC3C9B8D5327B563ULL, padIndex, control); }
inline void DISABLE_CONTROL_ACTION(int padIndex, int control, bool disable) { Natives::Invoker::Invoke<void>(0xFE99B66D079CF6BCULL, padIndex, control, disable); }
inline void SET_INPUT_EXCLUSIVE(int padIndex, int control) { Natives::Invoker::Invoke<void>(0xEDE476E5EE29EDB1ULL, padIndex, control); }
} // namespace PAD

namespace AUDIO {
inline void PLAY_SOUND_FRONTEND(int soundId, const char* audioName, const char* audioRef, bool p3) {
    Natives::Invoker::Invoke<void>(0x67C540AA08E4A6F5ULL, soundId, audioName, audioRef, p3);
}
} // namespace AUDIO

namespace MISC {
inline int GET_FRAME_COUNT() { return Natives::Invoker::Invoke<int>(0xFC8202EFC642E6F2ULL); }
inline void SET_SUPER_JUMP_THIS_FRAME(Natives::Player p) { Natives::Invoker::Invoke<void>(0x57FFF03E423A4C0BULL, p); }
inline void SET_EXPLOSIVE_MELEE_THIS_FRAME(Natives::Player p) { Natives::Invoker::Invoke<void>(0xFF1BED81BFDC0FE0ULL, p); }
inline void SET_EXPLOSIVE_AMMO_THIS_FRAME(Natives::Player p) { Natives::Invoker::Invoke<void>(0xA66C71C98D5F2CFBULL, p); }
inline void SET_FIRE_AMMO_THIS_FRAME(Natives::Player p) { Natives::Invoker::Invoke<void>(0x11879CDD803D30F4ULL, p); }
inline void SET_WEATHER_TYPE_NOW_PERSIST(const char* weather) { Natives::Invoker::Invoke<void>(0xED712CA327900C8AULL, weather); }
inline void CLEAR_WEATHER_TYPE_PERSIST() { Natives::Invoker::Invoke<void>(0xCCC39339BEF76CF5ULL); }
inline void SET_GRAVITY_LEVEL(int level) { Natives::Invoker::Invoke<void>(0x740E14FAD5842351ULL, level); }
inline void SET_TIME_SCALE(float scale) { Natives::Invoker::Invoke<void>(0x1D408577D440E81EULL, scale); }
inline bool GET_GROUND_Z_FOR_3D_COORD(float x, float y, float z, float* groundZ, bool unk) {
    return Natives::Invoker::Invoke<bool>(0xC906A7DAB05C8D2BULL, x, y, z, groundZ, unk);
}
inline void SHOOT_SINGLE_BULLET_BETWEEN_COORDS(float x1, float y1, float z1, float x2, float y2, float z2,
                                              int damage, bool p7, Natives::Hash weapon, Natives::Ped owner,
                                              bool audible, bool invisible, float speed) {
    Natives::Invoker::Invoke<void>(0x867654CBC7606F2CULL, x1, y1, z1, x2, y2, z2, damage, p7, weapon, owner, audible, invisible, speed);
}
} // namespace MISC

namespace CLOCK {
inline void SET_CLOCK_TIME(int hour, int minute, int second) { Natives::Invoker::Invoke<void>(0x47C3B5848C3E45D8ULL, hour, minute, second); }
inline int GET_CLOCK_HOURS() { return Natives::Invoker::Invoke<int>(0x25223CA6B4D20B7FULL); }
inline void PAUSE_CLOCK(bool t) { Natives::Invoker::Invoke<void>(0x4055E40BD2DBEC1DULL, t); }
} // namespace CLOCK

namespace STATS {
inline bool STAT_GET_INT(Natives::Hash statHash, int* outVal, int p2) { return Natives::Invoker::Invoke<bool>(0x767FBC2AC802EF3DULL, statHash, outVal, p2); }
inline bool STAT_SET_INT(Natives::Hash statHash, int value, bool save) { return Natives::Invoker::Invoke<bool>(0xB3271D7AB655B441ULL, statHash, value, save); }
} // namespace STATS
