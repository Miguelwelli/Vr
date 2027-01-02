import SwiftUI

/// The Desenvolvedor e Logs screen: import a mod, the per-mod permissions, and export
/// the game's logs. Import and logs reuse the existing `ModImporter` path and
/// `LogsSettings`. "Criar mod" has no creation tool in the app, so it is shown as a
/// clearly-flagged placeholder rather than a fake button.
struct MGDesenvolvedorScreen: View {
    @EnvironmentObject private var mods: ModStore
    @State private var notice: String?
    @State private var choosing = false

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Desenvolvedor e logs")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("Importar e permissões de mods, e logs do jogo.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                .padding(.top, 4)

                importCard
                createCard
                permissionsCard
                LogsSettings()
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
        .alert("Desenvolvedor", isPresented: Binding(get: { notice != nil }, set: { if !$0 { notice = nil } })) {
            Button("OK", role: .cancel) {}
        } message: { Text(notice ?? "") }
        .fileImporter(isPresented: $choosing, allowedContentTypes: [.item]) { result in
            switch result {
            case let .success(url): Task { await importMod(url) }
            case let .failure(error): notice = error.localizedDescription
            }
        }
    }

    private var importCard: some View {
        VStack(spacing: 10) {
            HStack(spacing: 8) {
                Image(systemName: "square.and.arrow.down")
                    .font(.title2.weight(.semibold))
                    .foregroundStyle(MGHorizon.gold)
                Text("Importar mod")
                    .font(.headline).foregroundStyle(MGHorizon.text)
                Spacer()
            }
            Text("Escolha um arquivo .zip ou .hmod de mod. O importamento copia o mod para o jogo e o ativa.")
                .font(.caption).foregroundStyle(MGHorizon.textMuted)
                .fixedSize(horizontal: false, vertical: true)
            Button { choosing = true } label: {
                Label("Importar mod", systemImage: "square.and.arrow.down")
                    .font(.body.weight(.semibold))
                    .foregroundStyle(MGHorizon.void)
                    .frame(maxWidth: .infinity, minHeight: 48)
                    .background(MGHorizon.gold, in: Capsule())
            }
            .buttonStyle(.plain)
        }
        .padding(16)
        .mgCard()
    }

    private var createCard: some View {
        VStack(spacing: 10) {
            HStack(spacing: 8) {
                Image(systemName: "pencil.and.ellipse")
                    .font(.title2.weight(.semibold))
                    .foregroundStyle(MGHorizon.textFaint)
                Text("Criar mod")
                    .font(.headline).foregroundStyle(MGHorizon.text)
                Spacer()
            }
            Label("A criação de mods não é feita dentro do app. Use as ferramentas de desenvolvimento para montar um .zip ou .hmod e importe-o acima.",
                  systemImage: "exclamationmark.triangle")
                .font(.caption)
                .foregroundStyle(MGHorizon.warn)
                .fixedSize(horizontal: false, vertical: true)
        }
        .padding(16)
        .mgCard()
    }

    private var permissionsCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Permissões de mods")
                .font(.subheadline.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            Text("\(mods.mods.count) mod(s) instalado(s). As permissões por mod são definidas na tela Permissões.")
                .font(.caption).foregroundStyle(MGHorizon.textMuted)
        }
        .padding(16)
        .mgCard()
    }

    private func importMod(_ url: URL) async {
        let scoped = url.startAccessingSecurityScopedResource()
        defer { if scoped { url.stopAccessingSecurityScopedResource() } }
        let ext = url.pathExtension.lowercased()
        guard ext == "zip" || ext == "hmod" else {
            notice = "Escolha um arquivo de mod .zip ou .hmod."
            return
        }
        let name = "horizon-mod-import-\(UUID().uuidString).\(ext)"
        let destination = GameFolder.documents.appendingPathComponent(name)
        do {
            try FileManager.default.copyItem(at: url, to: destination)
        } catch {
            notice = error.localizedDescription
            return
        }
        Haptics.tap()
        let answer = await Bridge.send("import \(destination.path)")
        if let error = answer.error {
            notice = error
        } else {
            Haptics.done()
            notice = "Mod importado e ativado."
            try? FileManager.default.removeItem(at: destination)
            Task { await mods.refresh() }
        }
    }
}
