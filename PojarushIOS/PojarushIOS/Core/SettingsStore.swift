import Foundation

// Launcher settings + control layouts, persisted as JSON in
// Documents/Pojarush_Test3 (settings in UserDefaults; layouts as .json files
// in controls/, the same folder/shape the Android app uses).
final class SettingsStore: ObservableObject {
    @Published var settings: LauncherSettings {
        didSet { saveSettings() }
    }
    @Published private(set) var layouts: [ControlLayout] = []
    @Published var activeLayoutName: String = "" {
        didSet { UserDefaults.standard.set(activeLayoutName, forKey: "pojarush.activeLayout") }
    }

    private let settingsKey = "pojarush.settings.v1"

    init() {
        if let data = UserDefaults.standard.data(forKey: settingsKey),
           let decoded = try? JSONDecoder().decode(LauncherSettings.self, from: data) {
            settings = decoded
        } else {
            settings = LauncherSettings()
        }
        activeLayoutName = UserDefaults.standard.string(forKey: "pojarush.activeLayout") ?? ""
        loadLayouts()
    }

    var activeLayout: ControlLayout? {
        layouts.first { $0.name == activeLayoutName } ?? layouts.first
    }

    private func saveSettings() {
        if let data = try? JSONEncoder().encode(settings) {
            UserDefaults.standard.set(data, forKey: settingsKey)
        }
    }

    // MARK: - Layouts

    func loadLayouts() {
        Paths.ensure(Paths.controlsDir)
        var loaded: [ControlLayout] = []
        let files = (try? FileManager.default.contentsOfDirectory(at: Paths.controlsDir, includingPropertiesForKeys: nil)) ?? []
        for file in files.sorted(by: { $0.lastPathComponent < $1.lastPathComponent }) where file.pathExtension == "json" {
            guard let data = try? Data(contentsOf: file),
                  let text = String(data: data, encoding: .utf8),
                  CoreBridge.controlsError(json: text) == nil,
                  let layout = try? JSONDecoder().decode(ControlLayout.self, from: data) else {
                continue
            }
            loaded.append(layout)
        }
        if loaded.isEmpty {
            loaded = [DefaultLayouts.pojarushPhone, DefaultLayouts.pojarushTablet, DefaultLayouts.bedrockPhone]
            for layout in loaded { writeLayout(layout) }
        }
        layouts = loaded
        if !loaded.contains(where: { $0.name == activeLayoutName }) {
            activeLayoutName = loaded.first?.name ?? ""
        }
    }

    func saveLayout(_ layout: ControlLayout) {
        writeLayout(layout)
        if let index = layouts.firstIndex(where: { $0.name == layout.name }) {
            layouts[index] = layout
        } else {
            layouts.append(layout)
        }
    }

    func deleteLayout(named name: String) {
        layouts.removeAll { $0.name == name }
        let file = layoutFile(named: name)
        try? FileManager.default.removeItem(at: file)
        if activeLayoutName == name { activeLayoutName = layouts.first?.name ?? "" }
    }

    private func layoutFile(named name: String) -> URL {
        let safe = name.components(separatedBy: CharacterSet.alphanumerics.inverted).joined(separator: "_")
        return Paths.controlsDir.appendingPathComponent("\(safe.isEmpty ? "layout" : safe).json")
    }

    private func writeLayout(_ layout: ControlLayout) {
        let encoder = JSONEncoder()
        encoder.outputFormatting = [.prettyPrinted, .sortedKeys]
        if let data = try? encoder.encode(layout) {
            try? data.write(to: layoutFile(named: layout.name), options: [.atomic])
        }
    }

    // The user's own music files live in Documents/Pojarush_Test3/music
    // (copied there on import, so they survive in the Files app).
    func importMusic(from source: URL) -> URL? {
        let destination = Paths.musicDir.appendingPathComponent(source.lastPathComponent)
        if FileManager.default.fileExists(atPath: destination.path) { return destination }
        do {
            try FileManager.default.copyItem(at: source, to: destination)
            return destination
        } catch {
            return nil
        }
    }
}
