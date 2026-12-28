import PhotosUI
import SwiftUI
import UIKit

// MARK: - Interface

// Language, accent color and wallpaper (photo/video poster frame from the
// Photos library), plus replaying the first-run tour.
struct InterfaceView: View {
    @EnvironmentObject var settingsStore: SettingsStore
    @State private var pickerItem: PhotosPickerItem?
    @State private var wallpaper: UIImage?
    @AppStorage("pojarush.useWallpaper") private var useWallpaper = false
    @State private var statusText: String?

    private let accents: [(String, String, Color)] = [
        ("green", "Verde", .green),
        ("blue", "Azul", .blue),
        ("orange", "Laranja", .orange),
        ("purple", "Roxo", .purple),
        ("pink", "Rosa", .pink),
    ]

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                languageCard
                colorCard
                wallpaperCard
                if let statusText {
                    Text(statusText).font(.subheadline).foregroundStyle(.secondary).pojarushCard()
                }
            }
            .padding(16)
            .frame(maxWidth: 820, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .onAppear(perform: loadWallpaper)
        .onChange(of: pickerItem) { _, item in Task { await loadPicked(item) } }
    }

    private var languageCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Idioma").cardTitle("Idioma")
            Picker("Idioma da interface", selection: $settingsStore.settings.languageCode) {
                Text("Português (Brasil)").tag("pt-BR")
                Text("English").tag("en")
            }
            .pickerStyle(.segmented)
            Text("A interface principal está em português; o seletor guarda a preferência de idioma do launcher (Outros → Interface → Language no Android tem 19 idiomas).")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private var colorCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Cor do launcher").cardTitle("Cor do launcher")
            HStack(spacing: 14) {
                ForEach(accents, id: \.0) { name, title, color in
                    Button {
                        settingsStore.settings.accentName = name
                    } label: {
                        VStack(spacing: 4) {
                            Circle()
                                .fill(color)
                                .frame(width: 36, height: 36)
                                .overlay(Circle().strokeBorder(settingsStore.settings.accentName == name ? Color.white : Color.clear, lineWidth: 3))
                            Text(title).font(.caption).foregroundStyle(.primary)
                        }
                    }
                    .buttonStyle(.plain)
                }
            }
        }
        .pojarushCard()
    }

    private var wallpaperCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Papel de parede").cardTitle("Papel de parede")
            Toggle("Usar papel de parede", isOn: $useWallpaper)
            if useWallpaper, let wallpaper {
                Image(uiImage: wallpaper)
                    .resizable()
                    .scaledToFill()
                    .frame(height: 140)
                    .clipped()
                    .clipShape(RoundedRectangle(cornerRadius: 14, style: .continuous))
            }
            HStack(spacing: 10) {
                PhotosPicker(selection: $pickerItem, matching: .images) {
                    Text("Escolher da biblioteca").font(.subheadline.weight(.semibold))
                }
                .buttonStyle(.bordered)
                if wallpaper != nil {
                    Button("Tour guiado de novo") {
                        settingsStore.settings.onboardingDone = false
                        statusText = "Tour será mostrado na próxima abertura (área Jogar → conta)."
                    }
                    .buttonStyle(.bordered)
                }
            }
            Text("Uma imagem da sua biblioteca vira o fundo do launcher (o Android também aceita vídeo; aqui a imagem é salva em Pojarush_Test3/wallpaper.jpg).")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private var wallpaperFile: URL { Paths.root.appendingPathComponent("wallpaper.jpg") }

    private func loadWallpaper() {
        if let data = try? Data(contentsOf: wallpaperFile), let image = UIImage(data: data) {
            wallpaper = image
        }
    }

    @MainActor
    private func loadPicked(_ item: PhotosPickerItem?) async {
        guard let item, let data = try? await item.loadTransferable(type: Data.self),
              let image = UIImage(data: data) else { return }
        wallpaper = image
        useWallpaper = true
        try? data.write(to: wallpaperFile, options: [.atomic])
        statusText = "Papel de parede salvo."
    }
}

// MARK: - Others

// Folders and sizes, logs, problem report, credits/licenses and the
// engine/build status.
struct OthersView: View {
    @EnvironmentObject var settingsStore: SettingsStore
    @State private var showingLicenses = false
    @State private var showingLogs = false
    @State private var sizes: [String: Int64] = [:]
    @State private var logsText = ""
    @State private var reportTail = ""

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                foldersCard
                reportCard
                engineCard
                aboutCard
            }
            .padding(16)
            .frame(maxWidth: 820, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .sheet(isPresented: $showingLicenses) { LicensesView() }
        .onAppear { Task { await loadSizes() } }
        .sheet(isPresented: $showingLogs) {
            NavigationStack {
                ScrollView {
                    Text(logsText)
                        .font(.system(size: 11, design: .monospaced))
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding(14)
                        .textSelection(.enabled)
                }
                .navigationTitle("Logs")
                .navigationBarTitleDisplayMode(.inline)
            }
        }
    }

    private var foldersCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Onde ficam os arquivos").cardTitle("Onde ficam os arquivos")
            folderRow("Pojarush_Test3/horizon/game", folder: Paths.rustGameDir(versionId: "26.4.1"))
            folderRow("Pojarush_Test3/horizon/game-26.3", folder: Paths.rustGameDir(versionId: "26.3"))
            folderRow("Pojarush_Test3/java/versions", folder: Paths.sub("java", "versions"))
            folderRow("Pojarush_Test3/controls", folder: Paths.controlsDir)
            folderRow("Pojarush_Test3/music", folder: Paths.musicDir)
            folderRow("Pojarush_Test3/logs", folder: Paths.logsDir)
            Text("No iPhone/iPad abra o app Arquivos → No iPhone → Pojarush_Test3 (UIFileSharingEnabled), o equivalente à pasta Pojarush_Test3 na raiz do Android.")
                .font(.caption).foregroundStyle(.secondary)
            HStack(spacing: 10) {
                Button("Ver logs") { showingLogs = true }
                    .buttonStyle(.bordered)
                ShareLink(item: Paths.logFile) {
                    Label("Compartilhar logs", systemImage: "square.and.arrow.up")
                }
                .buttonStyle(.bordered)
            }
        }
        .pojarushCard()
    }

    @MainActor
    private func loadSizes() async {
        let folders: [(String, URL)] = [
            ("Pojarush_Test3/horizon/game", Paths.rustGameDir(versionId: "26.4.1")),
            ("Pojarush_Test3/horizon/game-26.3", Paths.rustGameDir(versionId: "26.3")),
            ("Pojarush_Test3/java/versions", Paths.sub("java", "versions")),
            ("Pojarush_Test3/controls", Paths.controlsDir),
            ("Pojarush_Test3/music", Paths.musicDir),
            ("Pojarush_Test3/logs", Paths.logsDir),
        ]
        let computed = await Task.detached(priority: .utility) {
            (folders.map { ($0.0, Paths.folderSize($0.1)) }, Paths.logTail(lines: 400), Paths.logTail(lines: 60))
        }.value
        sizes = Dictionary(uniqueKeysWithValues: computed.0)
        logsText = computed.1
        reportTail = computed.2
    }

    private func folderRow(_ title: String, folder: URL) -> some View {
        HStack {
            Image(systemName: "folder.fill").foregroundStyle(.yellow)
            Text(title).font(.subheadline.monospaced()).lineLimit(1)
            Spacer()
            Text(sizes[title].map { Format.megabytes($0) } ?? "…")
                .font(.subheadline.monospacedDigit()).foregroundStyle(.secondary)
        }
    }

    private var reportCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Relatar um problema").cardTitle("Relatar um problema")
            Text("Descreva o problema no GitHub com os logs anexados — igual ao relatório pelo app no Android, sem precisar do backend.")
                .font(.subheadline).foregroundStyle(.secondary)
            Link(destination: reportURL) {
                Label("Abrir relatório no GitHub", systemImage: "exclamationmark.bubble.fill")
                    .font(.subheadline.weight(.semibold))
            }
        }
        .pojarushCard()
    }

    private var reportURL: URL {
        let tail = String(reportTail.prefix(1200))
        let body = "Descreva o problema aqui.\n\nLogs recentes:\n```\n\(tail)\n```\n\nÁrea: \(settingsStore.settings.area.rawValue) · Versão: \(settingsStore.settings.area == .rust ? settingsStore.settings.rustVersionId : settingsStore.settings.javaVersionId)"
        var components = URLComponents(string: "https://github.com/WandersTest3/Pojarush_Test3/issues/new")!
        components.queryItems = [
            URLQueryItem(name: "title", value: "[iOS] "),
            URLQueryItem(name: "body", value: body),
        ]
        return components.url ?? URL(string: "https://github.com/WandersTest3/Pojarush_Test3/issues/new")!
    }

    private var engineCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Motores de jogo nesta build").cardTitle("Motores de jogo nesta build")
            engineRow(title: "Motor Horizon (Rust)", available: EngineStore.horizonAvailable,
                      missing: "HorizonIOS.xcframework ainda não embutido — port do motor para iOS (ver docs/PORT-MAP.md).")
            engineRow(title: "JVM da área Java", available: EngineStore.javaRuntimeAvailable,
                      missing: "Runtime Java para iOS ainda não embutido (JIT/regras do iOS) — o gerenciador de versões baixa tudo, a execução exige a JVM portada.")
            Text("O núcleo Rust do launcher (UUID offline, validação de layouts) está sempre embutido: versão \(CoreBridge.version).")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private func engineRow(title: String, available: Bool, missing: String) -> some View {
        HStack(alignment: .top, spacing: 10) {
            Image(systemName: available ? "checkmark.circle.fill" : "exclamationmark.triangle.fill")
                .foregroundStyle(available ? Color.green : Color.orange)
            VStack(alignment: .leading, spacing: 2) {
                Text(title).font(.subheadline.weight(.semibold))
                Text(available ? "Embutido nesta build." : missing)
                    .font(.caption).foregroundStyle(.secondary)
            }
        }
    }

    private var aboutCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Sobre").cardTitle("Sobre")
            Text("Pojarush_Test3 para iOS — recriação para iPhone/iPad (.ipa) do launcher Android de Wanders_Test3, com SwiftUI + núcleo Rust.")
                .font(.subheadline)
            Text("Criado e mantido por Wanders_Test3 (projeto original Android). Horizon é LGPL-3.0-or-later; as licenças de tudo estão em Info/Licenças no app Android e resumidas aqui.")
                .font(.caption).foregroundStyle(.secondary)
            HStack(spacing: 10) {
                Button("Licenças") { showingLicenses = true }
                    .buttonStyle(.bordered)
                Link("Projeto original no GitHub", destination: URL(string: "https://github.com/WandersTest3/Pojarush_Test3")!)
                    .buttonStyle(.bordered)
                    .font(.subheadline.weight(.semibold))
            }
            Text("Versão 3.0.6 (build 1132) · Núcleo Rust \(CoreBridge.version)")
                .font(.caption2).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }
}

struct LicensesView: View {
    @Environment(\.dismiss) private var dismiss

    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(alignment: .leading, spacing: 10) {
                    license("Pojarush_Test3 (original Android e esta recriação iOS)", "Copyright (c) 2025-2026 WandersTest3. Todos os direitos reservados. Software proprietário: nenhuma parte pode ser copiada, modificada, distribuída ou usada sem a permissão expressa por escrito do autor. A recriação para iOS preserva esta atribuição e não transfere autoria.")
                    license("Horizon", "LGPL-3.0-or-later (github.com/horizon-rust/horizon). O motor reescrito em Rust; as mudanças do Pojarush sob a mesma licença.")
                    license("Componentes Java (OpenJDK, MobileGlues, Mesa, LWJGL, SDL, OpenAL Soft e outros)", "Licenças próprias de cada autor, listadas no app Android em Info. Nenhum arquivo da Mojang acompanha o app: o jogo é baixado da Mojang.")
                    license("PojarushCore (Rust, iOS)", "Núcleo portátil deste projeto iOS, sob os termos do titular acima.")
                }
                .padding(16)
                .frame(maxWidth: .infinity, alignment: .leading)
            }
            .navigationTitle("Licenças")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .confirmationAction) {
                    Button("Pronto") { dismiss() }
                }
            }
        }
    }

    private func license(_ title: String, _ text: String) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            Text(title).font(.headline)
            Text(text).font(.subheadline).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }
}
