# Lume TV — launcher de TV Box (Android)

Launcher de tela inicial em Java puro, sem bibliotecas de interface, desenhado em um único Canvas
na base 1280 × 720 e escalado de forma uniforme para 720p, 1080p e 4K. Roda de Android 5.0 (API 21)
a Android 7.1.1 (API 25), que é o caso das TV Boxes RK3229 e afins.

Esta versão troca **apenas o design da tela inicial** pelo layout "Azul Lume" (gradiente azul,
"Tocando agora" com dados reais do Android, "Continuar assistindo" e painel de seis favoritos),
mantendo todas as funções da versão 2.4.

| Antes (2.4) | Agora |
| --- | --- |
| ![antigo](#) fundo fotográfico, herói central, dock de tiles 16:9 | gradiente `#0A4FE0` → `#2E9BFF`, "Tocando agora", "Continuar assistindo", seis cards grandes |

O desenho completo, com tokens, contraste medido e mapa de coordenadas, está em
**[docs/DESIGN.md](docs/DESIGN.md)**. A prévia navegável está em **[preview/index.html](preview/index.html)**.

---

## 1. O que aparece na tela

```
[Store] [Apps] [Configurações]                        13:46   (Wi-Fi) (armazenamento)
                                                      Sábado, 26 de dezembro

 ┌──────┐  TOCANDO AGORA · YOUTUBE            CONTINUAR ASSISTINDO
 │ capa │  Título da faixa                     ┌──────┐┌──────┐┌──────┐
 │      │  Artista · Álbum              ┌──┐┌─┐┌──┐│ 42%  ││ 18%  ││ 66%  │
 └──────┘  (◀) (⏸) (▶)  [Ouvir]          └──┘└─┘└──┘└──────┘└──────┘└─────
 0:16 ──────────────────────────────────────────────── −6:02

 APLICATIVOS FAVORITOS
 ╭───────────────────────────────────────────────────────────────╮
 │  ▢  ▢  ▢  ▢  ▢  ▢                                            │
 ╰───────────────────────────────────────────────────────────────╯
```

- **Tocando agora** só aparece com dado real de sessão de mídia. Sem sessão, a área mostra
  "Nada tocando agora" e, se o acesso a notificações ainda não foi liberado, um botão **Permitir**.
- **Continuar assistindo** só aparece quando existe sessão com duração e posição conhecidas. Sem
  isso, a seção inteira é escondida — nenhum card é inventado.
- O relógio, a data em português, o estado do Wi-Fi e a ocupação do armazenamento são lidos do
  aparelho, não são valores fixos.

## 2. Controle remoto e mouse

| Tecla | O que faz |
| --- | --- |
| ← → ↑ ↓ | anda entre as cinco zonas: pílulas, relógio/estado, transporte, "Continuar assistindo" e favoritos |
| OK / Enter | ativa o item focado (abre o app, pausa, toca, abre o app da sessão) |
| OK segurado no favorito | entra no modo de edição do Dock |
| Voltar | sai do foco para os favoritos, fecha a grade de apps, fecha painéis; na raiz, não faz nada |
| Menu | abre/fecha a Central de controle |
| Volume + / − / Mudo | volume de mídia, com a pílula de volume |
| Teclas de mídia | vão para a sessão ativa (play/pause, próxima, anterior) |
| Mouse | passar move o foco; clicar ativa o mesmo item que o OK ativaria |

Todos os elementos clicáveis têm anel de foco branco de 3 px e halo. A zona de foco é lembrada:
sair do dock para ver o relógio e voltar devolve o foco ao mesmo card.

## 3. Permissão de "Tocando agora"

O Android só entrega `MediaSessionManager.getActiveSessions()` para um app com **acesso a
notificações** habilitado. O launcher pede isso na primeira execução e abre a tela certa:

1. o app mostra um diálogo único ("Abrir ajustes" / "Agora não");
2. em **Configurações → Acesso a notificações → Lume TV**, marque a opção;
3. volte ao launcher: a seção passa a mostrar o que outros apps estão tocando.

O serviço (`MediaService.java`) é obrigatório para o Android liberar as sessões, mas não lê o texto
das notificações e não guarda nada. Sem a permissão, o launcher funciona normalmente, com as
seções de mídia escondidas.

## 4. Compilar

O projeto não mudou de ferramenta: Gradle 8.7 + Android Gradle Plugin 8.5.2, `minSdk 21`,
`targetSdk 25`, `compileSdk 34`.

```sh
./gradlew :app:assembleDebug
```

Ou direto com o SDK, sem Gradle (script que já existia no projeto):

```sh
bash build-lume.sh            # launcher principal, br.lume.tv
bash build-lume.sh --teste    # variante "Lume TV Teste", br.lume.tv.teste, sem categoria HOME
```

Requisitos: JDK 17, Android SDK Platform 34, Build Tools 34.0.0, `ANDROID_HOME` definido.

> **Importante:** o APK desta versão não foi compilado no ambiente onde o código foi escrito
> (não havia JDK, SDK Android nem acesso a `dl.google.com`). O que foi verificado está listado em
> [TESTES.md](TESTES.md). Compile e rode o roteiro de teste antes de trocar o launcher da TV.

## 5. Verificações que não precisam de SDK

```sh
python3 tools/check/check.py     # contrato entre classes + API mínima
python3 tools/check/layout.py    # geometria da tela (32 checagens)
python3 tools/check/preview.py   # prévia HTML: JavaScript, tags e zonas de foco
npm --prefix tools/check install && node tools/check/parse.mjs   # sintaxe Java
```

`check.py` confere que os painéis (`Store`, `ControlCenter`, `ControlGlass`, `Music`,
`HomeActivity`) só chamam membros que existem em `Launcher`/`Glass`/`View`, e que nada usa API acima
da 21 fora de `SdkCalls.java`. `layout.py` lê as constantes de `Launcher.java` e verifica margens,
sobreposições e o corte intencional do terceiro card.

## 6. Prévia navegável

`preview/index.html` é uma página de 1280 × 720 que reproduz o layout com os mesmos números do
Java, com foco por teclado/mouse, relógio real do navegador e dois botões para ver os estados
"com mídia" e "sem mídia". Serve para aprovar o desenho sem instalar o APK.

Abra direto no navegador, ou sirva a pasta:

```sh
python3 -m http.server 8000 -d preview
# http://localhost:8000
```

O que é simulado nela: os títulos e as capas dos cards (o navegador não tem sessões de mídia do
Android). O relógio, a data e o estado de rede são reais do navegador.

## 7. Skill de design instalada

`skills/apple-design/` é a skill [dickwu/apple-design-skill](https://github.com/dickwu/apple-design-skill)
(MIT, Copyright © 2026 Peilin Wu), copiada com `LICENSE` e `NOTICE.md` originais. Ela foi usada para
revisar contraste, hierarquia, foco e texto em português. Os números citados em
[docs/DESIGN.md](docs/DESIGN.md) saem dela, e o script de contraste é o da própria skill:

```sh
node skills/apple-design/scripts/contrast.mjs --fg "#ffffff" --bg "#2e9bff"
```

O que ficou de fora: as páginas da skill omitem as seções de tvOS. O que é específico de TV
(distância de sofá, overscan, D-pad) está marcado como julgamento no documento de design.

## 8. Emulador Android 7.1.1

`tools/emulador-android7.sh` instala a imagem API 25, cria um AVD 1280 × 720 com 1 GB de RAM e sobe
o emulador com GPU por software:

```sh
export ANDROID_HOME="$HOME/Android/Sdk"
bash tools/emulador-android7.sh app/build/outputs/apk/debug/app-debug.apk
API=21 bash tools/emulador-android7.sh      # mesma coisa em Android 5.0
```

O script **não foi executado** neste ambiente (sem `dl.google.com` e sem `/dev/kvm`); ele precisa
rodar na sua máquina. Para liberar as sessões de mídia no emulador:

```sh
adb shell cmd notification allow_listener br.lume.tv/br.lume.tv.MediaService
```

## 9. Arquivos

```
app/src/main/java/br/lume/tv/
  Launcher.java        tela inicial: fundo, topo, Tocando agora, Continuar, favoritos, grade, foco
  Glass.java           base de desenho: paleta, gradiente, ondas, vidro, texto, sombra
  Icons.java           ícones vetoriais (sacola, grade, engrenagem, Wi-Fi, armazenamento, mídia)
  NowPlaying.java      MediaSessionManager + player interno: sessões, progresso, comandos
  MediaService.java    NotificationListenerService que libera a leitura das sessões
  HomeActivity.java    ciclo de vida, varredura de apps, pedido de permissão, erro
  NowControls.java     geometria e navegação dos quatro controles de mídia
  Catalog.java         varredura dos apps instalados, dock, recentes
  Artwork.java         rasterização de ícones/cards, papéis de parede, cache
  Store.java  ControlCenter.java  ControlDeck.java  ControlGlass.java
  Music.java  MusicCatalog.java  VolumePill.java  ErrorActivity.java  Safe.java  SdkCalls.java
preview/index.html     prévia 1280 × 720 do layout
docs/DESIGN.md         tokens, contraste, mapa de coordenadas, navegação, dados reais
tools/check/           verificações sem SDK (contrato e geometria)
tools/emulador-android7.sh
skills/apple-design/   skill de design (MIT)
```

## 10. Licença e créditos

Código do launcher: o mesmo do projeto original (sem licença declarada no repositório de origem).
Skill de design: MIT, ver `skills/apple-design/LICENSE` e `NOTICE.md`. Fontes e faixas de exemplo do
player: ver `app/src/main/assets/lume-musica/media/OFL.txt`.
