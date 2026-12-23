#pragma once

#include <cstdint>

// Crossmap day-1 -> hashes atuais do GTA V PS4 1.37 (CUSA00411/419).
//
// A Rockstar randomiza os hashes a cada titulo (ver Native Updater do
// 2much4u / PliskinDev ps4-gtav-natives para builds mais novas).
// Se esta tabela estiver vazia, a 1.37 se comporta como day-1 (vale
// apenas se aquela build nao for randomizada); a validacao de hashes
// criticos em main.cpp detecta o caso e loga o diagnostico (amostra).
// Preencher a partir de um dump publico 1.37 (pares day1->atual dos
// natives usados pelo menu). A 1.38 ja tem mapa: ver crossmap138.hpp.

namespace Natives {

struct Crossmap137Entry {
    uint64_t day1;
    uint64_t current;
};

inline constexpr Crossmap137Entry kCrossmap137[] = {
    {0, 0}, // placeholder vazio: preencher com um dump 1.37 confirmado
};

inline uint64_t Crossmap137Translate(uint64_t day1) {
    for (const Crossmap137Entry& e : kCrossmap137) {
        if (e.day1 != 0 && e.day1 == day1) return e.current;
    }
    return day1;
}

} // namespace Natives
