import Foundation
import Combine

/// One installed content mod, read from the game's `horizon-mods` folder.
struct InstalledMod: Identifiable, Hashable, Sendable {
    let id: String
    let name: String
    let version: String
    var enabled: Bool
}

/// Reads and toggles the content mods the engine imported into `horizon-mods`.
///
/// The engine keeps mods in `Documents/horizon-mods/` (one folder per mod, each with a
/// `horizon-mod.toml`) and the player's on/off list in `Documents/horizon-mods.txt` as
/// `mod.<id>:true` / `mod.<id>:false` lines (the same `ModList` the Rust side reads).
/// Toggling a mod here writes that file, so the change is real and the engine picks it
/// up on the next start — not a UI-only switch.
@MainActor
final class ModStore: ObservableObject {
    @Published private(set) var mods: [InstalledMod] = []
    @Published private(set) var loaded = false

    static let folder = GameFolder.documents.appendingPathComponent("horizon-mods")
    static let listFile = GameFolder.documents.appendingPathComponent("horizon-mods.txt")

    /// Read the folder and the enabled list. Call when the screen appears and after an import.
    func refresh() {
        let enabled = Self.enabledSet()
        mods = Self.listMods().map { InstalledMod(id: $0.id, name: $0.name, version: $0.version, enabled: enabled.contains($0.id)) }
        loaded = true
    }

    /// Turn a mod on or off by rewriting its line in `horizon-mods.txt`, preserving the
    /// rest of the file. The engine reads this on its next start.
    func setEnabled(_ id: String, enabled: Bool) {
        let path = Self.listFile.path
        let current = (try? String(contentsOfFile: path, encoding: .utf8)) ?? ""
        let lines = current.components(separatedBy: "\n")
        // Drop any existing line for this id, then add the new one at the top.
        var kept = lines.filter { !$0.hasPrefix("mod.\(id):") }
        kept.insert("mod.\(id):\(enabled ? "true" : "false")", at: 0)
        let result = kept.joined(separator: "\n")
        try? result.write(to: Self.listFile, atomically: true, encoding: .utf8)
        Haptics.tap()
        mods.removeAll { $0.id == id }
        if enabled {
            mods.insert(InstalledMod(id: id, name: name(for: id), version: version(for: id), enabled: true), at: 0)
        } else {
            mods.append(InstalledMod(id: id, name: name(for: id), version: version(for: id), enabled: false))
        }
    }

    private func name(for id: String) -> String {
        mods.first { $0.id == id }?.name ?? id
    }

    private func version(for id: String) -> String {
        mods.first { $0.id == id }?.version ?? ""
    }

    /// The set of mod ids currently marked `true` in `horizon-mods.txt`.
    private static func enabledSet() -> Set<String> {
        guard let text = try? String(contentsOfFile: listFile.path, encoding: .utf8) else { return [] }
        return Set(text.lines()
            .filter { $0.hasSuffix(":true") }
            .compactMap { $0.prefix(while: { $0 != ":" }).dropFirst(4).trimmingCharacters(in: .whitespaces) }
            .map { String($0) })
    }

    /// List every mod folder that carries a `horizon-mod.toml`, with its manifest fields.
    private static func listMods() -> [(id: String, name: String, version: String)] {
        let fm = FileManager.default
        guard let entries = try? fm.contentsOfDirectory(at: folder, includingPropertiesForKeys: nil) else { return [] }
        return entries.sorted { $0.lastPathComponent < $1.lastPathComponent }.compactMap { entry in
            guard entry.hasDirectoryPath,
                  let manifest = try? String(contentsOfFile: entry.appendingPathComponent("horizon-mod.toml").path,
                                             encoding: .utf8),
                  let fields = ManifestFields(manifest) else { return nil }
            return (fields.id, fields.name, fields.version)
        }
    }
}

/// The subset of `horizon-mod.toml` the Mods screen shows.
private struct ManifestFields {
    let id: String
    let name: String
    let version: String

    /// A minimal TOML reader for the manifest's flat string keys. The manifest is a
    /// simple `key = "value"` file for the fields we need, so we parse those lines
    /// directly rather than pull in a TOML dependency.
    init?(_ text: String) {
        var id = "", name = "", version = ""
        for line in text.lines() {
            let trimmed = line.trimmingCharacters(in: .whitespaces)
            if let (key, value) = Self.split(trimmed) {
                switch key {
                case "id": id = value
                case "name": name = value
                case "version": version = value
                default: break
                }
            }
        }
        guard !id.isEmpty else { return nil }
        self.id = id
        self.name = name.isEmpty ? id : name
        self.version = version
    }

    private static func split(_ line: String) -> (String, String)? {
        guard line.hasPrefix("[") == false, let eq = line.firstIndex(of: "=") else { return nil }
        let key = String(line[line.startIndex..<eq]).trimmingCharacters(in: .whitespaces)
        let raw = String(line[line.index(after: eq)...]).trimmingCharacters(in: .whitespaces)
        let value = raw.hasPrefix("\"") && raw.hasSuffix("\"")
            ? String(raw.dropFirst().dropLast())
            : raw
        return (key, value)
    }
}

private extension String {
    func lines() -> [String] { components(separatedBy: "\n") }
}
