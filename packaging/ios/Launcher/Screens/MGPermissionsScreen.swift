import SwiftUI

/// The Permissões de Mods screen: for each installed mod, which of the five permission
/// kinds it is allowed to use. Toggles write through the existing `ModPermissionStore`,
/// so the grants persist. The launcher enforces the device-level camera/gyroscope
/// prompts itself (already working); the per-mod grant manifest here is what a future
/// engine enforcement will read — the grants are real and stored, the engine-side
/// enforcement is a separate concern flagged in the plan.
struct MGPermissionsScreen: View {
    @EnvironmentObject private var mods: ModStore
    @EnvironmentObject private var permissions: ModPermissionStore

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 18) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Permissões de Mods")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("O que cada mod pode usar. Um mod de VR Box pode pedir câmera, giroscópio, controle, um HUD sobre o jogo ou arquivos do mundo.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                        .fixedSize(horizontal: false, vertical: true)
                }
                .padding(.top, 4)

                if mods.loaded && mods.mods.isEmpty {
                    EmptyNote(icon: "lock.shield",
                              text: "Nenhum mod instalado. Os mods importados aparecem aqui com suas permissões.")
                } else {
                    ForEach(mods.mods) { mod in
                        permissionCard(mod: mod)
                    }
                }
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
        .task { mods.refresh() }
    }

    private func permissionCard(mod: InstalledMod) -> some View {
        VStack(alignment: .leading, spacing: 12) {
            HStack(spacing: 10) {
                Image(systemName: "puzzlepiece.fill")
                    .font(.title3)
                    .foregroundStyle(MGHorizon.gold)
                Text(mod.name).font(.headline).foregroundStyle(MGHorizon.text).lineLimit(1)
                Spacer()
                if mod.enabled {
                    Label("Ativo", systemImage: "checkmark.circle.fill")
                        .font(.caption2.weight(.semibold))
                        .foregroundStyle(MGHorizon.ready)
                }
            }
            VStack(spacing: 0) {
                ForEach(ModPermission.allCases) { permission in
                    PermissionRow(
                        permission: permission,
                        granted: permissions.isGranted(permission, for: mod.id)
                    ) { granted in
                        permissions.set(permission, granted: granted, for: mod.id)
                    }
                }
            }
            .mgCard(radius: 12)
        }
    }
}

private struct PermissionRow: View {
    let permission: ModPermission
    let granted: Bool
    let onChange: (Bool) -> Void

    var body: some View {
        Button {
            onChange(!granted)
        } label: {
            HStack(spacing: 12) {
                Image(systemName: permission.symbol)
                    .font(.title3)
                    .frame(width: 28)
                    .foregroundStyle(granted ? MGHorizon.gold : MGHorizon.textFaint)
                VStack(alignment: .leading, spacing: 1) {
                    Text(permission.title)
                        .font(.subheadline.weight(.semibold))
                        .foregroundStyle(MGHorizon.text)
                    Text(permission.detail)
                        .font(.caption)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                Spacer()
                Image(systemName: granted ? "checkmark.circle.fill" : "circle")
                    .font(.title3)
                    .foregroundStyle(granted ? MGHorizon.gold : MGHorizon.textFaint.opacity(0.6))
            }
            .padding(12)
            .background(granted ? MGHorizon.goldGlow : .clear,
                        in: RoundedRectangle(cornerRadius: 10, style: .continuous))
            .contentShape(RoundedRectangle(cornerRadius: 10, style: .continuous))
        }
        .buttonStyle(.plain)
        if permission != .worldFiles {
            Divider().padding(.leading, 52)
        }
    }
}
