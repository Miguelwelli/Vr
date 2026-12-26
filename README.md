# VR TV Launcher

Um **launcher nativo para TV box Android 7** (API 24/25), inspirado na home do
[COUCH-TV](https://github.com/SEAGEY/COUCH-TV). Em vez de dependender de um
servidor web, é um app Android puro (Kotlin + AndroidX Leanback) que vira a tela
inicial da TV: mostra um relógio "glass", o dock dos apps instalados e atalhos de
sistema, tudo navegável com o controle remoto (D-pad).

> Repositório `Vr` começou vazio; este projeto foi criado do zero a partir da
> referência COUCH-TV, convertido para um APK launcher que roda direto na TV box
> (sem precisar de computador ou ponte web).

## O que ele faz

- **Tela inicial substituível** — registrado com as categorias `HOME` +
  `LEANBACK_LAUNCHER`, então pode ser definido como o launcher padrão da TV.
- **Relógio ao vivo** no topo (atualiza a cada 30 s).
- **Dock de apps** — lista todos os apps instalados com ícone e nome, em ordem
  alfabética, e abre com OK no controle.
- **Linha de Ajustes** — atalhos para *Configurações* e *Gerenciar apps*.
- Funciona em **Android 7.1 / 7.0** (minSdk 21, targetSdk 25) e também em TVs
  Android mais novas.

## Como obter o APK (GitHub Actions)

Não é preciso Android Studio: cada `push` gera o APK automaticamente.

1. Faça `git push` para este branch (`arena/a38aa629-vr`) ou rode o workflow
   manualmente em **Actions → Build TV Launcher APK → Run workflow**.
2. Ao terminar, entre na *run*, abra **Artifacts** e baixe
   `vr-tv-launcher-apk.zip` → `app-release.apk`.

O APK é assinado com a keystore commitada (`app/release-key.p12`), então a
assinatura é estável entre builds e dá pra atualizar o app na TV sem desinstalar.

## Como instalar na TV box (Android 7)

1. Na TV: **Configurações → Sobre → Versão** (ou "Build") e clique 7× para
   liberar *Opções do desenvolvedor*; ligue **Depuração USB** e **Fontes
   desconhecidas** (ou "Instalar apps desconhecidos").
2. Copie o `app-release.apk` para um pendrive/SD ou envie por `adb install -r app-release.apk`
   (a TV e o PC precisam estar na mesma rede, com depuração USB/rede ativa).
3. Abra o APK na TV com um gerenciador de arquivos e instale.

## Como definir como tela inicial

Após instalar, pressione o botão **Home** do controle. O Android mostra o
seletor de launcher — escolha **VR TV Launcher** e marque "Sempre". Pronto: ele
abre sozinho quando a TV liga.

Para voltar ao launcher original: em *Configurações → Apps*, desinstale o
**VR TV Launcher** (ou mude o launcher padrão em *Configurações →
Preferências do dispositivo → Home*).

## Build local (Android Studio)

Abra a pasta na Android Studio (Arctic Fox ou superior). O Gradle baixa sozinho
as dependências. Gere o APK em **Build → Generate Signed / Unsigned APK**, ou
pelo terminal:

```bash
./gradlew assembleRelease      # precisa do Android SDK (platform 34 + build-tools 34)
```

> `compileSdk` é 34 apenas para usar o AndroidX atual; o app roda a partir do
> Android 7 (minSdk 21) e se comporta como app de Android 7 (targetSdk 25).

## Estrutura

```
app/
  build.gradle                 # config do módulo (signing, SDKs, deps)
  release-key.p12              # keystore commitada p/ assinar o APK da CI
  src/main/AndroidManifest.xml # HOME + LEANBACK_LAUNCHER
  src/main/java/dev/vr/tvlauncher/
      LauncherActivity.kt      # activity host (tela inicial)
      MainFragment.kt          # home: relógio + linhas de apps/ajustes
      AppLoader.kt            # lista os apps instalados
      AppCardPresenter.kt     # renderiza os tiles
      AppInfo.kt / ActionItem.kt
  src/main/res/                # strings, cores, tema Leanback, ícones/banner PNG
.github/workflows/build-apk.yml  # CI que gera o APK
```

## Notas

- A keystore (`app/release-key.p12`, senha `android`) está no repo de propósito
  para a CI assinar sempre com a mesma chave. **Troque por sua própria keystore**
  antes de distribuir publicamente.
- Ícones/baner são PNGs gerados (sem dependência de assets do COUCH-TV).
- Este projeto é um launcher independente; não inclui o servidor/ponte web do
  COUCH-TV (foi convertido para a versão nativa, conforme solicitado).
