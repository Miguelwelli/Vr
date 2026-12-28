# Android → iOS port map

How each piece of the Android [Pojarush_Test3](https://github.com/WandersTest3/Pojarush_Test3)
project maps to this iOS recreation. Status column is honest about what
runs today inside the `.ipa`.

## Launcher (recreated)

| Android | iOS (this repo) | Status |
|---|---|---|
| `MainActivity.kt` (sections, Rust/Java areas, onboarding, Play) | `App/RootView.swift`, `UI/PlayView.swift`, onboarding in `RootView` | ✅ SwiftUI |
| `Accounts.kt`, `MicrosoftAuth.kt` (desktop OAuth), `ElyAuth.kt`, `PojarushApp.kt` | `Core/AccountStore.swift` — Microsoft **device-code** flow (iOS-appropriate), Ely.by, offline; tokens in Keychain | ✅ |
| `horizon/HorizonManager.kt` (prepare: Mojang downloads) | `Core/MojangAPI.swift` `PrepareService` (manifest, client jar, asset index + objects, SHA-1 via CryptoKit) | ✅ files prepared |
| `javaedition/Mojang.kt`, `VersionJson.kt`, `Installed.kt` | `MojangAPI` + `Paths.javaVersionDir` layout (`java/versions/<id>/…`) | ✅ management |
| `javaedition/JavaModrinth.kt`, `ui/ProjectUi`/`ModsUi` (catalogs) | `UI/PacksView.swift` (Modrinth search/versions/download, install targets per area) | ✅ |
| `controls/*`, `ui/EditorUi`, `ui/HudUi`, assets `controls/*.json` | `Core/Models.swift` (same JSON schema), `UI/ControlsView.swift`, núcleo Rust valida layouts | ✅ (editor list-based; drag-on-screen editor is the remaining piece) |
| `controls/Keycodes`, `ActionCatalog` | keycodes kept in layout actions; `UI/GameView.swift` overlay executa botões/joystick/mouse | ✅ overlay |
| `ui/MouseSettings`, `ui/GraphicsUi`, `MemorySettings`, `ui/SettingsUi` | `UI/MouseView.swift`, `UI/GraphicsView.swift`, `UI/InterfaceOthersView.swift` | ✅ |
| `music/*` (`MusicPlayer`, `Playback`) | `UI/MusicView.swift` (AVPlayer, favorites, shuffle/repeat, muffled) | ✅ |
| `Skins.kt` | `SkinAvatar` (Minotar helm, fallback initials) | ✅ |
| `Backend.kt`/`Reports.kt`/`Messages.kt` (Cloudflare worker) | `OthersView` report = GitHub issue with log tail | ⚠️ no iOS backend worker yet |
| Storage: `MANAGE_EXTERNAL_STORAGE`, `/Pojarush_Test3` root | `Documents/Pojarush_Test3` + `UIFileSharingEnabled` (Files app) | ✅ equivalent |
| `GithubAccount.kt`, `HudSite.kt` (layout site) | links in Packs (Pojarush Mods site) | ⚠️ sign-in to the site not ported |

## Native engines (the remaining port)

| Android native piece | iOS equivalent | Status / path |
|---|---|---|
| `libhorizon_android.so` (`horizon/crates/horizon-android`, `horizon-client/src/android.rs` + `game/android_bridge.rs`) | **`HorizonIOS.xcframework`** — new crate `horizon-ios` modelled on `horizon-android`: replace `android-activity`/JNI with a `UIView`+`CAMetalLayer` host, wgpu Metal surface (Horizon's render crate already depends on wgpu `metal`), and the same input queue shape (`Command/Look/Wheel/Cursor/Button`) fed by `GameView`'s overlay | 🔜 drop the built XCFramework into `PojarushIOS/Frameworks/` and link it; `EngineStore.horizonAvailable` lights up automatically |
| `libhorizon_prepare.so` (prepares the game files, needs JVM 25 on Android) | `horizon-prepare` compiled for iOS (pure Rust prepare path; the exporters bundle is Java — see below) | 🔜 the launcher already downloads/verifies the same inputs |
| `libpojajava.so` + `java-engine/` (JVM bridge, GLFW/SDL/LWJGL platform layers) + downloaded JREs | **`JavaRuntimeIOS`** — a JVM built for iOS. iOS bans JIT in normal sideloaded apps; works with interpreter-only JVMs (slow) or with JIT enablers (SideJIT-style) on sideload. The whole `java-engine` bridge must be re-targeted from Android EGL/Vulkan to Metal/MoltenVK | 🔜 biggest risk; version/mod management already works |
| Renderers: MobileGlues, GL4ES, LTW, Zink, Mesa/Turnip | Metal native; Vulkan via MoltenVK inside the engines | n/a on iOS (Turnip is Android-driver-specific) |
| Mod compiler on-device (proot + cargo) | not viable under iOS sandbox | ❌ use the CI *Compile mods* workflow output (prebuilt `.hmod` WASM packages, installed via file import) |

## Notes

- **Coordinates:** Android layouts store `x` ∈ [0,1] from the left and `y`
  sometimes bottom-anchored; `GameView` interprets them as fractions from
  the top-left and clamps on screen. Imported Android layouts therefore
  render approximately and are adjustable in Controles.
- **Audio:** `AVPlayer` covers launcher music. Game audio comes with the
  engine frameworks (`AVAudioSession` category `.playback` is set by the
  port when it lands; `UIBackgroundModes: audio` is already declared).
- **Voice chat:** microphone permission string is declared; actual
  Simple Voice Chat audio rides on the Java engine port.

## How a Horizon iOS build plugs in (when ready)

1. Build `horizon-ios` for `aarch64-apple-ios` → `HorizonIOS.xcframework`
   (exactly the `build-core.sh` pattern, larger).
2. Copy it into `PojarushIOS/Frameworks/`, add it as a dependency in
   `project.yml` next to `PojarushCore.xcframework`, embed it.
3. In `GameView`, replace `engineSurface`'s placeholder gradient with a
   `UIViewRepresentable` hosting the engine's `CAMetalLayer` view; feed it
   the overlay events (`lastAction`/stick/look/cursor already computed).
4. `EngineStore.horizonAvailable` and the in-game banner update by
   themselves; `Play` then launches the engine with the prepared folder
   (`POJARUSH_GAME_DIR` equivalent: `Paths.rustGameDir`).
