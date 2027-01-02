import Foundation
import Combine

/// The permissions a content mod may ask to use. These are the five the design lists:
/// camera, gyroscope, control, a HUD drawn over the game, and the player's world files.
///
/// This is the launcher's grant manifest: which of these each installed mod is allowed
/// to use. The launcher stores the grants and shows them on the Permissões screen; the
/// engine's enforcement of them is a separate, engine-side concern (see the plan). The
/// grants themselves are real and persisted.
enum ModPermission: String, CaseIterable, Identifiable, Sendable {
    case camera, gyroscope, control, hudOverGame, worldFiles

    var id: String { rawValue }

    var title: String {
        switch self {
        case .camera: return "Câmera"
        case .gyroscope: return "Giroscópio"
        case .control: return "Controle"
        case .hudOverGame: return "HUD sobre o jogo"
        case .worldFiles: return "Arquivos do mundo"
        }
    }

    var symbol: String {
        switch self {
        case .camera: return "video.fill"
        case .gyroscope: return "gauge.with.dots.needle.33percent"
        case .control: return "hand.raise.fill"
        case .hudOverGame: return "square.on.square"
        case .worldFiles: return "folder.fill"
        }
    }

    var detail: String {
        switch self {
        case .camera: return "Usar a câmera do dispositivo."
        case .gyroscope: return "Ler o giroscópio e o movimento."
        case .control: return "Responder a toques e gestos."
        case .hudOverGame: return "Desenhar uma interface sobre o jogo."
        case .worldFiles: return "Ler e escrever arquivos do mundo."
        }
    }
}

/// Per-mod permission grants, persisted as JSON in Application Support.
@MainActor
final class ModPermissionStore: ObservableObject {
    /// mod id → the set of permissions granted to it.
    @Published private(set) var grants: [String: Set<ModPermission>] = [:]

    private static let file = URL.applicationSupportDirectory
        .appendingPathComponent("mod-permissions.json")

    init() { load() }

    /// Whether `mod` has been granted `permission`. A mod with no entry has nothing granted.
    func isGranted(_ permission: ModPermission, for mod: String) -> Bool {
        grants[mod]?.contains(permission) ?? false
    }

    /// Grant or revoke one permission for a mod. A revoke of a permission the mod never
    /// had is a no-op that still persists the current state.
    func set(_ permission: ModPermission, granted: Bool, for mod: String) {
        var set = grants[mod] ?? []
        if granted { set.insert(permission) } else { set.remove(permission) }
        grants[mod] = set
        save()
        Haptics.tap()
    }

    /// The permissions granted to a mod, in a stable order for display.
    func granted(for mod: String) -> [ModPermission] {
        (grants[mod] ?? []).sorted { $0.rawValue < $1.rawValue }
    }

    private func load() {
        guard let data = try? Data(contentsOf: Self.file),
              let dict = try? JSONDecoder().decode([String: [String]].self, from: data) else { return }
        grants = dict.mapValues { Set($0.compactMap(ModPermission.init(rawValue:))) }
    }

    private func save() {
        let dict: [String: [String]] = grants.mapValues { Array($0).map(\.rawValue) }
        if let data = try? JSONEncoder().encode(dict) { try? data.write(to: Self.file, options: .atomic) }
    }
}
