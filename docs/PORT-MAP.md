# Android → iOS port map

How each piece of the Android [Pojarush_Test3](https://github.com/WandersTest3/Pojarush_Test3)
project maps to this iOS recreation. Status column is honest about what
runs today inside the `.ipa`.

## Launcher (recreated)

| Android | iOS (this repo) | Status |
|---|---|---|
| `MainActivity.kt` (sections, Rust/Java areas, onboarding, Play) | `App/RootView.swift`, `UI/PlayView.swift`, onboarding in `RootView` | ✅ SwiftUI |
| `Accounts.kt`, `MicrosoftAuth.kt` (desktop OAuth), `ElyAuth.kt`, `PojarushApp.kt` | `Core/AccountStore.swift` — Microsoft **device-code** flow (iOS-appropriate), Ely.by, offline; tokens in Keychain | ✅ |
| `horizon/HorizonManager.kt` (prepare: Mojang downloads + native prepare) | `Core/MojangAPI.swift` `PrepareService` — Mojang files into the staging layout, then `horizon-prepare` **assemble** (Java-free, published facts tables) + `sounds` in-process via `Core/HorizonBridge.swift` | ✅ real prepared resources |
| `javaedition/Mojang.kt`, `VersionJson.kt`, `Installed.kt` | `MojangAPI` + `Paths.javaVersionDir` layout (`java/versions/<id>/…`) | ✅ management |
| `javaedition/JavaModrinth.kt`, `ui/ProjectUi`/`ModsUi` (catalogs) | `UI/PacksView.swift` (Modrinth search/versions/download, install targets per area) | ✅ |
| `controls/*`, `ui/EditorUi`, `ui/HudUi`, assets `controls/*.json` | `Core/Models.swift` (same JSON schema), `UI/ControlsView.swift`, núcleo Rust valida layouts | ✅ (editor list-based; drag-on-screen editor is the remaining piece) |
| `controls/Keycodes`, `ActionCatalog` | keycodes kept in layout actions; `UI/GameOverlayView.swift` executa botões/joystick/mouse/look/hotbar pelo bridge (`key … down`, `mouse … click`, `select N`) | ✅ overlay funcional |
| `ui/MouseSettings`, `ui/GraphicsUi`, `MemorySettings`, `ui/SettingsUi` | `UI/MouseView.swift`, `UI/GraphicsView.swift`, `UI/InterfaceOthersView.swift` | ✅ |
| `music/*` (`MusicPlayer`, `Playback`) | `UI/MusicView.swift` (AVPlayer, favorites, shuffle/repeat, muffled) | ✅ |
| `Skins.kt` | `SkinAvatar` (Minotar helm, fallback initials) | ✅ |
| `Backend.kt`/`Reports.kt`/`Messages.kt` (Cloudflare worker) | `OthersView` report = GitHub issue with log tail | ⚠️ no iOS backend worker yet |
| Storage: `MANAGE_EXTERNAL_STORAGE`, `/Pojarush_Test3` root | `Documents/Pojarush_Test3` + `UIFileSharingEnabled` (Files app) | ✅ equivalent |
| `GithubAccount.kt`, `HudSite.kt` (layout site) | links in Packs (Pojarush Mods site) | ⚠️ sign-in to the site not ported |

## Native engines

| Android native piece | iOS equivalent | Status |
|---|---|---|
| `libhorizon_android.so` (`horizon/crates/horizon-android`) | **`PojarushHorizon.xcframework`** built in CI from the pinned upstream `horizon/` tree by `PojarushIOS/HorizonIOS/bridge` — the same `horizon_game::run_main(|| main())` entry and the same launcher bridge state (`horizon-client/src/android.rs`, compiled for iOS by patch), exposed as a C ABI instead of JNI | ✅ built into the IPA (Minecraft 26.4.1) |
| winit on GameActivity (`android-game-activity`) | winit 0.30.13 on iOS, **patched to embed**: the SwiftUI launcher already owns `UIApplicationMain`, so the patch registers the game's handler with winit's run-loop observers on the main thread (replaying launch/active transitions), leaks the loop, and parks the game thread — no second `UIApplicationMain` | ✅ `PojarushIOS/HorizonIOS/patches/winit-ios-embed.patch` |
| `libhorizon_prepare.so` (needs JVM 25 exporters on Android) | Java-free path: CI generates `horizon-facts-26.4.1.zip` once per engine version (`horizon-prepare --prepare` + `pack-facts` on a JDK 25 runner, published to the `horizon-facts` GitHub Release); the app downloads it and assembles resources on-device with `horizon-prepare`'s `facts::assemble` + `sounds` | ✅ |
| `libpojajava.so` + `java-engine/` (JVM bridge) + downloaded JREs | **`JavaRuntimeIOS`** — a JVM built for iOS. iOS bans JIT in normal sideloaded apps; works with interpreter-only JVMs (slow) or with JIT enablers (SideJIT-style) on sideload. The whole `java-engine` bridge must be re-targeted from Android EGL/Vulkan to Metal/MoltenVK | 🔜 biggest remaining risk; version/mod management already works |
| Renderers: MobileGlues, GL4ES, LTW, Zink, Mesa/Turnip | Metal native (wgpu `metal` backend); Vulkan via MoltenVK inside the future Java engine | n/a on iOS (Turnip is Android-driver-specific) |
| Mod compiler on-device (proot + cargo) | not viable under iOS sandbox | ❌ use prebuilt `.hmod` WASM packages, installed via file import; **code mods** (wasmtime/JIT `mods` feature) are also off in the iOS v1 engine — content mods still load |

### How the iOS engine session works

- `Core/HorizonSession.swift` starts the engine once per process (winit
  allows a single event loop; Android likewise runs the game in its own
  process), floats the touch overlay in a pass-through `UIWindow` above
  the game's winit window, and polls ready/exited. On exit it hides the
  engine window and returns to the launcher. **Replaying needs an app
  relaunch** — the stack frame holding the game handler is parked for the
  process lifetime, like Android's `_exit` after `finished()`.
- Launch inputs mirror `HorizonActivity` exactly: the same
  `--resources/--game-dir/--home/--name/--session-file` args (U+001F
  joined env) and the same env vars (`POJARUSH_EXIT_FILE`, `HORIZON_HOME`,
  `POJARUSH_MODS_DIR`, …). The game writes `exit-code`/`exit-reason` next
  to the exit file; the launcher shows the reason.
- Input parity with Android: `Command/Look/Wheel/Cursor/Button` queue with
  coalescing, hotbar taps (`select N`), HUD drag areas, typing/field
  state for keyboard shifting. Touches on empty areas fall through to the
  winit surface, so menus use the game's own touch-to-mouse handling
  (`android_bridge.rs`, enabled on iOS by the same patch).
- Patches live in `PojarushIOS/HorizonIOS/patches/` and are applied by
  `Scripts/build-horizon.sh` to the pinned upstream clones; the upstream
  commit is `HORIZON_REPO_COMMIT` in `.github/workflows/build-ipa.yml`.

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
