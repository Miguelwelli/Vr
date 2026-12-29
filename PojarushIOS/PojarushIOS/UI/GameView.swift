import SwiftUI
import UIKit

// Game screen. With the iOS Horizon engine embedded (Rust area, Minecraft
// 26.4.1, resources prepared) this launches the real game: the engine
// opens its own window and HorizonSession floats the touch overlay above
// it; this view underneath shows the session state until the game ends
// and the launcher comes back. When something is missing (area Java, a
// stub build without the engine, another Rust version, or files not
// prepared yet) it shows an honest status checklist instead of a fake
// scenery — never a placeholder landscape.
struct GameView: View {
    @EnvironmentObject var accounts: AccountStore
    @EnvironmentObject var settingsStore: SettingsStore
    @ObservedObject private var session: HorizonSession = .shared
    @Environment(\.dismiss) private var dismiss

    @State private var preparing = false
    @State private var prepStage = ""
    @State private var prepFraction: Double = 0
    @State private var prepError: String?
    @State private var engineKickoffDone = false

    private var isRust: Bool { settingsStore.settings.area == .rust }

    private var versionId: String {
        isRust ? settingsStore.settings.rustVersionId : settingsStore.settings.javaVersionId
    }

    /// The embedded engine can run only the newest Rust version (26.4.1),
    /// like the Android build that ships its engine in the APK.
    private var engineSupportedHere: Bool {
        HorizonBridge.available && (!isRust || versionId == "26.4.1")
    }

    private var isPreparedCurrent: Bool {
        isRust
            ? Paths.isPreparedRustReal(versionId: versionId)
            : Paths.isPreparedJava(versionId: versionId)
    }

    private var canRunEngine: Bool {
        isRust && engineSupportedHere && isPreparedCurrent
    }

    var body: some View {
        Group {
            if canRunEngine {
                engineScreen
            } else {
                statusScreen
            }
        }
        .ignoresSafeArea()
        .statusBarHidden(true)
        .onAppear {
            Paths.appendLog("Tela de jogo aberta (área \(settingsStore.settings.area.rawValue), motor: \(canRunEngine ? "iniciando" : "indisponível"))")
            if canRunEngine { startEngineIfNeeded() }
        }
        .onChange(of: session.phase) { phase in
            // Clean exit: straight back to the launcher. Error exit: stay
            // and show the reason (exit-reason / crash.log) — never fail
            // silently back to the menu.
            if case .exited(let code) = phase, code == 0 {
                dismiss()
            }
        }
    }

    // MARK: - Engine running (mostly covered by the game's own window)

    private var engineScreen: some View {
        ZStack {
            Color.black.ignoresSafeArea()
            VStack(spacing: 12) {
                switch session.phase {
                case .failed(let message):
                    Image(systemName: "exclamationmark.triangle.fill")
                        .font(.system(size: 34))
                        .foregroundStyle(Color.orange)
                    Text(message)
                        .font(.subheadline)
                        .foregroundStyle(.white)
                        .multilineTextAlignment(.center)
                    Button("Voltar ao launcher") { dismiss() }
                        .buttonStyle(.borderedProminent)
                case .exited(let code):
                    if code == 0 {
                        Text("O jogo encerrou.")
                            .font(.headline)
                            .foregroundStyle(.white)
                    } else {
                        Image(systemName: "exclamationmark.triangle.fill")
                            .font(.system(size: 34))
                            .foregroundStyle(Color.red)
                        Text("O jogo encerrou com erro (código \(code)).")
                            .font(.headline)
                            .foregroundStyle(.white)
                            .multilineTextAlignment(.center)
                        if let reason = session.exitReason, !reason.isEmpty {
                            ScrollView {
                                Text(reason)
                                    .font(.caption.monospaced())
                                    .foregroundStyle(.white.opacity(0.85))
                                    .multilineTextAlignment(.leading)
                                    .frame(maxWidth: .infinity, alignment: .leading)
                            }
                            .frame(maxHeight: 220)
                        }
                        Text("Feche e reabra o app para tentar de novo (o motor é único por sessão). Se persistir, esse texto é o relatório do erro.")
                            .font(.caption)
                            .foregroundStyle(.white.opacity(0.7))
                            .multilineTextAlignment(.center)
                        Button("Voltar ao launcher") { dismiss() }
                            .buttonStyle(.borderedProminent)
                    }
                default:
                    ProgressView().tint(.white)
                    Text("O jogo está rodando sobre esta tela — os controles ficam sobre a tela do jogo.")
                        .font(.subheadline)
                        .foregroundStyle(.white.opacity(0.8))
                        .multilineTextAlignment(.center)
                }
            }
            .padding(24)
            .frame(maxWidth: 520)
        }
    }

    @MainActor
    private func startEngineIfNeeded() {
        guard !engineKickoffDone else { return }
        engineKickoffDone = true
        if case .exited = session.phase {
            dismiss()
            return
        }
        let homeDir = Paths.horizonHomeDir()
        let gameDir = Paths.rustGameDir(versionId: versionId)
        Paths.ensure(gameDir.appendingPathComponent("mods", isDirectory: true))
        Paths.ensure(gameDir.appendingPathComponent("config", isDirectory: true))
        Paths.ensure(gameDir.appendingPathComponent("resourcepacks", isDirectory: true))
        Paths.ensure(gameDir.appendingPathComponent("shaderpacks", isDirectory: true))
        Paths.ensure(gameDir.appendingPathComponent("saves", isDirectory: true))

        var args: [String] = [
            "--resources", Paths.resourcesDirPath(versionId: versionId).path,
            "--game-dir", gameDir.path,
            "--home", homeDir.path,
        ]
        if let profile = accounts.active {
            if !profile.name.isEmpty {
                args += ["--name", profile.name]
            }
            // Same session file the Android launcher writes for Microsoft
            // profiles (HorizonManager.launchIntent).
            if profile.microsoft && !profile.accessToken.isEmpty {
                var session: [String: String] = [
                    "name": profile.name,
                    "uuid": profile.uuid.replacingOccurrences(of: "-", with: ""),
                    "access_token": profile.accessToken,
                    "user_type": "msa",
                ]
                if !profile.xuid.isEmpty { session["xuid"] = profile.xuid }
                if let data = try? JSONSerialization.data(withJSONObject: session) {
                    let url = Paths.horizonPrivatePath().appendingPathComponent("session.json")
                    try? data.write(to: url)
                    try? FileManager.default.setAttributes([.posixPermissions: 0o600], ofItemAtPath: url.path)
                    args += ["--session-file", url.path]
                }
            }
        }

        let graphics = settingsStore.settings.graphicsAPI.lowercased()
        let graphicsAPI = graphics.contains("metal") ? "metal"
            : graphics.contains("opengl") ? "opengl"
            : graphics.contains("vulkan") ? "vulkan" : "auto"

        let request = HorizonSession.StartRequest(
            gameDir: gameDir,
            homeDir: homeDir,
            args: args,
            exitFile: homeDir.appendingPathComponent("exit-code"),
            logsRoot: gameDir,
            cacheDir: Paths.horizonCacheDir(),
            modsDir: gameDir.appendingPathComponent("mods"),
            modDataDir: gameDir.appendingPathComponent("config"),
            graphicsAPI: graphicsAPI,
            refreshRate: Double(UIScreen.main.maximumFramesPerSecond))
        let overlay = AnyView(
            GameOverlayView()
                .environmentObject(accounts)
                .environmentObject(settingsStore)
                .environmentObject(HorizonSession.shared))
        session.start(request, overlay: overlay)
    }

    // MARK: - Honest status screen (engine/files missing)

    private var statusScreen: some View {
        ZStack {
            Theme.background.ignoresSafeArea()
            ScrollView {
                VStack(alignment: .leading, spacing: 14) {
                    HStack(spacing: 12) {
                        Image(systemName: "gamecontroller.fill")
                            .font(.system(size: 30))
                            .foregroundStyle(Color.orange)
                        Text(canRunEngine ? "Entrando no jogo" : "O jogo ainda não roda aqui")
                            .font(.title3.weight(.bold))
                    }

                    Text(statusExplanation)
                        .font(.subheadline)
                        .foregroundStyle(.secondary)

                    VStack(alignment: .leading, spacing: 10) {
                        statusRow("Conta", value: accounts.active?.name ?? "nenhuma", ok: accounts.active != nil)
                        statusRow("Arquivos do Minecraft \(versionId)", value: isPreparedCurrent ? "baixados e preparados" : "ainda não", ok: isPreparedCurrent)
                        statusRow("Motor do jogo (iOS)", value: engineStatusText, ok: engineSupportedHere)
                    }
                    .pojarushCard()

                    if preparing {
                        VStack(alignment: .leading, spacing: 8) {
                            ProgressView(value: prepFraction)
                            Text(prepStage).font(.subheadline).foregroundStyle(.secondary)
                        }
                        .pojarushCard()
                    }

                    if let prepError {
                        Text(prepError).font(.subheadline).foregroundStyle(.red).pojarushCard()
                    }

                    if !isPreparedCurrent {
                        Button(preparing ? "Preparando…" : "Baixar e preparar agora") {
                            Task { await prepareNow() }
                        }
                        .buttonStyle(.borderedProminent)
                        .controlSize(.large)
                        .disabled(preparing)
                    }

                    Button("Voltar ao launcher") { dismiss() }
                        .buttonStyle(.bordered)
                        .controlSize(.large)

                    Link("O que falta para rodar de verdade? (mapa do port)",
                         destination: URL(string: "https://github.com/Miguelwelli/Vr/blob/arena/679c627b-vr/docs/PORT-MAP.md")!)
                        .font(.subheadline.weight(.semibold))
                }
                .padding(20)
                .frame(maxWidth: 640, alignment: .leading)
                .frame(maxWidth: .infinity, alignment: .center)
            }
        }
    }

    private var statusExplanation: String {
        if !isRust {
            return "Na área Java, quem roda o jogo é o Minecraft original sobre uma JVM. Uma JVM para iOS ainda não está embutida neste IPA (o iOS também restringe JIT), então ainda não há como executar o Minecraft Java aqui. A área Rust (Horizon) já roda de verdade."
        }
        if !HorizonBridge.available {
            return "O Pojarush já baixa e prepara os arquivos do Minecraft \(versionId) dentro do app, mas esta build foi montada sem o motor Horizon (iOS). Rebuild com as fontes do motor (docs/BUILDING_IPA.md) para ele entrar no IPA."
        }
        if versionId != "26.4.1" {
            return "O motor Horizon embutido no iOS cobre o Minecraft 26.4.1 (o mesmo que o APK Android traz embutido). Escolha a versão 26.4.1 na tela Jogar para rodar de verdade; a 26.3 entra depois."
        }
        return "Falta baixar e preparar os arquivos do Minecraft \(versionId) (downloads oficiais da Mojang + montagem dos recursos do Horizon, tudo dentro do app)."
    }

    private var engineStatusText: String {
        if !isRust {
            return EngineStore.javaRuntimeAvailable ? "JVM iOS embutida" : "JVM iOS não embutida"
        }
        if !HorizonBridge.available { return "HorizonIOS não embutido" }
        return versionId == "26.4.1" ? "Horizon (iOS) embutido" : "só 26.4.1 por enquanto"
    }

    private func statusRow(_ title: String, value: String, ok: Bool) -> some View {
        HStack(spacing: 10) {
            Image(systemName: ok ? "checkmark.circle.fill" : "xmark.circle.fill")
                .foregroundStyle(ok ? Color.green : Color.orange)
            Text(title).font(.subheadline.weight(.semibold))
            Spacer()
            Text(value).font(.caption).foregroundStyle(.secondary)
        }
    }

    @MainActor
    private func prepareNow() async {
        preparing = true
        prepError = nil
        do {
            let onProgress: (PrepareService.Progress) -> Void = { progress in
                DispatchQueue.main.async {
                    prepStage = progress.stage
                    prepFraction = progress.fraction
                }
            }
            if isRust {
                try await PrepareService.prepareRust(versionId: versionId, onProgress: onProgress)
            } else {
                try await PrepareService.prepareJava(versionId: versionId, onProgress: onProgress)
            }
        } catch {
            prepError = "Não consegui preparar: \(error.localizedDescription)"
        }
        preparing = false
    }
}
