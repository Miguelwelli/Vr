# Cuphead PRX — Menu de cheats para PS4 (GoldHEN)

Plugin `.prx` com menu in-game para o jogo **Cuphead** em PS4 jailbreak (GoldHEN),
firmware **13.52** (compatível com demais firmware suportados pelo GoldHEN).

- **Títulos**: `CUSA20469` e `CUSA20499` (as duas variantes regionais —
  deixe as duas seções no `plugins.ini`)
- **Abertura do menu**: `L3 + R3` (botões analógicos)

## Opções do menu

| Opção | O que faz |
|---|---|
| **VIDAS +1** | `←`/`→` ajusta o número de corações (1–9), `X` aplica. Aplica no máximo e na vida atual. |
| **VIDA CHEIA** | Restaura a vida atual para o máximo. |
| **GOD MODE** | Zera o dano recebido (hook no cálculo de dano). |
| **SUPER INFINITO** | Super sempre disponível (barra nunca esvazia). |
| **SUPER CHEIO** | Preenche a barra de super (50.0). |
| **OURO INFINITO** | Ouro travado em 50 (patch do cheat oficial, com verificação de bytes). |
| **ARMA** | `←`/`→` escolhe a arma: Peashooter, Spread, Charge, Roundabout, Lobber. |
| **STATUS** | Painel com versão, status dos patches, objeto, loadout e arma atual. |

Controles com o menu aberto:

- `↑` / `↓` — seleciona a opção
- `←` / `→` — ajusta valor (vidas / arma) ou navega
- `X` — ativa/desativa a opção
- `L3 + R3` — fecha o menu

## Instalação

1. Baixe o **`cuphead_prx.prx`** na página de Releases:
   [github.com/Miguelwelli/Vr/releases](https://github.com/Miguelwelli/Vr/releases)
   (também disponível em *Actions → Build plugin → Artifacts*).
2. Copie o arquivo para o PS4, por FTP/USB, em:
   ```
   /data/GoldHEN/plugins/cuphead_prx.prx
   ```
3. Edite (ou crie) o arquivo `/data/GoldHEN/plugins.ini` e adicione
   (**deixe as duas seções — não precisa saber o Title ID do seu jogo**,
   o GoldHEN ignora a seção que não corresponde ao jogo em execução):

   ```ini
   [CUSA20469]
   /data/GoldHEN/plugins/cuphead_prx.prx

   [CUSA20499]
   /data/GoldHEN/plugins/cuphead_prx.prx
   ```
4. Ative o carregamento de plugins no menu do GoldHEN
   (*Settings → Enable PS5/PS4 Payloads / Enable Plugins*).
5. Inicie o Cuphead. Uma notificação confirma o carregamento
   (`Cuphead MOD carregado!`).
6. Aperte **L3 + R3** para abrir o menu.

## 🔍 Solução de problemas

**Sintoma: nada acontece (sem notificação, sem menu, sem log)**

1. **Nome do arquivo**: o caminho no `plugins.ini` precisa ser **idêntico** ao
   arquivo copiado. Se você baixou `cuphead_prx_final.prx` (release antiga),
   renomeie para `cuphead_prx.prx` **ou** ajuste o `plugins.ini` para o nome
   real do arquivo.
2. **Seções do `plugins.ini`**: deixe **as duas** seções ativas
   (`[CUSA20469]` e `[CUSA20499]`) — assim não precisa saber qual é a do
   seu jogo; o GoldHEN ignora a que não está em execução.
3. **Plugins habilitados**: no menu do GoldHEN, ative
   *Enable PS4 Payloads / Enable Plugins* (o nome varia por versão).
4. **Reinicie o jogo totalmente** (Options → Fechar jogo) depois de mexer no
   `plugins.ini` — o GoldHEN só lê o ini na inicialização do jogo.
5. **Log em arquivo**: o plugin grava tudo em (qualquer um que conseguir
   criar recebe o log — confira os três, via FTP):
   - **`/data/GoldHEN/cuphead_prx.log`**
   - **`/tmp/cuphead_prx.log`**
   - **`/data/GoldHEN/plugins/cuphead_prx.log`**

   Interpretando:
   - **Nenhum dos três existe** → o plugin não foi carregado (revise 1–4).
   - Existe e termina com `=== cuphead_prx plugin_load OK ===` → carregou;
     me mande o conteúdo se o menu ainda não abrir.
   - Existe e termina com `game_init OK` → tudo ativo; se ainda faltar
     notificação/menu, o conteúdo diz onde parou.
6. **Teste de baseline**: carregue outro plugin conhecido (ex.
   `game_patch.prx` do GoldHEN_Plugins_Repository) no mesmo `plugins.ini`
   para confirmar que carregamento de plugins está funcionando no seu console.

**Sintoma: agora o jogo dá ERRO ao abrir** (depois de colocar o plugin no ini)

- Isso significa que as seções do `plugins.ini` **estão corretas** (o GoldHEN
  tentou carregar o plugin) — o erro é na hora de carregar o `.prx`.
- Causa nº 1: **o nome do arquivo não bate com o caminho do ini**. O ini
  aponta para `/data/GoldHEN/plugins/cuphead_prx.prx`; renomeie o arquivo no
  console para **exatamente** `cuphead_prx.prx` (sem `_final`, sem `.prx`
  duplicado).
- Se o nome já está certo: me mande (a) o texto/foto da mensagem de erro
  **com o código exato** (ex.: `CE-34878-0`), (b) a lista de arquivos de
  `/data/GoldHEN/plugins/`, (c) o conteúdo de qualquer um dos três logs
  listados acima (se existirem).
- **Sucessos outros plugins?** Se você tinha `[default]` no `plugins.ini`
  (game_patch, frame_logger, gamepad_helper…), o bloco novo substituiu o
  arquivo inteiro — para voltá-los, acrescente:
  ```ini
  [default]
  /data/GoldHEN/plugins/game_patch.prx
  ```
- Para voltar ao estado normal enquanto isso, comente as linhas do plugin no
  `plugins.ini` com `;` — o jogo volta a abrir sem o menu.

**Sintoma: o log aparece mas o menu não abre**

- Confira se `pad hook active (ReadState ...)` aparece no log (significa que
  o hook do controle está ativo) e se `menu OPEN` aparece ao apertar L3+R3.
- Se `menu OPEN` aparece mas não há imagem: o log dirá
  `overlay=0` (overlay indisponível) — nesse caso use as notificações.

## Como funciona (resumo técnico)

- **Vidas / super / god**: hook de6 bytes no código do jogo
  (`sub r12d,r11d; mov [r14+0x6C],r12d` e `vmovss [rax+0x74],xmm0`),
  desviado para uma *cave* própria de 95 bytes escrita em uma região zero
  do executável. A cave grava o objeto capturado (`r14`/`rax`) em um bloco
  de dados em segmento gravável (sem `mprotect`), e os flags do menu (god /
  super infinito) são escritos direto do plugin nesse bloco.
- **Ouro**: patch estático do cheat oficial (site `+0x806CEE94` → cave
  `+0x1583C80`), aplicado somente se os bytes originais estiverem intactos.
- **Armas**: o plugin localiza o `PlayerLoadout` no objeto do jogo
  (candidatos `obj+0x10..0x140`) e escreve o valor da arma — enum com
  *hash* (`1456773641` Peashooter etc.) ou índice simples `0..4`, detectado
  em runtime.
- **Menu**: leitura do controle via hook em `scePadReadState`/`scePadRead`;
  overlay desenhado direto nos buffers do `sceVideoOut` (RGBA8/A8B8G8R8
  linear). Sem suporte a overlay, tudo aparece por notificações.
- Todos os endereços são validados por **expect-gate**: a gravação só
  acontece se os bytes originais conferem — build diferente falha sem
  quebrar o jogo (fail-closed).

## Compilando

O build usa o toolchain OpenOrbis + GoldHEN SDK (igual aos plugins oficiais):

```sh
export OO_PS4_TOOLCHAIN=/caminho/PS4Toolchain
export GOLDHEN_SDK=/caminho/GoldHEN_Plugins_SDK
make -C $GOLDHEN_SDK PRINTF=1 DEBUGFLAGS=1   # uma vez
make                                          # gera build/cuphead_prx_final.prx
```

Ou apenas dispare um push — o workflow **Build plugin** (GitHub Actions)
compila e publica o `.prx` nos artefatos.

## Créditos

- [GoldHEN Plugins SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) / [Plugins Repository](https://github.com/GoldHEN/GoldHEN_Plugins_Repository) (padrões de hook/notificação)
- [GoldHEN Cheat Repository](https://github.com/GoldHEN/GoldHEN_Cheat_Repository) — cheats do Cuphead (Saso)
- [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
- Decompilação de referência: EKQRCalamity/Assemblies-Unity-Games

## Aviso

Use por sua conta e risco. O plugin restaura todos os patches ao descarregar
(`plugin_unload`) e usa verificações de bytes para não alterar um jogo em
build inesperado.
