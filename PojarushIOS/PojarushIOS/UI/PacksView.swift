import SwiftUI
import UniformTypeIdentifiers

// Packs page: Modrinth catalog (resource packs, shaders, mods, modpacks)
// with per-area install targets, the installed files of the area, and
// import from a file. In the Rust area, .hmod mods install from a file or
// from the Pojarush Mods site; Modrinth .jar mods belong to the Java area.
struct PacksView: View {
    @EnvironmentObject var settingsStore: SettingsStore

    @State private var kind: PackKind = .resource
    @State private var query = ""
    @State private var hits: [ModrinthHit] = []
    @State private var searching = false
    @State private var errorText: String?
    @State private var selectedHit: ModrinthHit?
    @State private var importing = false
    @State private var busyFile: String?
    @State private var installed: [URL] = []

    enum PackKind: String, CaseIterable {
        case resource = "Recursos"
        case shader = "Shaders"
        case mod = "Mods"
        case modpack = "Modpacks"

        var modrinthType: String {
            switch self {
            case .resource: return "resourcepack"
            case .shader: return "shader"
            case .mod: return "mod"
            case .modpack: return "modpack"
            }
        }
    }

    private var area: GameArea { settingsStore.settings.area }

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                catalogCard
                if searching { searchingRow }
                if let errorText {
                    Text(errorText).foregroundStyle(.red).font(.subheadline).pojarushCard()
                }
                if !hits.isEmpty { resultsCard }
                installedCard
            }
            .padding(16)
            .frame(maxWidth: 860, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .sheet(item: $selectedHit) { hit in
            PackDetailView(hit: hit, kind: kind, onDownload: { filename in
                busyFile = filename
            }, onFinished: { message in
                busyFile = nil
                errorText = message
                refreshInstalled()
            })
        }
        .fileImporter(isPresented: $importing, allowedContentTypes: [.zip, UTType(filenameExtension: "jar") ?? .data, UTType(filenameExtension: "mrpack") ?? .data, UTType(filenameExtension: "hmod") ?? .data]) { result in
            handleImport(result)
        }
        .onAppear { refreshInstalled(); search() }
    }

    private var catalogCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text(area == .rust ? "Pacotes (Rust)" : "Pacotes (Java)").cardTitle(area == .rust ? "Pacotes (Rust)" : "Pacotes (Java)")

            Picker("Tipo", selection: $kind) {
                ForEach(PackKind.allCases, id: \.self) { item in
                    Text(item.rawValue).tag(item)
                }
            }
            .pickerStyle(.segmented)
            .onChange(of: kind) { _, _ in search() }

            if area == .rust && kind == .mod {
                Text("Mods .hmod do Horizon: importe um arquivo ou pegue no site Pojarush Mods. Mods .jar do Modrinth/Fabric/Forge são da área Java e não abrem no jogo Rust.")
                    .font(.caption).foregroundStyle(.secondary)
                Link("wanderstest3.github.io/Pojarush_Test3-Mods", destination: URL(string: "https://wanderstest3.github.io/Pojarush_Test3-Mods/")!)
                    .font(.subheadline.weight(.semibold))
            }

            HStack(spacing: 10) {
                TextField("Buscar no Modrinth…", text: $query)
                    .textFieldStyle(.roundedBorder)
                    .autocorrectionDisabled()
                    .onSubmit { search() }
                Button("Buscar") { search() }
                    .buttonStyle(.borderedProminent)
                    .disabled(searching)
                Button("Importar arquivo") { importing = true }
                    .buttonStyle(.bordered)
            }
            if let busyFile {
                HStack(spacing: 8) { ProgressView(); Text("Baixando \(busyFile)…").font(.caption) }
            }
        }
        .pojarushCard()
    }

    private var searchingRow: some View {
        HStack(spacing: 10) {
            ProgressView()
            Text("Buscando no Modrinth…").font(.subheadline)
        }
        .pojarushCard()
    }

    private var resultsCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Resultados").cardTitle("Resultados")
            ForEach(hits) { hit in
                Button {
                    selectedHit = hit
                } label: {
                    HStack(alignment: .top, spacing: 12) {
                        AsyncImage(url: URL(string: hit.icon_url ?? "")) { phase in
                            if let image = phase.image {
                                image.resizable().scaledToFill()
                            } else {
                                Color.white.opacity(0.08)
                            }
                        }
                        .frame(width: 52, height: 52)
                        .clipShape(RoundedRectangle(cornerRadius: 10, style: .continuous))

                        VStack(alignment: .leading, spacing: 3) {
                            Text(hit.title).font(.headline).foregroundStyle(.primary)
                            Text([hit.author ?? "", "⬇ \(Format.count(hit.downloads))", hit.project_type ?? ""].filter { !$0.isEmpty }.joined(separator: " · "))
                                .font(.caption).foregroundStyle(.secondary)
                            if let description = hit.description {
                                Text(description)
                                    .font(.caption).foregroundStyle(.secondary)
                                    .lineLimit(2)
                            }
                        }
                        Spacer()
                        Image(systemName: "chevron.right").foregroundStyle(.secondary)
                    }
                    .padding(10)
                    .contentShape(Rectangle())
                }
                .buttonStyle(.plain)
                .background(Color.white.opacity(0.04), in: RoundedRectangle(cornerRadius: 14, style: .continuous))
            }
        }
        .pojarushCard()
    }

    private var installedCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("Instalados aqui").cardTitle("Instalados aqui")
                Spacer()
                Button("Atualizar") { refreshInstalled() }.font(.caption.weight(.semibold))
            }
            let files = installed
            if files.isEmpty {
                Text("Nada instalado neste tipo ainda. Busque acima ou importe um arquivo.")
                    .font(.subheadline).foregroundStyle(.secondary)
            } else {
                ForEach(files, id: \.path) { file in
                    HStack(spacing: 10) {
                        Image(systemName: "doc.fill").foregroundStyle(.secondary)
                        VStack(alignment: .leading, spacing: 1) {
                            Text(file.lastPathComponent).font(.subheadline.weight(.semibold)).lineLimit(1)
                            Text(Format.megabytes(size(of: file))).font(.caption2).foregroundStyle(.secondary)
                        }
                        Spacer()
                        Button(role: .destructive) {
                            try? FileManager.default.removeItem(at: file)
                            refreshInstalled()
                        } label: { Image(systemName: "trash") }
                    }
                }
            }
        }
        .pojarushCard()
    }

    private func size(of url: URL) -> Int64 {
        (try? url.resourceValues(forKeys: [.fileSizeKey]).fileSize).flatMap { Int64($0) } ?? 0
    }

    private func targetDir() -> URL {
        let version = settingsStore.settings.javaVersionId
        if area == .rust {
            switch kind {
            case .resource: return Paths.rustResourcePacksDir
            case .shader: return Paths.rustShaderPacksDir
            case .mod, .modpack: return Paths.rustModsDir
            }
        }
        switch kind {
        case .resource: return Paths.javaResourcePacksDir(version)
        case .shader: return Paths.javaShaderPacksDir(version)
        case .mod, .modpack: return Paths.javaModsDir(version)
        }
    }

    private func refreshInstalled() {
        installed = installedFiles()
    }

    private func installedFiles() -> [URL] {
        let dir = targetDir()
        let files = (try? FileManager.default.contentsOfDirectory(at: dir, includingPropertiesForKeys: nil)) ?? []
        return files.sorted { $0.lastPathComponent < $1.lastPathComponent }
    }

    @MainActor
    private func search() {
        searching = true
        errorText = nil
        Task {
            do {
                hits = try await MojangAPI.searchModrinth(query: query, projectType: kind.modrinthType)
            } catch {
                errorText = error.localizedDescription
                hits = []
            }
            searching = false
        }
    }

    private func handleImport(_ result: Result<URL, Error>) {
        switch result {
        case .failure(let error):
            errorText = "Não foi possível importar: \(error.localizedDescription)"
        case .success(let source):
            guard source.startAccessingSecurityScopedResource() else { return }
            defer { source.stopAccessingSecurityScopedResource() }
            let destination = targetDir().appendingPathComponent(source.lastPathComponent)
            do {
                if FileManager.default.fileExists(atPath: destination.path) {
                    try FileManager.default.removeItem(at: destination)
                }
                try FileManager.default.copyItem(at: source, to: destination)
                errorText = nil
                refreshInstalled()
            } catch {
                errorText = "Não foi possível importar: \(error.localizedDescription)"
            }
        }
    }
}

// Detail of one Modrinth project: versions for this game version/loader,
// one-tap download into the area's folder.
struct PackDetailView: View {
    let hit: ModrinthHit
    let kind: PacksView.PackKind
    var onDownload: (String) -> Void
    var onFinished: (String?) -> Void

    @EnvironmentObject var settingsStore: SettingsStore
    @Environment(\.dismiss) private var dismiss
    @State private var versions: [ModrinthVersion] = []
    @State private var errorText: String?
    @State private var loading = true
    @State private var loader = "fabric"
    // In-app download state (shown on this sheet, never behind it).
    @State private var busyFilename: String?
    @State private var busyFraction: Double = 0
    @State private var doneFilename: String?

    private var area: GameArea { settingsStore.settings.area }
    private var gameVersion: String {
        area == .rust ? settingsStore.settings.rustVersionId : settingsStore.settings.javaVersionId
    }

    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(alignment: .leading, spacing: 14) {
                    HStack(alignment: .top, spacing: 12) {
                        AsyncImage(url: URL(string: hit.icon_url ?? "")) { phase in
                            if let image = phase.image { image.resizable().scaledToFill() } else { Color.white.opacity(0.08) }
                        }
                        .frame(width: 72, height: 72)
                        .clipShape(RoundedRectangle(cornerRadius: 14, style: .continuous))
                        VStack(alignment: .leading, spacing: 4) {
                            Text(hit.title).font(.title3.weight(.bold))
                            Text("\(hit.author ?? "") · ⬇ \(Format.count(hit.downloads))")
                                .font(.caption).foregroundStyle(.secondary)
                        }
                    }
                    if let description = hit.description {
                        Text(description).font(.subheadline)
                    }
                    if area == .java && (kind == .mod || kind == .modpack) {
                        Picker("Loader", selection: $loader) {
                            Text("Fabric").tag("fabric")
                            Text("Forge").tag("forge")
                            Text("NeoForge").tag("neoforge")
                            Text("Quilt").tag("quilt")
                        }
                        .pickerStyle(.segmented)
                        .onChange(of: loader) { _, _ in Task { await load() } }
                    }
                    if loading {
                        HStack(spacing: 10) { ProgressView(); Text("Carregando versões…") }
                    } else if versions.isEmpty {
                        Text("Nenhuma versão para o Minecraft \(gameVersion)\(area == .java && kind == .mod ? " com \(loader) " : " "). Um mod de outro loader também é avisado antes de abrir o jogo.")
                            .font(.subheadline).foregroundStyle(.secondary)
                    } else {
                        ForEach(versions, id: \.id) { version in
                            versionRow(version)
                        }
                    }
                    if let doneFilename {
                        HStack(spacing: 10) {
                            Image(systemName: "checkmark.circle.fill")
                                .foregroundStyle(.green)
                                .font(.system(size: 22))
                            VStack(alignment: .leading, spacing: 2) {
                                Text("Baixado dentro do app").font(.subheadline.weight(.bold))
                                Text("\(doneFilename) — já está em “Instalados aqui” na página Pacotes.")
                                    .font(.caption).foregroundStyle(.secondary)
                            }
                        }
                        .padding(12)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .background(Color.green.opacity(0.14), in: RoundedRectangle(cornerRadius: 12, style: .continuous))
                    }
                    if let busyFilename {
                        VStack(alignment: .leading, spacing: 6) {
                            HStack(spacing: 8) {
                                ProgressView(value: busyFraction)
                                Text("\(Int(busyFraction * 100))%").font(.caption.monospacedDigit()).foregroundStyle(.secondary)
                            }
                            Text("Baixando \(busyFilename) aqui dentro do app…")
                                .font(.caption).foregroundStyle(.secondary)
                        }
                        .padding(12)
                        .background(Color.white.opacity(0.05), in: RoundedRectangle(cornerRadius: 12, style: .continuous))
                    }
                    if let errorText {
                        Text(errorText).foregroundStyle(.red).font(.subheadline)
                    }
                }
                .padding(16)
            }
            .navigationTitle(hit.title)
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button("Fechar") { dismiss() }
                }
            }
            .task { await load() }
        }
    }

    private func versionRow(_ version: ModrinthVersion) -> some View {
        let file = version.files?.first(where: { $0.primary == true }) ?? version.files?.first
        return HStack(spacing: 10) {
            VStack(alignment: .leading, spacing: 2) {
                Text(version.version_number ?? version.name ?? version.id)
                    .font(.subheadline.weight(.semibold))
                Text([version.version_type ?? "", (version.game_versions ?? []).joined(separator: ", "), Format.megabytes(Int64(file?.size ?? 0))].filter { !$0.isEmpty }.joined(separator: " · "))
                    .font(.caption2).foregroundStyle(.secondary)
            }
            Spacer()
            if let file {
                if busyFilename == file.filename {
                    HStack(spacing: 6) {
                        ProgressView()
                        Text("\(Int(busyFraction * 100))%")
                            .font(.caption.weight(.bold).monospacedDigit())
                    }
                } else if doneFilename == file.filename {
                    Label("Baixado", systemImage: "checkmark.circle.fill")
                        .font(.caption.weight(.bold))
                        .foregroundStyle(.green)
                } else {
                    Button("Baixar") {
                        Task { await download(file) }
                    }
                    .buttonStyle(.borderedProminent)
                    .controlSize(.regular)
                    .font(.caption.weight(.bold))
                    .disabled(busyFilename != nil)
                }
            }
        }
        .padding(10)
        .background(Color.white.opacity(0.05), in: RoundedRectangle(cornerRadius: 12, style: .continuous))
    }

    @MainActor
    private func load() async {
        loading = true
        errorText = nil
        do {
            let useLoader = (area == .java && (kind == .mod || kind == .modpack)) ? loader : nil
            versions = try await MojangAPI.projectVersions(
                projectId: hit.project_id,
                gameVersion: gameVersion,
                loader: useLoader
            )
        } catch {
            errorText = error.localizedDescription
            versions = []
        }
        loading = false
    }

    @MainActor
    private func download(_ file: ModrinthFile) async {
        // Everything happens inside the app: the file goes straight from
        // Modrinth (URLSession) into the launcher's own folder, with the
        // progress shown on this sheet while it downloads.
        busyFilename = file.filename
        busyFraction = 0
        doneFilename = nil
        errorText = nil
        onDownload(file.filename)
        do {
            let version = settingsStore.settings.javaVersionId
            let dir: URL
            if area == .rust {
                switch kind {
                case .resource: dir = Paths.rustResourcePacksDir
                case .shader: dir = Paths.rustShaderPacksDir
                case .mod, .modpack: dir = Paths.rustModsDir
                }
            } else {
                switch kind {
                case .resource: dir = Paths.javaResourcePacksDir(version)
                case .shader: dir = Paths.javaShaderPacksDir(version)
                case .mod, .modpack: dir = Paths.javaModsDir(version)
                }
            }
            let destination = dir.appendingPathComponent(file.filename)
            _ = try await Downloader.shared.download(url: try MojangAPI.url(file.url), to: destination) { fraction in
                DispatchQueue.main.async { busyFraction = fraction }
            }
            busyFilename = nil
            // If Modrinth doesn't report a total size, the bar may sit at 0 —
            // show 100% on completion regardless.
            busyFraction = 1
            doneFilename = file.filename
            Paths.appendLog("Pacote baixado dentro do app: \(file.filename) -> \(destination.path)")
            onFinished(nil)
        } catch {
            busyFilename = nil
            busyFraction = 0
            errorText = "Não consegui baixar aqui dentro do app: \(error.localizedDescription)"
            onFinished(error.localizedDescription)
        }
    }
}
