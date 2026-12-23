# GTAV Menu 1.05 — Plugin GoldHEN para PS4

Plugin **GoldHEN (.prx)** que, quando ativado, mostra **um menu dentro do
GTA V** (desenhado com as natives do próprio jogo: retângulos + texto),
navegável pelo controle, no **Modo História**.

| | Alvo |
|---|---|
| Console | PS4 desbloqueado |
| Firmware PS4 | **13.52** |
| Jailbreak / HEN | **GoldHEN 2.4b18.11 ou mais novo** (com Plugin Loader ligado) |
| Jogo | Grand Theft Auto V, app-version **01.05 / 01.38** |
| Title IDs | `CUSA00411` (EU) · `CUSA00419` (US) · `CUSA00880` (JP) |

> ⚠️ **Uso somente no Modo História, offline.** Nunca abra este menu no
> GTA Online nem fique logado na PSN com mods ativos (risco de banimento).
> Use este plugin apenas no seu próprio console desbloqueado.

---

## Como instalar

### Opção A — baixar o `.prx` já compilado
1. Vá em **Actions → Build GTAV Menu 1.05 (.prx) → último build concluído**.
2. Baixe o artefato **`gtav-menu105-prx`** e extraia `gtav_menu105.prx`.
   (Em releases marcadas com tag `v*`, o `.prx` também fica na página Releases.)

### Opção B — compilar você mesmo
Veja [Compilando](#compilando) abaixo.

### No PS4
1. Abra o menu do GoldHEN e **ative o Plugin Loader**
   (*Settings → GoldHEN → Plugin Settings → Enable Plugin Loader*).
2. Copie `gtav_menu105.prx` para **`/data/GoldHEN/plugins/`**
   (via FTP do GoldHEN na porta 2121, USB ou gerenciador de arquivos).
3. Edite **`/data/GoldHEN/plugins.ini`** — a seção precisa ser a da **sua**
   cópia do jogo (copie de [`plugins.ini.example`](plugins.ini.example)):

   ```
   [CUSA00419]
   /data/GoldHEN/plugins/gtav_menu105.prx
   ```
   *(Use `CUSA00411` se a sua cópia for a europeia.)*

4. Abra o GTA V (versão **01.05 ou 01.38**) e entre no **Modo História**.
5. Devem aparecer as notificações *"GTAV_Menu_105 v1.06.5: plugin carregado.
   Procurando tabela de natives..."* e, ao terminar,
   *"GTAV_Menu_105 v1.06.5 carregado (CUSA00411 01.38)! Aperte o Touchpad p/ abrir o menu."*
6. **Aperte o Touchpad** (ou segure **L1** e aperte **Direita**) para abrir/fechar o menu.

### Controles
| Ação | Controle |
|---|---|
| Abrir / fechar | **Touchpad** ou **L1 + Direita** (aperte e solte) |
| Navegar | **Cima / Baixo** (D-Pad) |
| Confirmar / ligar-desligar | **X** |
| Ajustar lista | **Esquerda / Direita** |
| Voltar / sair | **O** |
| Diagnóstico de botões | Caixa no canto superior esquerdo mostra os IDs de controle disparados (tag `scan5` = build atual; desligável em Definições) |

> Enquanto o menu está aberto, os controles do personagem são
> desabilitados (ele não anda/luta atrás do menu) e voltam ao fechar.

---

## O que o menu faz

- **Jogador** — Modo Deus, Nunca Procurado, Super Pulo, Corrida/Natação
  rápidas, Stamina infinita, Soco explosivo, Invisível, Sem Ragdoll,
  Curar + colete, nível de procurado, **+ $1.000.000** no modo história.
- **Armas** — dar todas as armas da 1.05, munição infinita, sem recarga,
  munição explosiva/de fogo, matar com 1 tiro, cadência rápida,
  arma do teleporte, arma de deletar e arma de veículos.
- **Veículos** — criador de veículos por categoria (modelos conferidos
  contra a CDIMAGE da 1.05), modo deus do veículo, reparar/lavar,
  turbinar, buzina turbo (L3), pintura arco-íris, cinto, sem gravidade
  e velocímetro em tela.
- **Teleporte** — ir ao marcador do mapa, pular 50 m à frente e pontos
  fixos (Maze Bank, Chiliad, Aeroporto, Fort Zancudo etc.).
- **Mundo e Hora** — avançar hora, horas fixas, congelar o relógio,
  clima, gravidade e escala de tempo.
- **Definições** — 4 temas, tecla de abertura, sons, **resetar tudo**,
  **descarregar o plugin com segurança** e a tela **Sobre** (título,
  versão, natives resolvidas detectadas no seu jogo).

Tudo que é ligado pode ser desligado: ao desligar, o valor padrão do jogo
é restaurado na hora (ex.: multiplicadores voltam para 1.0).

---

## Compilando

Requisitos: [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
+ LLVM/LLD + [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK).

```bash
git clone https://github.com/GoldHEN/GoldHEN_Plugins_SDK external/GoldHEN_Plugins_SDK
export OO_PS4_TOOLCHAIN=/caminho/PS4Toolchain
make -C external/GoldHEN_Plugins_SDK PRINTF=1
make                 # gera build/gtav_menu105.prx
```

Testes de lógica no PC (sem toolchain, sem console):

```bash
make host-test       # scanner, validação da tabela de natives, invoker, navegação
```

O GitHub Actions (`.github/workflows/build.yml`) roda os testes de host
e compila o `.prx` a cada push/pull request.

---

## Como funciona (e por que ele não deveria travar o jogo)

1. **Entrada correta de plugin GoldHEN**: `module_start/stop` vazios e
   todo o trabalho em `plugin_load` (padrão oficial do repositório
   GoldHEN_Plugins_Repository). Uma thread de init espera o boot do jogo.
2. **Confere título e versão** (`CUSA00411/419/880`, app `01.05`/`01.38`) via
   `sys_sdk_proc_info`. Se a versão detectada for outra, ele avisa e
   **encerra sem instalar hook nenhum**.
3. **Localiza a tabela de natives em runtime** — nada de offsets fixos
   colados (que variam por região): primeiro por padrões de bytes
   conhecidos, depois por varredura de instruções `LEA/MOV` RIP-relativas.
   Cada candidato só é aceito depois de **validação completa**
   (256 buckets, hashes no bucket certo, handlers executáveis,
   milhares de natives) **e** de as natives críticas do menu existirem.
   Os segmentos do eboot são obtidos da base do processo
   (`sys_sdk_proc_info` + `sceKernelGetModuleInfoFromAddr`/program headers
   ELF), e como **os nós da tabela ficam no heap do jogo**, toda leitura
   é precedida de `sceKernelQueryMemoryProtection` — endereço não
   mapeado é rejeitado sem crash.
4. **Gancho por-frame**: detour x64 verificado no handler de
   `IS_PLAYER_ONLINE` (com fallback de troca do handler na tabela;
   chamado o tempo todo pelos scripts, no thread de script — é esse
   contexto que faz `DRAW_RECT`/texto aparecerem na tela). O menu roda
   uma vez por frame (`GET_FRAME_COUNT`), com guarda anti-reentrância.
   O link usa `--export-dynamic`: o loader do GoldHEN encontra
   `plugin_load` via `sceKernelDlsym` (`.dynsym`) — sem isso o plugin
   é ignorado em silêncio (bug confirmado em console real).
5. **Invoker seguro**: hash não encontrado = a chamada vira um no-op que
   devolve zero. Nenhum handler nulo é chamado.
6. **Log de diagnóstico** em **`/data/GoldHEN/gtav_menu105.log`** com
   título, versão, segmentos, padrões testados e estatísticas da tabela.

---

## Solução de problemas

| Sintoma | O que conferir |
|---|---|
| Nenhuma notificação ao abrir o GTA | Plugin Loader ligado? `.prx` em `/data/GoldHEN/plugins/`? Seção do `plugins.ini` com o Title ID **exato** da sua cópia? GoldHEN reativado após ligar o PS4? |
| Notificação "hashes desta versão não são reconhecidos" | A tabela foi encontrada, mas esta build usa hashes randomizados sem crossmap ainda (ex.: **01.37**; a **01.38** já vem com crossmap). Na 01.37, envie o log `/data/GoldHEN/gtav_menu105.log` (linhas "amostra de hashes"). |
| Notificação "não localizei a tabela de natives" | Nenhuma estratégia de localização achou a tabela (padrões, referências RIP/movabs diretas e indiretas, caça direta/indireta pela estrutura). Envie o **trecho final** do log `/data/GoldHEN/gtav_menu105.log` (depois do último `plugin_load [scan5]`): as linhas `diag (...)` e `referencias unicas` mostram onde falhou. |
| Notificação "tabela localizada, mas não validada" | Uma estrutura de tabela foi achada, mas a validação estrita rejeitou. As linhas `diag`, `melhor candidato fraco` e `tick lenient` no log mostram o motivo — envie o trecho final do log. |
| Notificação "não localizei a tabela de natives" | Envie o conteúdo de `/data/GoldHEN/gtav_menu105.log`. As linhas `candidato (...) aceitavel=0/1` mostram o que foi encontrado. |
| Menu não abre | Você está no Modo História com o mundo carregado? Aperte o **Touchpad** uma vez (não segure — aperte e solte). Dá para trocar a tecla em Definições. |
| Jogo fecha (crash) ao abrir | Desabilite a linha do plugin no `plugins.ini` e reabra o jogo: se parar, mande o log. Nunca jogue online para "testar". |
| Opção/compra de veículo não funciona | Modelos que não existem na 1.05 são rejeitados com aviso — comportamento esperado. |

---

## Honestidade sobre testes

Este código foi **compilado de verdade** (toolchain OpenOrbis + SDK
GoldHEN, via CI) e a lógica pura (scanner, validador da tabela, invoker
e navegação) é coberta por testes de host (`make host-test`).
Ele **não foi executado num PS4 físico nesta sessão** — nenhum código
GoldHEN pode ser validado 100% sem o console. Por isso o desenho é
**fail-safe**: se a tabela de natives da *sua* 1.05 diferir do esperado,
o plugin apenas registra no log e não instala hook, em vez de travar o
jogo. O primeiro teste deve ser no Modo História, com o log aberto.

---

## Estrutura do repositório

```
src/
  main.cpp                 plugin_load/unload + descoberta da tabela + hook
  config.hpp               titulo/versao alvo, padroes de busca
  core/
    scanner.*              busca de padroes AOB + RIP relativo
    native_table.*         validacao segura da scrNativeRegistrationTable
    memory_ranges.hpp      intervalos de memoria (toda leitura e conferida)
  natives/
    invoker.*              contexto de chamada + resolvedor de hashes
    natives.hpp            natives usadas (hashes canonicos desde a 1.00)
  menu/
    menu_logic.hpp         navegacao (puro, testado no host)
    menu_ui.*              desenho/texto/input dentro do jogo
    features.*             as funcionalidades (PT-BR)
  ps4/
    platform.*             notificacao, log em arquivo, info do processo
tests/host_tests.cpp       testes de PC
plugins.ini.example        exemplo para /data/GoldHEN/plugins.ini
```

## Pesquisa que embasou o projeto

- GoldHEN 2.4b18.11+ com suporte ao firmware 13.52 (plugins, FTP, debug settings):
  <https://onejailbreak.com/blog/ps4-13-52-jailbreak-adds-goldhen-2-4b18-11-support/>
- Formato oficial de plugin GoldHEN (`plugin_load`, `module_start` vazio,
  `g_plugin*`, `plugins.ini` por title ID):
  <https://github.com/GoldHEN/GoldHEN_Plugins_Repository> ·
  <https://github.com/GoldHEN/GoldHEN_Plugins_SDK>
- Como natives/tabela de registro funcionam no GTA V PS4 e o gancho em
  `IS_PLAYER_ONLINE` (hashes da 1.00 = hashes canônicos usados aqui):
  <https://github.com/2much4u/PS4-GTA-V-Native-Caller>
- Menus GoldHEN existentes para GTA V (Lotus/Scorpion) confirmam o fluxo
  de instalação (`/data/GoldHEN/plugins/` + `plugins.ini` + Plugin Loader):
  <https://github.com/illusionyy/PS4-GTAV-Lotus-SPRX-Release>
