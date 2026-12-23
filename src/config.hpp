#pragma once

#include <cstdint>

// ---------------------------------------------------------------------------
// Configuracao do plugin "GTAV Menu 1.05" (GoldHEN PRX)
//
// Alvo:
//   * PS4 desbloqueado com GoldHEN em firmware 13.52
//     (GoldHEN 2.4b18.11+; ver README - secao "Pesquisa")
//   * Grand Theft Auto V app-versions 01.05 e 01.38
//     CUSA00411 (EU) / CUSA00419 (US) / CUSA00880 (JP)
//
// Estrategia NAO usar offsets absolutos fixos do eboot (variam por regiao):
// a tabela de natives e localizada em runtime por padroes + varredura de
// instrucoes LEA/MOV RIP-relativas, e so e usada depois de uma validacao
// completa. Se qualquer etapa falhar, o plugin apenas notifica e limpa
// (fail-safe) - ele nao instala hook nenhum.
// ---------------------------------------------------------------------------

namespace Config {

inline constexpr const char* kPluginName    = "GTAV_Menu_105";
inline constexpr const char* kPluginDesc    = "Menu em jogo p/ GTA V 01.05/01.38 (Story Mode, offline)";
inline constexpr const char* kPluginAuthor  = "Vr";
inline constexpr uint32_t    kPluginVerHex  = 0x00010604u; // 1.06.01 no formato GoldHEN
inline constexpr const char* kPluginVersionStr = "1.06.4";
// Tag unica desta build: aparece em TODA notificacao de carregamento
// e no diagnostico de tela. Se essa tag nao aparecer, o .prx testado
// e' antigo (copia duplicada ou nao substituida).
inline constexpr const char* kBuildTag = "auto1";

// Texto curto exibido na notificacao de carregamento.
inline constexpr const char* kOpenHint = "Menu abre sozinho! Touchpad/L1+Direita reabre; segurar Touchpad fecha.";

// App-versions aceitas do GTA V (string de proc_info.version).
// 01.05 usa hashes day-1; a 01.38 usa hashes randomizados com
// crossmap em natives/crossmap138.hpp (PliskinDev). A 01.37 tambem
// e' tentada (crossmap137.hpp ainda vazio: sem dump publico) e cai
// no diagnostico de hashes. Titulos aceitos com outra versao tambem
// sao tentados - a validacao da tabela decide.
inline constexpr const char* kTargetGameVersions[] = { "01.05", "01.38" };

// Title IDs aceitos (comparacao de prefixo de 9 chars).
inline constexpr const char* kTargetTitles[] = {
    "CUSA00411", // EU
    "CUSA00419", // US
    "CUSA00880", // JP
};

// Espera (ms) antes da primeira varredura: o loader do GoldHEN injeta o
// plugin no inicio do processo; a tabela de natives so e populada durante
// a tela legal/boot do jogo.
inline constexpr uint32_t kInitDelayMs = 6000;

// Intervalo entre retentativas de localizar/popular a tabela (ms).
inline constexpr uint32_t kRetryDelayMs = 1000;
inline constexpr int      kMaxInitAttempts = 30;

// Hash do native usado como gancho por-frame (chamado o tempo todo pelos
// scripts do jogo a partir do thread de script - contexto correto p/
// desenhar com DRAW_RECT/texto). Hash canonico estavel desde o GTA V 1.00.
inline constexpr uint64_t kTickNativeHash = 0xF25D331DC2627BBCULL; // IS_PLAYER_ONLINE

// Padroes de bytes (estilo IDA, '?' = qualquer byte) que apontam para a
// NativeRegistrationTable (tabela de 256 buckets do scrNativeRegistration).
// Cada entrada: padrao, offset do disp32 RIP-relativo, tamanho da instrucao.
struct TablePattern {
    const char* pattern;
    int32_t     disp_offset;
    int32_t     insn_len;
    const char* label;
};

inline constexpr TablePattern kTablePatterns[] = {
    // Funcao de lookup da tabela (assinatura generica conhecida do RAGE):
    //   lea rcx, [table]; mov rdx, [rsi+rdi*8]; call ...; test rax,rax; jne
    { "48 8D 0D ? ? ? ? 48 8B 14 FA E8 ? ? ? ? 48 85 C0 75 0A", 3, 7, "lookup-generico" },
    // Funcao de inicializacao da tabela (padrao observado em builds PS4):
    //   push rbp; mov rbp,rsp; push r14; push rbx; lea r14, [table]; ...
    { "55 48 89 E5 41 56 53 4C 8D 35 ? ? ? ? 49 8B 9E 30 05 00 00", 10, 14, "init-ps4" },
    // Versoes frouxas das duas acima (o miolo depois do LEA muda entre
    // builds - ex.: 1.37): casam o prologo + LEA da tabela. Podem casar
    // em falsos positivos: por isso TODOS os matches sao iterados e
    // cada candidato passa pela validacao completa.
    { "55 48 89 E5 41 56 53 4C 8D 35 ? ? ? ?", 10, 14, "init-ps4-frouxo" },
    { "48 8D 0D ? ? ? ? 48 8B 14 FA", 3, 7, "lookup-frouxo" },
};
// Se nenhum padrao bater, faz-se uma varredura completa por instrucoes
// LEA/MOV RIP-relativas cujo alvo passe na validacao da tabela.

inline constexpr const char* kLogPath = "/data/GoldHEN/gtav_menu105.log";

} // namespace Config
