import SwiftUI

/// The Versões screen: the Horizon builds the launcher knows about, newest first, from
/// the existing `UpdateChecker` (which reads GitHub releases). Tapping a build opens
/// its release notes. The current build is marked, and a newer one offers to update.
struct MGVersoesScreen: View {
    @EnvironmentObject private var updates: UpdateChecker
    @State private var selected: AppRelease?

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 14) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Versões")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("As versões do Horizon lançadas para o iPhone.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                .padding(.top, 4)

                if updates.releasesFailed {
                    EmptyNote(icon: "wifi.exclamationmark",
                              text: "Não foi possível carregar as versões. Verifique a conexão e tente novamente.")
                    Button { Task { await updates.reload() } } label: {
                        Label("Tentar novamente", systemImage: "arrow.clockwise")
                            .foregroundStyle(MGHorizon.gold)
                    }
                    .buttonStyle(.plain)
                } else if updates.releases.isEmpty {
                    EmptyNote(icon: "arrow.down.circle", text: "Nenhuma versão encontrada.")
                } else {
                    ForEach(updates.releases) { release in
                        versionRow(release)
                    }
                }
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
        .sheet(item: $selected) { release in
            WhatsNewSheet(release: release)
        }
        .task { if updates.releases.isEmpty { await updates.reload() } }
    }

    private func versionRow(_ release: AppRelease) -> some View {
        Button {
            selected = release
        } label: {
            HStack(spacing: 12) {
                VStack(alignment: .leading, spacing: 4) {
                    HStack(spacing: 8) {
                        Text(release.version)
                            .font(.headline)
                            .foregroundStyle(MGHorizon.text)
                        if updates.isCurrent(release) {
                            Text("atual")
                                .font(.caption2.weight(.bold))
                                .foregroundStyle(MGHorizon.ready)
                                .padding(.horizontal, 6).padding(.vertical, 2)
                                .background(MGHorizon.ready.opacity(0.18), in: Capsule())
                        } else if updates.isNewer(release) {
                            Text("novo")
                                .font(.caption2.weight(.bold))
                                .foregroundStyle(MGHorizon.gold)
                                .padding(.horizontal, 6).padding(.vertical, 2)
                                .background(MGHorizon.goldGlow, in: Capsule())
                        }
                    }
                    Text("build \(release.build)")
                        .font(.caption).foregroundStyle(MGHorizon.textMuted)
                    if let published = release.published {
                        Text(published, format: .dateTime.month(.abbreviated).day())
                            .font(.caption2).foregroundStyle(MGHorizon.textFaint)
                    }
                }
                Spacer()
                Image(systemName: "chevron.right")
                    .font(.caption.weight(.semibold))
                    .foregroundStyle(MGHorizon.textFaint)
            }
            .padding(14)
            .mgCard(radius: 14)
        }
        .buttonStyle(.plain)
    }
}
