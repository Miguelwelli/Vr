import Foundation

// MARK: - Areas and sections (mirror of the Android launcher's top-level ideas)

// The Android app opens with the two areas one tap apart at the top:
// "Rust" (Horizon) plays natively, "Java" plays Mojang's own game.
enum GameArea: String, CaseIterable, Codable {
    case rust = "Rust"
    case java = "Java"
}

// The Android nav sections, in the same order.
enum Section: String, CaseIterable, Identifiable {
    case home, controls, mouse, packs, graphics, music, interface, others
    var id: String { rawValue }

    var title: String {
        switch self {
        case .home: return "Jogar"
        case .controls: return "Controles"
        case .mouse: return "Mouse"
        case .packs: return "Pacotes"
        case .graphics: return "Gráficos"
        case .music: return "Música"
        case .interface: return "Interface"
        case .others: return "Outros"
        }
    }

    var systemImage: String {
        switch self {
        case .home: return "play.circle.fill"
        case .controls: return "gamecontroller.fill"
        case .mouse: return "computermouse.fill"
        case .packs: return "shippingbox.fill"
        case .graphics: return "sparkles.rectangle.stack.fill"
        case .music: return "music.note.list"
        case .interface: return "paintpalette.fill"
        case .others: return "ellipsis.circle.fill"
        }
    }
}

// MARK: - Accounts

// Same account kinds as the Android app: Microsoft, Ely.by and offline.
struct Profile: Codable, Identifiable, Equatable {
    var name: String
    var microsoft: Bool = false
    var uuid: String = ""
    var accessToken: String = ""
    var refreshToken: String = ""
    var expiresAt: TimeInterval = 0
    var xuid: String = ""
    var ely: Bool = false
    var clientToken: String = ""

    var id: String { key }
    var key: String {
        if microsoft { return "ms:" + uuid.lowercased().replacingOccurrences(of: "-", with: "") }
        if ely { return "ely:" + uuid.lowercased().replacingOccurrences(of: "-", with: "") }
        return "offline:" + name.lowercased()
    }
    var kindTitle: String {
        if microsoft { return "Microsoft" }
        if ely { return "Ely.by" }
        return "Offline"
    }
    var isExpired: Bool {
        microsoft && expiresAt > 0 && Date().timeIntervalSince1970 > expiresAt - 300
    }
}

enum LauncherError: LocalizedError {
    case message(String)
    var errorDescription: String? {
        switch self {
        case .message(let text): return text
        }
    }
}

// MARK: - Settings

struct LauncherSettings: Codable {
    var area: GameArea = .rust
    var languageCode: String = "pt-BR" // "pt-BR" or "en"
    var rustVersionId: String = "26.4.1"
    var javaVersionId: String = "1.21.11"
    var resolutionPercent: Double = 100
    var graphicsAPI: String = "Metal"
    var vsync: Bool = true
    var ramMB: Int = 0 // 0 = automatic
    var fastCores: Bool = true
    var controlsOpacity: Double = 0.85
    var buttonScale: Double = 1.0
    var cameraSensitivity: Double = 1.0
    var longPressBreakSeconds: Double = 0.25
    var tapToUse: Bool = true
    var vibrateOnTouch: Bool = true
    var virtualMouse: Bool = true
    var mouseSpeed: Double = 1.0
    var mouseSize: Double = 1.0
    var accentName: String = "green" // green | blue | orange | purple | pink
    var onboardingDone: Bool = false
}

// MARK: - Control layouts
//
// On-disk format is the same one the Android app uses in controls/*.json:
// { "pojarush": 1, "name": ..., "info": {author, description, version},
//   "layers": [...], "buttons": [{id, text, layer, x, y, width:{dp}, height:{dp},
//   visibility, press/tap/toggle:[{t:"key", code}]}] }.
// Unknown fields from newer layouts are ignored on decode and the full JSON
// document is kept writable from the editor/model.

struct ControlInfo: Codable {
    var author: String?
    var description: String?
    var version: String?
    var versionCode: Int?
}

struct ControlLayer: Codable, Identifiable {
    var id: String
    var visible: Bool?
    var visibility: String?
}

struct ControlAction: Codable {
    var t: String
    var code: Int?
}

struct ControlDim: Codable {
    var dp: Double?
    var fraction: Double?
}

struct ControlButton: Codable, Identifiable {
    var id: String
    var text: String?
    var layer: String?
    var x: Double
    var y: Double
    var width: ControlDim?
    var height: ControlDim?
    var visibility: String?
    var press: [ControlAction]?
    var tap: [ControlAction]?
    var toggle: [ControlAction]?
    var image: String?
}

struct ControlLayout: Codable, Identifiable {
    var pojarush: Int?
    var name: String
    var info: ControlInfo?
    var layers: [ControlLayer]?
    var buttons: [ControlButton]
    var id: String { name }
}

// Built-in layouts, generated in the same schema (not copied files).
// Positions are fractions of the screen (x from the left, y from the top);
// Android keycodes are kept in the actions (W=51, A=29, S=47, D=32,
// SPACE=62, E=33, SHIFT=59 ...), like the Android layouts.
enum DefaultLayouts {
    static func make(name: String, author: String, description: String, tablet: Bool) -> ControlLayout {
        func key(_ code: Int) -> [ControlAction] { [ControlAction(t: "key", code: code)] }
        func dim(_ value: Double) -> ControlDim { ControlDim(dp: value, fraction: nil) }
        let buttons: [ControlButton] = [
            ControlButton(id: "stick", text: "●", layer: "play", x: 0.055, y: 0.60, width: dim(tablet ? 64 : 56), height: dim(tablet ? 64 : 56), visibility: "ALWAYS", press: key(51), tap: [], toggle: [], image: "joystick_frame"),
            ControlButton(id: "jump", text: "⤒", layer: "play", x: 0.875, y: 0.66, width: dim(52), height: dim(52), visibility: "ALWAYS", press: key(62), tap: key(62), toggle: [], image: "jump"),
            ControlButton(id: "attack", text: "ATK", layer: "play", x: 0.775, y: 0.50, width: dim(52), height: dim(52), visibility: "ALWAYS", press: key(50), tap: [], toggle: [], image: nil),
            ControlButton(id: "place", text: "USE", layer: "play", x: 0.925, y: 0.44, width: dim(48), height: dim(48), visibility: "ALWAYS", press: [], tap: key(33), toggle: [], image: "interact"),
            ControlButton(id: "sneak", text: "⇩", layer: "play", x: 0.815, y: 0.78, width: dim(44), height: dim(44), visibility: "ALWAYS", press: [], tap: [], toggle: key(59), image: nil),
            ControlButton(id: "inventory", text: "INV", layer: "play", x: 0.575, y: 0.08, width: dim(44), height: dim(44), visibility: "ALWAYS", press: [], tap: key(33), toggle: [], image: "inv"),
            ControlButton(id: "chat", text: "T", layer: "play", x: 0.505, y: 0.05, width: dim(40), height: dim(40), visibility: "ALWAYS", press: [], tap: [ControlAction(t: "key", code: 48), ControlAction(t: "keyboard", code: nil)], toggle: [], image: "chat_button"),
            ControlButton(id: "menu", text: "☰", layer: "always", x: 0.035, y: 0.05, width: dim(44), height: dim(44), visibility: "ALWAYS", press: [], tap: [ControlAction(t: "menu", code: nil)], toggle: [], image: nil),
        ]
        return ControlLayout(
            pojarush: 1,
            name: name,
            info: ControlInfo(author: author, description: description, version: "1.0", versionCode: 1),
            layers: [
                ControlLayer(id: "play", visible: true, visibility: "ALWAYS"),
                ControlLayer(id: "always", visible: true, visibility: "ALWAYS"),
            ],
            buttons: buttons
        )
    }

    static var pojarushPhone: ControlLayout {
        make(name: "Pojarush (padrão)", author: "Wanders_Test3", description: "Touch layout padrão do Pojarush para celular.", tablet: false)
    }
    static var pojarushTablet: ControlLayout {
        make(name: "Pojarush (tablet)", author: "Wanders_Test3", description: "Touch layout padrão do Pojarush para tablet.", tablet: true)
    }
    static var bedrockPhone: ControlLayout {
        make(name: "Bedrock Default", author: "Wanders_Test3", description: "Layout no estilo do Minecraft: Bedrock Edition.", tablet: false)
    }
}

// MARK: - Mojang API models

struct VersionManifest: Codable {
    struct Latest: Codable { let release: String; let snapshot: String }
    struct Entry: Codable, Identifiable {
        let id: String
        let type: String
        let url: String
        let sha1: String?
        let releaseTime: String?
        var hash: String { sha1 ?? id }
    }
    let latest: Latest
    let versions: [Entry]
}

struct VersionDetail: Codable {
    struct File: Codable {
        let sha1: String
        let size: Int
        let url: String
    }
    struct Downloads: Codable {
        let client: File?
        let server: File?
    }
    struct AssetIndex: Codable {
        let id: String
        let sha1: String
        let size: Int
        let url: String
        let totalSize: Int?
    }
    struct Library: Codable { let name: String }
    let id: String
    let type: String?
    let mainClass: String?
    let assetIndex: AssetIndex?
    let downloads: Downloads?
    let libraries: [Library]?
}

struct AssetIndexFile: Codable {
    struct Object: Codable {
        let hash: String
        let size: Int
    }
    let objects: [String: Object]
}

struct PreparedInfo: Codable {
    var versionId: String
    var preparedAt: Date
    var clientSha1: String?
}

// MARK: - Modrinth API models

struct ModrinthSearch: Codable {
    let hits: [ModrinthHit]
    let total_hits: Int?
}

struct ModrinthHit: Codable, Identifiable {
    let project_id: String
    let title: String
    let slug: String
    let description: String?
    let downloads: Int?
    let icon_url: String?
    let project_type: String?
    let author: String?
    var id: String { project_id }
}

struct ModrinthFile: Codable {
    let url: String
    let filename: String
    let primary: Bool?
    let size: Int?
}

struct ModrinthVersion: Codable {
    let id: String
    let version_number: String?
    let name: String?
    let files: [ModrinthFile]?
    let game_versions: [String]?
    let loaders: [String]?
    let version_type: String?
}

// MARK: - Tiny pt-BR / English strings for the main chrome

enum L {
    static func get(_ settings: LauncherSettings, pt: String, en: String) -> String {
        settings.languageCode.hasPrefix("en") ? en : pt
    }
}
