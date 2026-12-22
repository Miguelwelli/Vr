#pragma once

#include <cstdint>

// Crossmap day-1 -> hashes atuais do GTA V PS4 1.37 (CUSA00411/419).
//
// A Rockstar randomiza os hashes de natives a cada titulo do jogo
// (por isso menus verificados para 1.46+ usam um crossmap no invoker
// ou hashes por-patch; ver PliskinDev/ps4-gtav-natives e o Native
// Updater do 2much4u). Nesta tabela ficam SOMENTE os natives que o
// menu usa (par day1 -> atual). Enquanto estiver vazia, a 01.37 se
// comporta como day-1 - o que so funciona se aquela build nao for
// randomizada; a validacao de hashes criticos em main.cpp detecta o
// caso e loga um diagnostico (amostra de hashes da tabela).

namespace Natives {

struct CrossmapEntry {
    uint64_t day1;
    uint64_t current;
};

inline constexpr CrossmapEntry kCrossmap137[] = {
    {0, 0}, // placeholder vazio: preencher com um dump 1.37 confirmado
};

inline uint64_t Crossmap137Translate(uint64_t day1) {
    for (const CrossmapEntry& e : kCrossmap137) {
        if (e.day1 != 0 && e.day1 == day1) return e.current;
    }
    return day1;
}

} // namespace Natives
