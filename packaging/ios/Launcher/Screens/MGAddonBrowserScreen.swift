import SwiftUI

/// A Modrinth browser for one add-on kind, used by the Modpacks and Shaders screens.
/// It reuses the existing `AddonStore` search + `AddonDownloader` install path, so
/// browsing, downloading and installing an add-on is the same working flow the Add-ons
/// tab already uses — only the kind and the heading change.
struct MGAddonBrowserScreen: View {
    @EnvironmentObject private var addons: AddonStore
    let kind: AddonKind
    let title: String
    let subtitle: String

    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(alignment: .leading, spacing: 14) {
                    VStack(alignment: .leading, spacing: 4) {
                        Text(title)
                            .font(.system(size: 28, weight: .bold, design: .rounded))
                            .foregroundStyle(MGHorizon.text)
                        Text(subtitle)
                            .font(.subheadline)
                            .foregroundStyle(MGHorizon.textMuted)
                    }
                    .padding(.top, 4)

                    searchField

                    if addons.phase == .loaded && addons.results.isEmpty && addons.query.isEmpty {
                        EmptyNote(icon: "shippingbox",
                                  text: "Nada para Minecraft \(ModrinthClient.gameVersion) ainda.")
                    } else {
                        results
                    }
                }
                .padding(.horizontal, 20)
                .padding(.bottom, 28)
            }
            .background(MGBackground().ignoresSafeArea())
            .navigationBarHidden(true)
            .task(id: "\(kind.rawValue)|\(addons.query)") {
                await search()
            }
            .refreshable {
                addons.kind = kind
                await addons.search()
            }
        }
    }

    private var searchField: some View {
        HStack(spacing: 8) {
            Image(systemName: "magnifyingglass")
                .foregroundStyle(MGHorizon.textFaint)
            TextField("Buscar em Modrinth", text: $addons.query)
                .tint(MGHorizon.gold)
            Button {
                Task { await search() }
            } label: {
                Image(systemName: "arrow.magnifyingglass")
                    .foregroundStyle(MGHorizon.gold)
            }
        }
        .padding(10)
        .mgCard(radius: 12)
    }

    private var results: some View {
        LazyVStack(spacing: 10) {
            ForEach(addons.results) { hit in
                AddonRow(hit: hit)
            }
        }
    }

    private func search() async {
        addons.kind = kind
        await addons.search()
    }
}

/// The Modpacks screen: Modrinth mods (the modpack download path), in the MG Horizon shell.
struct MGModpacksScreen: View {
    var body: some View {
        MGAddonBrowserScreen(
            kind: .mod,
            title: "Modpacks",
            subtitle: "Pacotes de mods para Minecraft \(ModrinthClient.gameVersion)."
        )
    }
}

/// The Shaders screen: Modrinth shaders, in the MG Horizon shell.
struct MGShadersScreen: View {
    var body: some View {
        MGAddonBrowserScreen(
            kind: .shader,
            title: "Shaders",
            subtitle: "Efeitos de luz e sombra para Minecraft \(ModrinthClient.gameVersion)."
        )
    }
}
