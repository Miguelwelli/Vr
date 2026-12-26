# Liquid TV Launcher 📺

Launcher para TV Box Android inspirado na Apple TV / iOS, com superfícies
**Liquid Glass**, animações físicas de mola (spring) e navegação completa
pelo controle remoto (D-pad).

APK pronto para instalar: **`LiquidTV.apk`** (Android 5.0/API 21 ou superior,
assinado v1+v2).

## Telas

- **Início** — como nas referências: pílula de perfil (“Olá, Miguel”),
  status com clima/Wi-Fi/relógio ao vivo, data em português,
  “O que vamos assistir?”, fileira **Continuar assistindo** com progresso e
  card do mini-player **Tocando agora**. Embaixo, a **dock de vidro flutuante**
  com os apps reais instalados (YouTube, Netflix, Spotify, Play Store…),
  Configurações e grade de aplicativos. O foco amplia o item com spring e
  mostra o rótulo, estilo iOS.
- **Música** — tela cheia estilo Apple Music: capa, título/artista,
  waveform animada, seekbar (←/→ avança/retrocede), controles
  (anterior/play/pausa/próxima/shuffle/repeat/volume) e “A Seguir”.
  Espelha a sessão de mídia real (Spotify, YouTube Music) quando o acesso a
  notificações é permitido em *Configurações do Android → Apps → Liquid TV →
  Acesso a notificações*; senão usa um player demonstração animado.
- **Aplicativos** — grade com todos os apps instaláveis do aparelho
  (LAUNCHER + LEANBACK_LAUNCHER), rolável pelo D-pad.
- **Configurações** (painel duplo de vidro, como na referência):
  - *Rede e internet* — estado real do Wi-Fi, rede atual, qualidade do sinal
    e endereço IP; abre as configurações do sistema.
  - *Bluetooth* — estado real e atalho para o sistema.
  - *Tela e papel de parede* — alterna entre 2 wallpapers gerados
    (pôr do sol / noite estrelada) aplicados na hora.
  - *Som* — slider funcional do volume de mídia do aparelho.
  - *Aplicativos* — contagem + atalhos.
  - *Perfis* — nome/cor do avatar (+ muda a pílula “Olá, …” da home).
  - *Tela de descanso* — liga/desliga (preferência salva).
  - *Sobre* — versão, modelo, Android/API e IP.

## Liquid Glass & animações iOS

- Painéis translúcidos com gradiente vertical, brilho especular diagonal e
  borda luminosa (rim light) mais forte no topo — o “vidro líquido”.
- Física de mola amortecida (overshoot) em foco, escala, entrada de telas
  (fade + zoom + subida) e cascata escalonada dos itens.
- Itens focados crescem e ganham elevação/sombra suave; card focado ganha
  moldura branca estilo Apple TV.
- Equalizador animado, capa “respirando” no ritmo e waveform viva no player.

## Instalar na TV Box

1. Copie `LiquidTV.apk` para a TV Box (pendrive ou `adb install LiquidTV.apk`).
2. Abra o app e pressione **Home** no controle: o sistema pergunta qual
   launcher usar → escolha **Liquid TV** (opcional: “sempre”).
3. Navegue com as setas do controle (↑↓←→), **OK** seleciona, **Voltar**
   retorna à home, **Menu** abre Configurações.

## Build (offline, sem Android SDK/Gradle)

O APK foi gerado em um ambiente sem SDK, apenas com JDK + jars obtidos via
GitHub/PyPI. Pipeline em `liquidtv/build_apk.py`:

```
fontes Java 7 (liquidtv/src) ──ECJ──▶ .class ──dx──▶ classes.dex
AndroidManifest.xml binário  ──codificador próprio (ResXMLTree)──▶ APK
ZIP alinhado (4 bytes) ──apksigner (v1+v2)──▶ LiquidTV.apk
```

Para reconstruir (precisa dos jars em `/tmp/...` ou variáveis de ambiente
`ECJ_JAR`, `DX_JAR`, `APKSIGNER_JAR`, `ANDROID_JAR`):

```bash
python3 liquidtv/build_apk.py            # build completo
python3 liquidtv/build_apk.py --skip-java  # só reempacota/assina
```

> A chave de assinatura usada é descartável (gerada no sandbox); para
> publicar atualizações instaláveis sobre esta versão, reutilize a mesma
> keystore (`/tmp/liquidtv.keystore`, senha `liquidtv123`).
