import CryptoKit
import Foundation

// Downloads with progress, SHA-1 verification, the Mojang version manifest
// and the Modrinth catalog — the same services the Android launcher uses.

final class Downloader: NSObject, URLSessionDownloadDelegate {
    static let shared = Downloader()

    private var session: URLSession!
    private var continuations: [Int: CheckedContinuation<URL, Error>] = [:]
    private var progressHandlers: [Int: (Double) -> Void] = [:]
    private var destinations: [Int: URL] = [:]

    override init() {
        super.init()
        let config = URLSessionConfiguration.default
        session = URLSession(configuration: config, delegate: self, delegateQueue: .main)
    }

    @MainActor
    func download(url: URL, to destination: URL, progress: ((Double) -> Void)? = nil) async throws -> URL {
        try await withCheckedThrowingContinuation { continuation in
            let task = session.downloadTask(with: url)
            continuations[task.taskIdentifier] = continuation
            if let progress { progressHandlers[task.taskIdentifier] = progress }
            destinations[task.taskIdentifier] = destination
            task.resume()
        }
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask, didWriteData bytesWritten: Int64, totalBytesWritten: Int64, totalBytesExpectedToWrite: Int64) {
        guard totalBytesExpectedToWrite > 0 else { return }
        let fraction = Double(totalBytesWritten) / Double(totalBytesExpectedToWrite)
        progressHandlers[downloadTask.taskIdentifier]?(min(max(fraction, 0), 1))
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask, didFinishDownloadingTo location: URL) {
        let identifier = downloadTask.taskIdentifier
        guard let continuation = continuations.removeValue(forKey: identifier) else { return }
        progressHandlers.removeValue(forKey: identifier)
        let destination = destinations.removeValue(forKey: identifier)
        let status = (downloadTask.response as? HTTPURLResponse)?.statusCode ?? 0
        if !(200...299).contains(status) {
            continuation.resume(throwing: LauncherError.message("Download falhou (HTTP \(status)): \(downloadTask.currentRequest?.url?.absoluteString ?? "")"))
            return
        }
        guard let destination else {
            continuation.resume(throwing: LauncherError.message("Destino do download indefinido"))
            return
        }
        do {
            try? FileManager.default.removeItem(at: destination)
            try FileManager.default.createDirectory(at: destination.deletingLastPathComponent(), withIntermediateDirectories: true)
            try FileManager.default.moveItem(at: location, to: destination)
            continuation.resume(returning: destination)
        } catch {
            continuation.resume(throwing: error)
        }
    }

    func urlSession(_ session: URLSession, task: URLSessionTask, didCompleteWithError error: Error?) {
        guard let error else { return }
        let identifier = task.taskIdentifier
        if let continuation = continuations.removeValue(forKey: identifier) {
            progressHandlers.removeValue(forKey: identifier)
            destinations.removeValue(forKey: identifier)
            continuation.resume(throwing: error)
        }
    }
}

enum MojangAPI {
    static let userAgent = "Pojarush_Test3-iOS/3.0.6 (launcher)"

    static func fetchManifest() async throws -> VersionManifest {
        let url = try url("https://piston-meta.mojang.com/mc/game/version_manifest_v2.json")
        let (data, _) = try await URLSession.shared.data(from: url)
        return try JSONDecoder().decode(VersionManifest.self, from: data)
    }

    static func fetchVersionDetail(_ entry: VersionManifest.Entry) async throws -> VersionDetail {
        let (data, _) = try await URLSession.shared.data(from: try url(entry.url))
        return try JSONDecoder().decode(VersionDetail.self, from: data)
    }

    static func fetchAssetIndex(url urlString: String, sha1 expectedSha1: String?) async throws -> AssetIndexFile {
        let destination = Paths.ensure(Paths.sub("assets", "indexes")).appendingPathComponent("index-\(expectedSha1 ?? "custom").json")
        _ = try await Downloader.shared.download(url: try MojangAPI.url(urlString), to: destination)
        if let expectedSha1 {
            try checkSHA1(of: destination, expected: expectedSha1)
        }
        let data = try Data(contentsOf: destination)
        return try JSONDecoder().decode(AssetIndexFile.self, from: data)
    }

    static func assetURL(hash: String) -> URL {
        URL(string: "https://resources.download.minecraft.net/\(hash.prefix(2))/\(hash)")!
    }

    static func sha1Hex(of data: Data) -> String {
        Insecure.SHA1.hash(data: data).map { String(format: "%02x", $0) }.joined()
    }

    static func checkSHA1(of file: URL, expected: String) throws {
        let data = try Data(contentsOf: file)
        let actual = sha1Hex(of: data)
        guard actual.lowercased() == expected.lowercased() else {
            throw LauncherError.message("SHA-1 não bate para \(file.lastPathComponent) (esperado \(expected), veio \(actual))")
        }
    }

    static func url(_ string: String) throws -> URL {
        guard let url = URL(string: string) else { throw LauncherError.message("URL inválida: \(string)") }
        return url
    }

    // MARK: Modrinth (same public API the Android Java area uses)

    static func searchModrinth(query: String, projectType: String?) async throws -> [ModrinthHit] {
        var components = URLComponents(string: "https://api.modrinth.com/v2/search")!
        var items = [
            URLQueryItem(name: "query", value: query),
            URLQueryItem(name: "limit", value: "24"),
            URLQueryItem(name: "index", value: "downloads"),
        ]
        if let projectType {
            items.append(URLQueryItem(name: "facets", value: "[[\"project_type:\(projectType)\"]]"))
        }
        components.queryItems = items
        var request = URLRequest(url: components.url!)
        request.setValue(userAgent, forHTTPHeaderField: "User-Agent")
        let (data, response) = try await URLSession.shared.data(for: request)
        let status = (response as? HTTPURLResponse)?.statusCode ?? 0
        guard (200...299).contains(status) else { throw LauncherError.message("Modrinth respondeu HTTP \(status)") }
        return try JSONDecoder().decode(ModrinthSearch.self, from: data).hits
    }

    static func projectVersions(projectId: String, gameVersion: String?, loader: String?) async throws -> [ModrinthVersion] {
        var components = URLComponents(string: "https://api.modrinth.com/v2/project/\(projectId)/version")!
        var items: [URLQueryItem] = []
        if let gameVersion {
            items.append(URLQueryItem(name: "game_versions", value: "[\"\(gameVersion)\"]"))
        }
        if let loader {
            items.append(URLQueryItem(name: "loaders", value: "[\"\(loader)\"]"))
        }
        components.queryItems = items
        var request = URLRequest(url: components.url!)
        request.setValue(userAgent, forHTTPHeaderField: "User-Agent")
        let (data, response) = try await URLSession.shared.data(for: request)
        let status = (response as? HTTPURLResponse)?.statusCode ?? 0
        guard (200...299).contains(status) else { throw LauncherError.message("Modrinth respondeu HTTP \(status)") }
        return try JSONDecoder().decode([ModrinthVersion].self, from: data)
    }
}

// MARK: - Preparing a game area (downloads the Mojang files, like Android's preparation)

enum PrepareService {
    struct Progress {
        var stage: String
        var fraction: Double // 0...1 within the whole preparation
    }

    static func prepare(into gameDir: URL, manifestEntry entry: VersionManifest.Entry, onProgress: @escaping (Progress) -> Void) async throws {
        Paths.ensure(gameDir)
        Paths.ensure(gameDir.appendingPathComponent("assets/objects", isDirectory: true))
        Paths.appendLog("Preparando \(entry.id) em \(gameDir.path)")

        onProgress(Progress(stage: "Lendo a versão \(entry.id)…", fraction: 0.02))
        let detail = try await MojangAPI.fetchVersionDetail(entry)

        // Save the version JSON next to the game, for later launch-command building.
        if let entryURL = URL(string: entry.url),
           let (data, _) = try? await URLSession.shared.data(from: entryURL) {
            try? data.write(to: gameDir.appendingPathComponent("version.json"))
        }

        guard let client = detail.downloads?.client else {
            throw LauncherError.message("A versão \(entry.id) não traz o cliente do jogo")
        }
        let jarURL = gameDir.appendingPathComponent("minecraft.jar")
        if FileManager.default.fileExists(atPath: jarURL.path) {
            do { try MojangAPI.checkSHA1(of: jarURL, expected: client.sha1) }
            catch {
                Paths.appendLog("Baixando o cliente…")
                _ = try await Downloader.shared.download(url: try MojangAPI.url(client.url), to: jarURL) { fraction in
                    onProgress(Progress(stage: "Baixando o cliente do jogo…", fraction: 0.02 + fraction * 0.13))
                }
                try MojangAPI.checkSHA1(of: jarURL, expected: client.sha1)
            }
        } else {
            Paths.appendLog("Baixando o cliente…")
            _ = try await Downloader.shared.download(url: try MojangAPI.url(client.url), to: jarURL) { fraction in
                onProgress(Progress(stage: "Baixando o cliente do jogo…", fraction: 0.02 + fraction * 0.13))
            }
            try MojangAPI.checkSHA1(of: jarURL, expected: client.sha1)
        }

        guard let assetIndex = detail.assetIndex else {
            throw LauncherError.message("A versão \(entry.id) não informa os assets")
        }
        onProgress(Progress(stage: "Lendo o índice de assets…", fraction: 0.16))
        let index = try await MojangAPI.fetchAssetIndex(url: assetIndex.url, sha1: assetIndex.sha1)
        let hashes = Array(index.objects.values)
        let total = max(hashes.count, 1)
        Paths.appendLog("Baixando \(total) arquivos de assets/sonidos…")

        for (offset, object) in hashes.enumerated() {
            let objectDir = gameDir.appendingPathComponent("assets/objects/\(object.hash.prefix(2))", isDirectory: true)
            Paths.ensure(objectDir)
            let destination = objectDir.appendingPathComponent(object.hash)
            let needsDownload: Bool
            if FileManager.default.fileExists(atPath: destination.path),
               let size = try? FileManager.default.attributesOfItem(atPath: destination.path)[.size] as? Int,
               size == object.size {
                needsDownload = false
            } else {
                needsDownload = true
            }
            if needsDownload {
                _ = try await Downloader.shared.download(url: MojangAPI.assetURL(hash: object.hash), to: destination)
            }
            if offset % 40 == 0 || offset == hashes.count - 1 {
                let fraction = 0.16 + 0.82 * (Double(offset + 1) / Double(total))
                onProgress(Progress(stage: "Assets \(offset + 1) de \(total)…", fraction: fraction))
            }
        }

        let info = PreparedInfo(versionId: entry.id, preparedAt: Date(), clientSha1: client.sha1)
        if let data = try? JSONEncoder().encode(info) {
            try? data.write(to: gameDir.appendingPathComponent(".pojarush-prepared.json"))
        }
        onProgress(Progress(stage: "Pronto", fraction: 1))
        Paths.appendLog("Preparação de \(entry.id) concluída")
    }

    static func prepareRust(versionId: String, onProgress: @escaping (Progress) -> Void) async throws {
        let manifest = try await MojangAPI.fetchManifest()
        guard let entry = manifest.versions.first(where: { $0.id == versionId }) else {
            throw LauncherError.message("Versão \(versionId) não está no manifesto da Mojang")
        }
        try await prepareRustReal(entry: entry, onProgress: onProgress)
    }

    /// The real Horizon preparation, mirroring Android's HorizonManager:
    /// downloads the pinned Mojang files into the staging folder
    /// (official-launcher layout), then assembles the engine's prepared
    /// resources with horizon-prepare's Java-free `assemble` (published
    /// facts tables + the player's own client jar/assets) and copies the
    /// sounds. The engine refuses to start without this tree.
    private static func prepareRustReal(entry: VersionManifest.Entry, onProgress: @escaping (Progress) -> Void) async throws {
        guard HorizonBridge.available else {
            throw LauncherError.message("O motor Horizon (iOS) não está embutido nesta build — sem ele não há como montar os recursos do jogo.")
        }
        let versionId = entry.id
        // Only 26.4.1 has published horizon-facts data and engine support
        // on iOS today. Fail fast with a clear message instead of
        // downloading the whole staging tree and dying on a 404.
        guard versionId == "26.4.1" else {
            throw LauncherError.message("Os dados de preparação do Horizon para a \(versionId) ainda não foram publicados — o motor iOS embutido cobre a 26.4.1. Troque para a 26.4.1 na tela Jogar.")
        }
        let staging = Paths.stagingDirPath()
        let versionDir = staging.appendingPathComponent("versions/\(versionId)", isDirectory: true)
        let indexesDir = staging.appendingPathComponent("assets/indexes", isDirectory: true)
        Paths.ensure(versionDir)
        Paths.ensure(indexesDir)
        Paths.ensure(Paths.resourcesDirPath(versionId: versionId).deletingLastPathComponent())
        Paths.appendLog("Preparando o Minecraft \(versionId) (Horizon) em \(staging.path)")

        onProgress(Progress(stage: "Lendo a versão \(versionId)…", fraction: 0.02))
        let detail = try await MojangAPI.fetchVersionDetail(entry)

        // The pinned version JSON (from the manifest entry's piston-meta
        // package URL), kept in the staging layout the sounds step reads.
        if let entryURL = URL(string: entry.url),
           let (data, _) = try? await URLSession.shared.data(from: entryURL) {
            try? data.write(to: versionDir.appendingPathComponent("\(versionId).json"))
        }

        guard let client = detail.downloads?.client else {
            throw LauncherError.message("A versão \(versionId) não traz o cliente do jogo")
        }
        let jarURL = versionDir.appendingPathComponent("\(versionId).jar")
        let jarOK = FileManager.default.fileExists(atPath: jarURL.path)
            && (try? MojangAPI.checkSHA1(of: jarURL, expected: client.sha1)) != nil
        if !jarOK {
            Paths.appendLog("Baixando o cliente…")
            _ = try await Downloader.shared.download(url: try MojangAPI.url(client.url), to: jarURL) { fraction in
                onProgress(Progress(stage: "Baixando o cliente do jogo…", fraction: 0.02 + fraction * 0.1))
            }
            try MojangAPI.checkSHA1(of: jarURL, expected: client.sha1)
        }

        guard let assetIndex = detail.assetIndex else {
            throw LauncherError.message("A versão \(versionId) não informa os assets")
        }
        onProgress(Progress(stage: "Lendo o índice de assets…", fraction: 0.13))
        let indexURL = indexesDir.appendingPathComponent("\(assetIndex.id).json")
        let indexOK = FileManager.default.fileExists(atPath: indexURL.path)
            && (try? MojangAPI.checkSHA1(of: indexURL, expected: assetIndex.sha1)) != nil
        if !indexOK {
            _ = try await Downloader.shared.download(url: try MojangAPI.url(assetIndex.url), to: indexURL)
            try MojangAPI.checkSHA1(of: indexURL, expected: assetIndex.sha1)
        }
        let indexData = try Data(contentsOf: indexURL)
        let index = try JSONDecoder().decode(AssetIndexFile.self, from: indexData)
        let hashes = Array(index.objects.values)
        let total = max(hashes.count, 1)
        Paths.appendLog("Baixando \(total) arquivos de assets/sons…")

        for (offset, object) in hashes.enumerated() {
            let objectDir = staging.appendingPathComponent("assets/objects/\(object.hash.prefix(2))", isDirectory: true)
            Paths.ensure(objectDir)
            let destination = objectDir.appendingPathComponent(object.hash)
            let needsDownload: Bool
            if FileManager.default.fileExists(atPath: destination.path),
               let size = try? FileManager.default.attributesOfItem(atPath: destination.path)[.size] as? Int,
               size == object.size {
                needsDownload = false
            } else {
                needsDownload = true
            }
            if needsDownload {
                _ = try await Downloader.shared.download(url: MojangAPI.assetURL(hash: object.hash), to: destination)
            }
            if offset % 40 == 0 || offset == hashes.count - 1 {
                let fraction = 0.15 + 0.4 * (Double(offset + 1) / Double(total))
                onProgress(Progress(stage: "Assets \(offset + 1) de \(total)…", fraction: fraction))
            }
        }

        // The published facts tables for this version: computed once per
        // engine version (horizon-prepare pack-facts) and hosted on the
        // `horizon-facts` GitHub Release. horizon-prepare verifies the
        // archive (and the pinned client jar) internally during assemble.
        let factsURL = Paths.factsZipPath(versionId: versionId)
        if !FileManager.default.fileExists(atPath: factsURL.path) {
            onProgress(Progress(stage: "Baixando os dados de preparação…", fraction: 0.57))
            let remote = "https://github.com/Miguelwelli/Vr/releases/download/horizon-facts/horizon-facts-\(versionId).zip"
            do {
                _ = try await Downloader.shared.download(url: try MojangAPI.url(remote), to: factsURL)
            } catch {
                if error.localizedDescription.contains("(HTTP 404)") {
                    throw LauncherError.message("Os dados de preparação do Horizon \(versionId) ainda não foram publicados (404). O motor iOS atual cobre a 26.4.1.")
                }
                throw LauncherError.message("Não consegui baixar os dados de preparação do Horizon \(versionId) (\(error.localizedDescription)). Os arquivos do Minecraft foram baixados; tente de novo quando houver rede.")
            }
        }

        onProgress(Progress(stage: "Montando os recursos do jogo…", fraction: 0.62))
        let outputDir = Paths.resourcesDirPath(versionId: versionId)
        let assembled = await Task.detached(priority: .userInitiated) { () -> Bool in
            HorizonBridge.prepareAssemble(
                factsZip: factsURL, clientJar: jarURL, assetIndex: indexURL,
                outputDir: outputDir,
                onLog: { line in Paths.appendLog(line) },
                onProgress: { fraction in
                    DispatchQueue.main.async {
                        onProgress(Progress(stage: "Montando os recursos do jogo…",
                                            fraction: 0.62 + min(max(fraction, 0), 1) * 0.26))
                    }
                })
        }.value
        guard assembled else {
            throw LauncherError.message("A montagem dos recursos do Horizon falhou; veja o registro em Arquivos → logs.")
        }

        installResearchLock(versionId: versionId)

        onProgress(Progress(stage: "Copiando os sons…", fraction: 0.9))
        let soundsOK = await Task.detached(priority: .userInitiated) { () -> Bool in
            HorizonBridge.prepareSounds(
                root: Paths.prepareRootPath(versionId: versionId),
                minecraftDir: staging,
                onLog: { line in Paths.appendLog(line) })
        }.value
        if !soundsOK {
            Paths.appendLog("Aviso: a etapa de sons falhou; o jogo deve abrir em silêncio.")
        }

        guard Paths.isPreparedRustReal(versionId: versionId) else {
            throw LauncherError.message("A preparação terminou sem os recursos do jogo; veja o registro em logs.")
        }
        onProgress(Progress(stage: "Pronto", fraction: 1))
        Paths.appendLog("Preparação do Horizon \(versionId) concluída")
    }

    /// Installs the engine-pinned research-lock.json at the prepare root,
    /// where horizon-prepare's lock-reading steps (sounds) look for it. The
    /// facts archive carries only computed tables, never the lock, and
    /// older builds never installed it — so the sounds step always failed
    /// with "research-lock.json: No such file or directory".
    private static func installResearchLock(versionId: String) {
        let destination = Paths.prepareRootPath(versionId: versionId)
            .appendingPathComponent("research-lock.json")
        guard let lockURL = Bundle.main.url(forResource: "research-lock", withExtension: "json"),
              let lockData = try? Data(contentsOf: lockURL) else {
            Paths.appendLog("Aviso: o research-lock.json do motor não está no bundle do app; a etapa de sons pode falhar.")
            return
        }
        if (try? Data(contentsOf: destination)) != lockData {
            try? lockData.write(to: destination, options: .atomic)
        }
    }

    /// Repairs a preparation made by a build whose sounds step failed:
    /// installs the lock and copies the sounds from the staging tree.
    /// Runs only when the prepared resources lack minecraft/sounds.json.
    static func repairSoundsIfNeeded(versionId: String) async {
        guard versionId == "26.4.1", HorizonBridge.available else { return }
        let sounds = Paths.resourcesDirPath(versionId: versionId)
            .appendingPathComponent("minecraft/sounds.json")
        guard !FileManager.default.fileExists(atPath: sounds.path) else { return }
        Paths.appendLog("Reparando os sons da preparação \(versionId)…")
        installResearchLock(versionId: versionId)
        _ = await Task.detached(priority: .userInitiated) { () -> Bool in
            HorizonBridge.prepareSounds(
                root: Paths.prepareRootPath(versionId: versionId),
                minecraftDir: Paths.stagingDirPath(),
                onLog: { line in Paths.appendLog(line) })
        }.value
    }

    static func prepareJava(versionId: String, onProgress: @escaping (Progress) -> Void) async throws {
        let manifest = try await MojangAPI.fetchManifest()
        guard let entry = manifest.versions.first(where: { $0.id == versionId }) else {
            throw LauncherError.message("Versão \(versionId) não está no manifesto da Mojang")
        }
        try await prepare(into: Paths.javaVersionDir(versionId), manifestEntry: entry, onProgress: onProgress)
    }
}
