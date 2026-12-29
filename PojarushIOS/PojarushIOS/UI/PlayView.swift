import SwiftUI

// Play page: profile/skin, the big Play button, preparation status, the
// preparation download (with progress), version pickers per area and a
// tail of the log.
struct PlayView: View {
    var onAddAccount: (() -> Void)? = nil
    @EnvironmentObject var accounts: AccountStore
    @EnvironmentObject var settingsStore: SettingsStore

    @State private var playing = false
    @State private var preparing = false
    @State private var prepareStage = ""
    @State private var prepareFraction: Double = 0
    @State private var statusText: String?
    @State private var logText = ""
    @State private var statGame = "—"
    @State private var statPacks = "—"
    @State private var statLogs = "—"
    @State private var manifestVersions: [VersionManifest.Entry] = []
    @State private var manifestError: String?

    private var area: GameArea { settingsStore.settings.area }
    private var isPrepared: Bool {
        area == .rust
            ? Paths.isPreparedRustReal(versionId: settingsStore.settings.rustVersionId)
            : Paths.isPreparedJava(versionId: settingsStore.settings.javaVersionId)
    }

    private var engineReady: Bool {
        area == .rust ? EngineStore.horizonAvailable : EngineStore.javaRuntimeAvailable
    }

    /// Rust versions whose preparation data/engine the iOS build does not
    /// cover yet (only 26.4.1 is published). Preparing one would download
    /// the whole staging tree and die on a missing facts archive.
    private var rustUnsupported: Bool {
        area == .rust && settingsStore.settings.rustVersionId != "26.4.1"
    }

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                heroCard
                versionCard
                if preparing { progressCard }
                if let statusText {
                    Text(statusText)
                        .font(.subheadline)
                        .foregroundStyle(.secondary)
                        .pojarushCard()
                }
                manageCard
                logCard
            }
            .padding(16)
            .frame(maxWidth: 760, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .fullScreenCover(isPresented: $playing) {
            GameView()
        }
        .onAppear { Task { await refreshLog() }; Task { await refreshStats() }; Task { await loadManifest() } }
    }

    private var heroCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            HStack(spacing: 14) {
                SkinAvatar(name: accounts.active?.name ?? "", size: 64)
                VStack(alignment: .leading, spacing: 3) {
                    Text(accounts.active?.name ?? "Sem conta")
                        .font(.title3.weight(.bold))
                    Text(area == .rust
                         ? "Motor Horizon (Rust) · Minecraft \(settingsStore.settings.rustVersionId)"
                         : "Minecraft Java (original) · \(settingsStore.settings.javaVersionId)")
                        .font(.subheadline)
                        .foregroundStyle(.secondary)
                    Text(isPrepared ? (engineReady ? (settingsStore.settings.area == .rust && settingsStore.settings.rustVersionId != "26.4.1" ? "Preparado — o motor iOS cobre a 26.4.1." : "Preparado neste aparelho.") : "Arquivos prontos — motor iOS ainda não embutido") : (rustUnsupported ? "A \(settingsStore.settings.rustVersionId) ainda não roda no iOS — use a 26.4.1." : "Ainda falta baixar/preparar o jogo."))
                        .font(.caption)
                        .foregroundStyle(isPrepared ? Color.green : Color.orange)
                }
                Spacer()
            }

            Text("O Pojarush_Test3 não contém arquivos da Mojang: ele baixa o Minecraft da Mojang e o prepara no aparelho. É preciso ter o Minecraft: Java Edition.")
                .font(.caption)
                .foregroundStyle(.secondary)

            // Primary actions live in the first card so they are visible
            // without scrolling in landscape (390pt tall screens).
            Button {
                Task { await playTapped() }
            } label: {
                HStack {
                    Image(systemName: "play.fill")
                    Text("Jogar")
                        .font(.title3.weight(.bold))
                }
                .frame(maxWidth: .infinity)
                .padding(.vertical, 6)
            }
            .buttonStyle(.borderedProminent)
            .controlSize(.large)
            .disabled(preparing)

            if accounts.active == nil {
                Button("Adicionar conta") { onAddAccount?() }
                    .buttonStyle(.borderedProminent)
                    .controlSize(.large)
            }

            if !isPrepared && !rustUnsupported {
                Button(preparing ? "Preparando…" : "Baixar e preparar o Minecraft") {
                    Task { await prepareTapped() }
                }
                .buttonStyle(.bordered)
                .controlSize(.large)
                .disabled(preparing)
            }

            if rustUnsupported && !isPrepared {
                VStack(alignment: .leading, spacing: 8) {
                    Text("A versão \(settingsStore.settings.rustVersionId) ainda não tem os dados de preparação publicados nem roda no motor iOS atual (26.4.1). Preparar aqui baixaria tudo e falharia no fim — use a 26.4.1:")
                        .font(.subheadline)
                        .foregroundStyle(.orange)
                    Button("Usar a 26.4.1") {
                        settingsStore.settings.rustVersionId = "26.4.1"
                    }
                    .buttonStyle(.borderedProminent)
                    .controlSize(.large)
                }
            }
        }
        .pojarushCard()
    }

    private var versionCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Versão do Minecraft").cardTitle("Versão do Minecraft")
            versionPickers
        }
        .pojarushCard()
    }

    private var versionPickers: some View {
        VStack(alignment: .leading, spacing: 10) {
            if area == .rust {
                Picker("Versão Rust", selection: Binding(
                    get: { settingsStore.settings.rustVersionId },
                    set: { settingsStore.settings.rustVersionId = $0 }
                )) {
                    Text("26.4.1").tag("26.4.1")
                    Text("26.3").tag("26.3")
                }
                .pickerStyle(.segmented)
            } else {
                if manifestVersions.isEmpty {
                    Picker("Versão Java", selection: Binding(
                        get: { settingsStore.settings.javaVersionId },
                        set: { settingsStore.settings.javaVersionId = $0 }
                    )) {
                        Text(settingsStore.settings.javaVersionId).tag(settingsStore.settings.javaVersionId)
                    }
                } else {
                    Picker("Versão Java", selection: Binding(
                        get: { settingsStore.settings.javaVersionId },
                        set: { settingsStore.settings.javaVersionId = $0 }
                    )) {
                        ForEach(manifestVersions) { entry in
                            Text("\(entry.id)\(entry.type == "snapshot" ? " (snapshot)" : "")").tag(entry.id)
                        }
                    }
                    .pickerStyle(.menu)
                }
                if let manifestError {
                    Text(manifestError).font(.caption).foregroundStyle(.orange)
                }
                Text("O manifesto completo vem da Mojang (piston-meta). Mods de outros loaders/versões são avisados antes de abrir o jogo.")
                    .font(.caption).foregroundStyle(.secondary)
            }
        }
    }

    private var progressCard: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text("Preparando o Minecraft").cardTitle("Preparando o Minecraft")
            ProgressView(value: prepareFraction)
            Text(prepareStage)
                .font(.subheadline).foregroundStyle(.secondary)
            Text("A primeira vez baixa o cliente e os assets da Mojang (sons incluídos). Você pode-rá continuar usando o launcher enquanto prepara.")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private var manageCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Gerenciar").cardTitle("Gerenciar")
            HStack(spacing: 18) {
                stat(label: "Pasta do jogo", value: statGame)
                stat(label: "Pacotes", value: statPacks)
                stat(label: "Logs", value: statLogs)
            }
            Text("Arquivos em Files → Pojarush_Test3 (mesma organização do Android: horizon/game, java/versions, controls, logs).")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private func stat(label: String, value: String) -> some View {
        VStack(alignment: .leading, spacing: 2) {
            Text(value).font(.headline)
            Text(label).font(.caption).foregroundStyle(.secondary)
        }
    }

    private var logCard: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Text("Log").cardTitle("Log")
                Spacer()
                Button("Atualizar") { Task { await refreshLog(); await refreshStats() } }
                    .font(.caption.weight(.semibold))
                ShareLink(item: Paths.logFile) {
                    Label("Compartilhar logs", systemImage: "square.and.arrow.up")
                        .font(.caption.weight(.semibold))
                }
            }
            ScrollView {
                Text(logText)
                    .font(.system(size: 11, design: .monospaced))
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .textSelection(.enabled)
            }
            .frame(height: 130)
        }
        .pojarushCard()
    }

    // MARK: - Actions

    @MainActor
    private func playTapped() async {
        guard let profile = accounts.active else {
            statusText = "Adicione uma conta primeiro."
            onAddAccount?()
            return
        }
        if profile.microsoft {
            _ = await accounts.refreshed(profile)
        }
        if !isPrepared {
            await prepareTapped()
            guard isPrepared else { return }
        }
        if area == .rust {
            // Builds before the lock fix prepared without sounds; repair
            // silently (local copy) so the game opens with audio.
            await PrepareService.repairSoundsIfNeeded(versionId: settingsStore.settings.rustVersionId)
        }
        playing = true
    }

    @MainActor
    private func prepareTapped() async {
        preparing = true
        statusText = nil
        do {
            let onProgress: (PrepareService.Progress) -> Void = { progress in
                DispatchQueue.main.async {
                    prepareStage = progress.stage
                    prepareFraction = progress.fraction
                }
            }
            if area == .rust {
                try await PrepareService.prepareRust(versionId: settingsStore.settings.rustVersionId, onProgress: onProgress)
            } else {
                try await PrepareService.prepareJava(versionId: settingsStore.settings.javaVersionId, onProgress: onProgress)
            }
            statusText = "Minecraft \(area == .rust ? settingsStore.settings.rustVersionId : settingsStore.settings.javaVersionId) preparado. Toque em Jogar."
        } catch {
            statusText = "Não consegui preparar: \(error.localizedDescription)"
            Paths.appendLog("Falha ao preparar: \(error.localizedDescription)")
        }
        preparing = false
        await refreshLog()
        await refreshStats()
    }

    @MainActor
    private func loadManifest() async {
        do {
            let manifest = try await MojangAPI.fetchManifest()
            manifestVersions = Array(manifest.versions.filter { $0.type == "release" }.prefix(40))
        } catch {
            manifestError = "Sem conexão com a Mojang agora — usando a versão salva."
        }
    }

    @MainActor
    private func refreshLog() async {
        let text = await Task.detached(priority: .utility) { Paths.logTail() }.value
        logText = text
    }

    @MainActor
    private func refreshStats() async {
        let gameDir = area == .rust ? Paths.rustGameDir(versionId: settingsStore.settings.rustVersionId) : Paths.javaVersionDir(settingsStore.settings.javaVersionId)
        let packsDir = area == .rust ? Paths.rustResourcePacksDir : Paths.javaResourcePacksDir(settingsStore.settings.javaVersionId)
        let logsDir = Paths.logsDir
        let result = await Task.detached(priority: .utility) {
            (Paths.folderSize(gameDir),
             (try? FileManager.default.contentsOfDirectory(atPath: packsDir.path).count) ?? 0,
             Paths.folderSize(logsDir))
        }.value
        statGame = Format.megabytes(result.0)
        statPacks = "\(result.1)"
        statLogs = Format.megabytes(result.2)
    }
}
