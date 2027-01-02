import SwiftUI

/// The Mods screen: the Import Mods entry at the very top (no scrolling needed to find
/// it), the installed mods with a real on/off toggle, and navigation to Modpacks,
/// Shaders and the per-mod permissions.
///
/// The toggle writes `mod.<id>:true|false` into the game's `horizon-mods.txt` (the same
/// file the Rust `ModList` reads), so it is a real switch the engine honours on the next
/// start — not a UI-only checkbox. The import button reuses the existing `ModImporter`
/// file-picker + bridge path.
struct MGModsScreen: View {
    @EnvironmentObject private var mods: ModStore
    @State private var notice: String?
    @State private var choosing = false
    @State private var showPacks = false
    @State private var showShaders = false
    @State private var showPermissions = false

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 18) {
                importCard
                destinations
                installedSection
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .sheet(isPresented: $showPacks) { MGModpacksScreen() }
        .sheet(isPresented: $showShaders) { MGShadersScreen() }
        .sheet(isPresented: $showPermissions) { MGPermissionsScreen() }
        .alert("Mods", isPresented: Binding(get: { notice != nil }, set: { if !$0 { notice = nil } })) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(notice ?? "")
        }
    }

    // MARK: - Import (always at the top)

    private var importCard: some View {
        VStack(spacing: 10) {
            HStack(spacing: 8) {
                Image(systemName: "square.and.arrow.down")
                    .font(.title2.weight(.semibold))
                    .foregroundStyle(MGHorizon.gold)
                Text("Importar Mods")
                    .font(.headline).foregroundStyle(MGHorizon.text)
                Spacer()
            }
            Text("Um mod traz blocos, itens, receitas e texturas. Código Java não roda, então mods como o Sodium não farão nada.")
                .font(.caption).foregroundStyle(MGHorizon.textMuted)
                .fixedSize(horizontal: false, vertical: true)
            Button { choosing = true } label: {
                Label("Importar Mods", systemImage: "square.and.arrow.down")
                    .font(.body.weight(.semibold))
                    .foregroundStyle(MGHorizon.void)
                    .frame(maxWidth: .infinity, minHeight: 48)
                    .background(MGHorizon.gold, in: Capsule())
            }
            .buttonStyle(.plain)
        }
        .padding(16)
        .mgCard()
        .fileImporter(isPresented: $choosing, allowedContentTypes: [.item]) { result in
            switch result {
            case let .success(url): Task { await importMod(url) }
            case let .failure(error): notice = error.localizedDescription
            }
        }
    }

    // MARK: - Destinations

    private var destinations: some View {
        HStack(spacing: 10) {
            destination("Modpacks", "shippingbox", show: $showPacks)
            destination("Shaders", "waves", show: $showShaders)
            destination("Permissões", "lock.shield", show: $showPermissions)
        }
    }

    private func destination(_ title: String, _ icon: String, show: Binding<Bool>) -> some View {
        Button { Haptics.tap(); show.wrappedValue = true } label: {
            VStack(spacing: 6) {
                Image(systemName: icon).font(.title3.weight(.semibold)).foregroundStyle(MGHorizon.gold)
                Text(title).font(.caption2.weight(.semibold)).foregroundStyle(MGHorizon.text)
            }
            .frame(maxWidth: .infinity)
            .padding(.vertical, 14)
            .mgCard(radius: 14)
        }
        .buttonStyle(.plain)
    }

    // MARK: - Installed mods

    private var installedSection: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Mods instalados")
                .font(.subheadline.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            if mods.loaded && mods.mods.isEmpty {
                EmptyNote(icon: "puzzlepiece",
                          text: "Nenhum mod importado. Use Importar Mods acima para adicionar um .zip ou .hmod.")
            } else {
                ForEach(mods.mods) { mod in
                    ModRow(mod: mod) { enabled in
                        mods.setEnabled(mod.id, enabled: enabled)
                    }
                }
            }
        }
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
            let values = try url.resourceValues(forKeys: [.fileSizeKey, .isRegularFileKey])
            guard values.isRegularFile == true else { notice = "Escolha um arquivo regular."; return }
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

/// One installed mod row with a real on/off toggle.
private struct ModRow: View {
    let mod: InstalledMod
    let onToggle: (Bool) -> Void

    var body: some View {
        HStack(spacing: 12) {
            Image(systemName: mod.enabled ? "puzzlepiece.fill" : "puzzlepiece")
                .font(.title2)
                .foregroundStyle(mod.enabled ? MGHorizon.gold : MGHorizon.textFaint)
            VStack(alignment: .leading, spacing: 2) {
                Text(mod.name).font(.headline).foregroundStyle(MGHorizon.text).lineLimit(1)
                Text(mod.version.isEmpty ? "mod" : "v\(mod.version)")
                    .font(.caption).foregroundStyle(MGHorizon.textMuted)
            }
            Spacer()
            Toggle("", isOn: Binding(
                get: { mod.enabled },
                set: { onToggle($0) }
            ))
            .labelsHidden()
            .tint(MGHorizon.gold)
            .scaleEffect(0.85)
        }
        .padding(14)
        .mgCard(radius: 14)
    }
}
