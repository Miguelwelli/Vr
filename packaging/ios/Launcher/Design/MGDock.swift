import SwiftUI

/// The MG Horizon launcher's seven dock destinations, in the fixed order the design
/// specifies. These are the top-level screens; deeper screens (Modpacks, Shaders,
/// Gráficos, etc.) are reached from within one of these and do not add dock items.
enum MGDock: String, CaseIterable, Identifiable {
    case inicio, contas, mods, versoes, servidores, perfil, ajustes

    var id: String { rawValue }

    /// The label shown under the dock icon.
    var title: String {
        switch self {
        case .inicio: return "Início"
        case .contas: return "Contas"
        case .mods: return "Mods"
        case .versoes: return "Versões"
        case .servidores: return "Servidores"
        case .perfil: return "Perfil"
        case .ajustes: return "Ajustes"
        }
    }

    /// The SF Symbol for the dock icon. Contas uses a key, Perfil a person, per the design.
    var icon: String {
        switch self {
        case .inicio: return "house.fill"
        case .contas: return "key.fill"
        case .mods: return "puzzlepiece.fill"
        case .versoes: return "arrow.down.circle.fill"
        case .servidores: return "globe.fill"
        case .perfil: return "person.fill"
        case .ajustes: return "gearshape.fill"
        }
    }
}

/// The single floating dock, fixed at the bottom of the launcher. It is the same
/// size and position on every screen (it lives in the root, outside the per-screen
/// content), and only the active destination is purple. The wallpaper and the
/// loading screen render without it.
struct MGDockBar: View {
    let selection: Binding<MGDock>

    var body: some View {
        HStack(spacing: 4) {
            ForEach(MGDock.allCases) { item in
                Button {
                    Haptics.tap()
                    withAnimation(.easeOut(duration: 0.2)) { selection.wrappedValue = item }
                } label: {
                    VStack(spacing: 3) {
                        Image(systemName: item.icon)
                            .font(.system(size: 22, weight: .semibold))
                            .frame(width: 30, height: 26)
                        Text(item.title)
                            .font(.system(size: 9, weight: .semibold))
                            .lineLimit(1)
                    }
                    .foregroundStyle(selection.wrappedValue == item ? MGHorizon.royal : MGHorizon.textFaint)
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 8)
                    .contentShape(Rectangle())
                    .background(
                        selection.wrappedValue == item
                            ? RoundedRectangle(cornerRadius: 12, style: .continuous)
                                .fill(MGHorizon.royal.opacity(0.18))
                            : RoundedRectangle(cornerRadius: 12, style: .continuous).fill(.clear)
                    )
                }
                .buttonStyle(.plain)
                .accessibilityLabel(item.title)
                .accessibilityAddTraits(selection.wrappedValue == item ? .isSelected : [])
            }
        }
        .padding(.horizontal, 8)
        .padding(.vertical, 6)
        .mgGlass(radius: 22)
        .shadow(color: .black.opacity(0.4), radius: 12, y: 6)
    }
}
