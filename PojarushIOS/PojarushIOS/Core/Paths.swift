import Foundation

// Folder layout inside Documents/Pojarush_Test3, mirroring the Android app
// (there, with storage access, everything sits in /storage/emulated/0/Pojarush_Test3;
// here the app's Documents folder is exposed in the Files app instead).
enum Paths {
    static var root: URL {
        let docs = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0]
        return docs.appendingPathComponent("Pojarush_Test3", isDirectory: true)
    }

    @discardableResult
    static func ensure(_ url: URL) -> URL {
        if !FileManager.default.fileExists(atPath: url.path) {
            try? FileManager.default.createDirectory(at: url, withIntermediateDirectories: true, attributes: nil)
        }
        return url
    }

    static func sub(_ components: String...) -> URL {
        var url = root
        for component in components { url = url.appendingPathComponent(component, isDirectory: true) }
        return ensure(url)
    }

    // Rust area (Horizon). 26.4.1 lives in horizon/game, 26.3 in horizon/game-26.3.
    static func rustGameDir(versionId: String) -> URL {
        if versionId == "26.3" { return sub("horizon", "game-26.3") }
        return sub("horizon", "game")
    }

    // Java area: each version with its own mods, packs, worlds and settings.
    static func javaVersionDir(_ versionId: String) -> URL {
        sub("java", "versions", versionId)
    }

    static func javaModsDir(_ versionId: String) -> URL { ensure(javaVersionDir(versionId).appendingPathComponent("mods", isDirectory: true)) }
    static func javaResourcePacksDir(_ versionId: String) -> URL { ensure(javaVersionDir(versionId).appendingPathComponent("resourcepacks", isDirectory: true)) }
    static func javaShaderPacksDir(_ versionId: String) -> URL { ensure(javaVersionDir(versionId).appendingPathComponent("shaderpacks", isDirectory: true)) }
    static func javaSavesDir(_ versionId: String) -> URL { ensure(javaVersionDir(versionId).appendingPathComponent("saves", isDirectory: true)) }

    static var rustResourcePacksDir: URL { ensure(rustGameDir(versionId: "26.4.1").appendingPathComponent("resourcepacks", isDirectory: true)) }
    static var rustShaderPacksDir: URL { ensure(rustGameDir(versionId: "26.4.1").appendingPathComponent("shaderpacks", isDirectory: true)) }
    static var rustModsDir: URL { ensure(rustGameDir(versionId: "26.4.1").appendingPathComponent("mods", isDirectory: true)) }
    static var rustSavesDir: URL { ensure(rustGameDir(versionId: "26.4.1").appendingPathComponent("saves", isDirectory: true)) }

    static var controlsDir: URL { sub("controls") }
    static var logsDir: URL { sub("logs") }
    static var logFile: URL { logsDir.appendingPathComponent("latest.log") }
    static var musicDir: URL { sub("music") }

    static func appendLog(_ message: String) {
        let formatter = DateFormatter()
        formatter.dateFormat = "HH:mm:ss"
        let line = "[\(formatter.string(from: Date()))] \(message)\n"
        let url = logFile
        if let data = line.data(using: .utf8) {
            if let handle = try? FileHandle(forWritingTo: url) {
                defer { try? handle.close() }
                _ = try? handle.seekToEnd()
                try? handle.write(contentsOf: data)
                return
            }
            try? data.write(to: url, options: [.atomic])
        }
    }

    static func logTail(lines: Int = 120) -> String {
        guard let text = try? String(contentsOf: logFile, encoding: .utf8) else { return "Nada ainda.\n" }
        let all = text.components(separatedBy: "\n")
        return all.suffix(lines).joined(separator: "\n")
    }

    static func folderSize(_ url: URL) -> Int64 {
        var isDirectory: ObjCBool = false
        if FileManager.default.fileExists(atPath: url.path, isDirectory: &isDirectory), !isDirectory.boolValue {
            let size = (try? FileManager.default.attributesOfItem(atPath: url.path)[.size] as? NSNumber)?.int64Value ?? 0
            return size
        }
        guard let enumerator = FileManager.default.enumerator(at: url, includingPropertiesForKeys: [.fileSizeKey], options: []) else { return 0 }
        var total: Int64 = 0
        for case let fileURL as URL in enumerator {
            if let size = try? fileURL.resourceValues(forKeys: [.fileSizeKey]).fileSize {
                total += Int64(size)
            }
        }
        return total
    }

    static func isPreparedRust(versionId: String) -> Bool {
        let dir = rustGameDir(versionId: versionId)
        let marker = dir.appendingPathComponent(".pojarush-prepared.json")
        let jar = dir.appendingPathComponent("minecraft.jar")
        return FileManager.default.fileExists(atPath: marker.path) && FileManager.default.fileExists(atPath: jar.path)
    }

    static func isPreparedJava(versionId: String) -> Bool {
        let dir = javaVersionDir(versionId)
        let marker = dir.appendingPathComponent(".pojarush-prepared.json")
        let jar = dir.appendingPathComponent("minecraft.jar")
        return FileManager.default.fileExists(atPath: marker.path) && FileManager.default.fileExists(atPath: jar.path)
    }
}

enum Format {
    static func megabytes(_ bytes: Int64) -> String {
        if bytes < 1024 { return "\(bytes) B" }
        let mb = Double(bytes) / 1_048_576.0
        if mb < 1024 { return String(format: "%.1f MB", mb) }
        return String(format: "%.2f GB", mb / 1024.0)
    }
    static func count(_ value: Int?) -> String {
        guard let value else { return "—" }
        if value >= 1_000_000 { return String(format: "%.1fM", Double(value) / 1_000_000.0) }
        if value >= 1_000 { return String(format: "%.1fK", Double(value) / 1_000.0) }
        return "\(value)"
    }
}
