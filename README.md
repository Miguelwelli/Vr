# Pojarush_Test3 para iOS (.ipa)

**Minecraft: Java Edition no iPhone/iPad — recriação para iOS do launcher Android [Pojarush_Test3](https://github.com/WandersTest3/Pojarush_Test3), de Wanders_Test3.**

Este repositório (`Miguelwelli/Vr`, branch `arena/679c627b-vr`) contém o projeto iOS completo: app SwiftUI, núcleo portátil em Rust compilado como XCFramework e o pipeline que gera o **`.ipa`**. O projeto Android original continua sendo o [Pojarush_Test3](https://github.com/WandersTest3/Pojarush_Test3) (Kotlin/Compose + Horizon em Rust + engine Java).

> Pojarush não é um produto oficial Minecraft e não tem afiliação com Mojang/Microsoft. Nenhum arquivo da Mojang acompanha o app: ele baixa o jogo da Mojang. É preciso ter o Minecraft: Java Edition.

## Baixar o IPA (jeito mais rápido)

1. Abra a aba **Actions** deste repositório e o workflow **Build IPA (iOS)** mais recente (ele roda sozinho em cada push).
2. Baixe o artefato **`Pojarush_Test3-iOS`** → `Pojarush_Test3-iOS.ipa`.
3. Instale re-assinando com a sua conta Apple:
   - **AltStore / SideStore** (recomendado): envie o `.ipa`; eles trocam o bundle id e renovam a assinatura.
   - **Xcode** (Mac): abra o projeto gerado, escolha sua equipe pessoal gratuita e rode no aparelho.
   - **TrollStore**: se o seu iOS tiver suporte.
   - Com conta paga/self-signing configurado nos secrets do repositório, o CI gera o IPA já assinado (ver [Guia de build](docs/BUILDING_IPA.md)).

O build padrão do CI é **sem assinatura Apple** (`CODE_SIGNING_ALLOWED=NO`) — por design, para você assinar com a sua conta. Sem conta paga, o iOS pode pedir reinstalação a cada 7 dias.

## O que foi recriado

Espelhando o app Android, um toque à parte no topo:

- **Áreas Rust / Java** — cada uma com suas versões, packs, mods e ajustes.
- **Jogar** — skin do jogador, botão Jogar, “baixar e preparar o Minecraft” da Mojang (cliente + assets, com SHA-1 conferido), log com compartilhar e gerenciamento da pasta do jogo.
- **Contas** — **Microsoft** (fluxo de código de dispositivo: código em microsoft.com/link → Xbox Live → Minecraft, com renovação de token), **Ely.by** e **Offline** (UUID offline v3 calculado no núcleo Rust). Tokens no Keychain.
- **Controles** — layouts no mesmo formato `.json` do Android (`pojarush: 1`), criados/importados/validados pelo núcleo Rust, com sliders de opacidade/tamanho/sensibilidade e editor de botões. Layouts padrão Pojarush (celular/tablet) e Bedrock gerados no mesmo esquema.
- **Mouse** — mouse virtual nos menus, velocidade/tamanho do cursor, cursor personalizado por imagem e área de teste.
- **Pacotes** — catálogo **Modrinth** (recursos, shaders, mods, modpacks) com versões por jogo/loader, download para a pasta certa de cada área, lista de instalados e importar arquivo (zip/jar/mrpack/hmod). Na área Rust, mods `.hmod` e o site Pojarush Mods.
- **Gráficos** — resolução (%) ou fixa, API (Metal / Vulkan via MoltenVK / OpenGL ES), V-Sync, núcleos rápidos e limite de RAM da área Java.
- **Música** — importe suas músicas para `Pojarush_Test3/music`, player com favoritos, aleatório, repetir e “som abafado” no jogo (AVFoundation).
- **Interface** — idioma (pt-BR/en), cor do launcher, papel de parede da fototeca e tour guiado de novo.
- **Outros** — pastas/tamanhos, logs (ver/compartilhar), “relatar um problema” (issue no GitHub com o log), estado dos motores nesta build, créditos e licenças.

Tudo fica em **`Files → No iPhone → Pojarush_Test3`** (`horizon/game`, `java/versions/<versão>`, `controls`, `music`, `logs`) — o equivalente iOS da pasta na raiz do armazenamento no Android.

## Arquitetura

```
PojarushIOS/
  project.yml                 projeto XcodeGen (gera PojarushIOS.xcodeproj)
  Scripts/build-core.sh       Rust -> staticlib arm64 -> PojarushCore.xcframework
  Scripts/build-ipa.sh        core + xcodegen + xcodebuild + Payload/*.app -> .ipa
  PojarushCore/               núcleo portátil em Rust (sem dependências)
    src/lib.rs                  MD5, UUID offline v3, validação de layouts (ABI C)
    include/pojarush_core.h
  PojarushIOS/                app SwiftUI (iOS 17+)
    App/                      app, RootView (áreas/seções), onboarding
    Core/                     Models, Paths, SettingsStore, AccountStore,
                              MojangAPI (manifesto, assets, Modrinth), CoreBridge
    UI/                       Play, Accounts, Controls, Mouse, Packs,
                              Graphics, Music, Interface/Others, Game (overlay)
  Frameworks/                 XCFramework gerado (não versionado)
.github/workflows/build-ipa.yml   macOS: gera e publica o .ipa
docs/BUILDING_IPA.md          build local, assinatura, instalação
docs/PORT-MAP.md              mapa Android -> iOS e próximos passos dos motores
```

## Estado dos motores de jogo (importante)

O **launcher** está recriado e funcional: contas, downloads/preparação da Mojang, pacotes/mods, controles, música e configurações — e o IPA instala e abre.

Os **motores que executam o jogo** são a parte que depende de port nativo (a mesma divisão do Android, onde eles são `.so`):

- **Rust (Horizon):** no Android, `libhorizon_android.so` via crate `horizon-android`. No iOS, o ponto de encaixe é um `HorizonIOS.xcframework` (Metal/wgpu sobre `CAMetalLayer`, ponte de entrada análoga a `android_bridge`). O overlay de toque desta tela (`GameView`) já é a camada que o port reutiliza. Passo a passo em [PORT-MAP](docs/PORT-MAP.md).
- **Java:** exige uma JVM para iOS embutida (`JavaRuntimeIOS`). O iOS restringe JIT; o caminho prático é runtime interpretado/JIT habilitado por ferramentas de sideload modernas. O gerenciador de versões baixa/prepara tudo hoje.

Sem esses frameworks embutidos, a tela de jogo mostra o overlay funcionando e avisa o estado — nada de tela preta silenciosa. Quando o port do Horizon gerar o XCFramework, basta soltá-lo em `PojarushIOS/Frameworks/` e ligá-lo (as instruções estão no repo).

## Build local (Mac)

```sh
brew install xcodegen
rustup target add aarch64-apple-ios        # se ainda não tiver
BUNDLE_ID=com.seunome.pojarush ./PojarushIOS/Scripts/build-ipa.sh
# -> PojarushIOS/build/Pojarush_Test3-iOS.ipa
```

Detalhes, assinatura gratuita/paga e instalação: [docs/BUILDING_IPA.md](docs/BUILDING_IPA.md).

## Créditos e licença

- Projeto original Android criado e mantido por **Wanders_Test3** — ver [LICENSE](LICENSE) e o repositório [Pojarush_Test3](https://github.com/WandersTest3/Pojarush_Test3). Esta recriação iOS preserva a autoria e os termos do titular; nada aqui transfere a obra.
- [Horizon](https://github.com/horizon-rust/horizon) (LGPL-3.0-or-later) é o motor Rust.
- O que a área Java usa no Android (OpenJDK, MobileGlues, Mesa, LWJGL, SDL…) segue as licenças de seus autores, listadas no app Android em Info.

## Para criadores

- [Building Pojarush (Android original)](https://github.com/WandersTest3/Pojarush_Test3/blob/main/docs/building.md)
- [Fazendo mods / shaders (original)](https://github.com/WandersTest3/Pojarush_Test3)
- [Mapa do port iOS](docs/PORT-MAP.md)
