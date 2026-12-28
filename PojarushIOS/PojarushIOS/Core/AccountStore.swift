import Foundation

#if canImport(Security)
import Security
#endif

// Accounts: Microsoft (device-code flow, the iOS-appropriate variant of the
// Android app's desktop OAuth), Ely.by and offline names.
// Profiles (including tokens) are kept in the Keychain; a protected file in
// Documents/Pojarush_Test3 is the fallback where the Keychain is unavailable.
final class AccountStore: ObservableObject {
    @Published private(set) var profiles: [Profile] = []
    @Published private(set) var active: Profile?
    @Published var busyMessage: String?

    private let keychainAccount = "pojarush.profiles.v1"

    init() {
        load()
    }

    // MARK: - CRUD

    func save(_ profile: Profile) {
        var list = profiles
        if let index = list.firstIndex(where: { $0.key == profile.key }) {
            list[index] = profile
        } else {
            list.append(profile)
        }
        profiles = list
        active = profile
        persist()
    }

    func select(_ profile: Profile) {
        active = profile
        persist()
    }

    func remove(_ profile: Profile) {
        profiles.removeAll { $0.key == profile.key }
        if active?.key == profile.key { active = profiles.first }
        persist()
    }

    // MARK: - Persistence (Keychain, then protected file)

    private func persist() {
        guard let data = try? JSONEncoder().encode(profiles) else { return }
        if !keychainSave(data) {
            let url = Paths.root.appendingPathComponent(".accounts.json")
            try? data.write(to: url, options: [.completeFileProtection])
        }
    }

    private func load() {
        if let data = keychainLoad(),
           let list = try? JSONDecoder().decode([Profile].self, from: data) {
            profiles = list
            active = list.first
            return
        }
        let url = Paths.root.appendingPathComponent(".accounts.json")
        if let data = try? Data(contentsOf: url),
           let list = try? JSONDecoder().decode([Profile].self, from: data) {
            profiles = list
            active = list.first
        }
    }

    private func keychainSave(_ data: Data) -> Bool {
        #if canImport(Security)
        let base: [String: Any] = [
            kSecClass as String: kSecClassGenericPassword,
            kSecAttrService as String: "com.wanderstest3.pojarush",
            kSecAttrAccount as String: keychainAccount,
        ]
        var query = base
        query[kSecValueData as String] = data
        var addResult: CFTypeRef?
        let addStatus = SecItemAdd(query as CFDictionary, &addResult)
        if addStatus == errSecSuccess { return true }
        if addStatus == errSecDuplicateItem {
            // Delete + add instead of SecItemUpdate: the update call's result
            // parameter changed shape in newer SDKs; delete/add is stable.
            _ = SecItemDelete(base as CFDictionary)
            var retryResult: CFTypeRef?
            return SecItemAdd(query as CFDictionary, &retryResult) == errSecSuccess
        }
        #endif
        return false
    }

    private func keychainLoad() -> Data? {
        #if canImport(Security)
        let query: [String: Any] = [
            kSecClass as String: kSecClassGenericPassword,
            kSecAttrService as String: "com.wanderstest3.pojarush",
            kSecAttrAccount as String: keychainAccount,
            kSecReturnData as String: true,
            kSecMatchLimit as String: kSecMatchLimitOne,
        ]
        var item: CFTypeRef?
        if SecItemCopyMatching(query as CFDictionary, &item) == errSecSuccess {
            return item as? Data
        }
        #endif
        return nil
    }

    // MARK: - Offline

    static func isValidOfflineName(_ name: String) -> Bool {
        let allowed = CharacterSet.alphanumerics.union(CharacterSet(charactersIn: "_"))
        return (3...16).contains(name.count) && name.unicodeScalars.allSatisfy { allowed.contains($0) }
    }

    func offlineProfile(name: String) throws -> Profile {
        let trimmed = name.trimmingCharacters(in: .whitespacesAndNewlines)
        guard Self.isValidOfflineName(trimmed) else {
            throw LauncherError.message("3 a 16 letras, números ou _")
        }
        return Profile(name: trimmed, uuid: CoreBridge.offlineUUID(name: trimmed))
    }

    // MARK: - Ely.by

    @MainActor
    func elyLogin(username: String, password: String) async throws -> Profile {
        busyMessage = "Entrando na Ely.by…"
        defer { busyMessage = nil }
        let clientToken = UUID().uuidString.replacingOccurrences(of: "-", with: "").lowercased()
        let body: [String: Any] = [
            "username": username.trimmingCharacters(in: .whitespacesAndNewlines),
            "password": password,
            "clientToken": clientToken,
            "requestUser": false,
        ]
        let (status, json) = try await HTTP.postJSON("https://authserver.ely.by/auth/authenticate", body: body)
        guard (200...299).contains(status) else {
            throw LauncherError.message(json["errorMessage"] as? String ?? "Ely.by respondeu HTTP \(status)")
        }
        guard let selected = json["selectedProfile"] as? [String: Any],
              let name = selected["name"] as? String,
              let id = selected["id"] as? String else {
            throw LauncherError.message("Esta conta Ely.by não tem perfil selecionado")
        }
        return Profile(
            name: name,
            uuid: id,
            accessToken: json["accessToken"] as? String ?? "",
            ely: true,
            clientToken: json["clientToken"] as? String ?? clientToken
        )
    }

    // MARK: - Microsoft (device code -> Xbox Live -> Minecraft)

    struct DeviceCodeResponse {
        let deviceCode: String
        let userCode: String
        let verificationUri: String
        let expiresIn: Int
        let interval: Int
    }

    @MainActor
    func microsoftDeviceCode() async throws -> DeviceCodeResponse {
        busyMessage = "Pedindo código à Microsoft…"
        defer { busyMessage = nil }
        let (_, json) = try await HTTP.postForm(
            "https://login.microsoftonline.com/consumers/oauth2/v2.0/devicecode",
            form: ["client_id": "00000000402b5328", "scope": "XboxLive.signin"]
        )
        guard let deviceCode = json["device_code"] as? String,
              let userCode = json["user_code"] as? String,
              let uri = json["verification_uri"] as? String else {
            throw LauncherError.message(json["error_description"] as? String ?? "A Microsoft não respondeu com um código")
        }
        return DeviceCodeResponse(
            deviceCode: deviceCode,
            userCode: userCode,
            verificationUri: uri,
            expiresIn: json["expires_in"] as? Int ?? 900,
            interval: json["interval"] as? Int ?? 5
        )
    }

    @MainActor
    func microsoftPoll(_ code: DeviceCodeResponse, onCodeShown: @escaping () -> Void) async throws -> Profile {
        onCodeShown()
        let deadline = Date().addingTimeInterval(Double(max(code.expiresIn, 60)))
        var wait = max(code.interval, 1)
        while Date() < deadline {
            let (_, json) = try await HTTP.postForm(
                "https://login.microsoftonline.com/consumers/oauth2/v2.0/token",
                form: [
                    "grant_type": "urn:ietf:params:oauth:grant-type:device_code",
                    "client_id": "00000000402b5328",
                    "device_code": code.deviceCode,
                ]
            )
            if let token = json["access_token"] as? String {
                let refresh = json["refresh_token"] as? String ?? ""
                return try await minecraftLogin(msaToken: token, refreshToken: refresh)
            }
            let error = json["error"] as? String ?? ""
            if error == "authorization_pending" {
                busyMessage = "Aguardando você entrar no navegador…"
            } else if error == "slow_down" {
                wait += 5
                busyMessage = "Aguardando você entrar no navegador…"
            } else if error == "expired_token" || error == "authorization_declined" {
                throw LauncherError.message("O código expirou ou foi recusado. Tente de novo.")
            } else if let desc = json["error_description"] as? String, !error.isEmpty {
                throw LauncherError.message(desc)
            }
            try await Task.sleep(nanoseconds: UInt64(wait) * 1_000_000_000)
        }
        throw LauncherError.message("Tempo esgotado esperando o login da Microsoft")
    }

    @MainActor
    private func minecraftLogin(msaToken: String, refreshToken: String) async throws -> Profile {
        busyMessage = "Entrando no Minecraft…"
        defer { busyMessage = nil }

        func xbox(_ ticket: String) async throws -> (String, String) {
            let body: [String: Any] = [
                "Properties": ["AuthMethod": "RPS", "SiteName": "user.auth.xboxlive.com", "RpsTicket": ticket],
                "RelyingParty": "http://auth.xboxlive.com",
                "TokenType": "JWT",
            ]
            let (status, json) = try await HTTP.postJSON("https://user.auth.xboxlive.com/user/authenticate", body: body)
            guard (200...299).contains(status),
                  let token = json["Token"] as? String,
                  let claims = json["DisplayClaims"] as? [String: Any],
                  let xui = claims["xui"] as? [[String: Any]],
                  let uhs = xui.first?["uhs"] as? String else {
                throw LauncherError.message("A Xbox Live recusou o login (HTTP \(status))")
            }
            return (token, uhs)
        }

        let (xblToken, uhs): (String, String)
        do {
            (xblToken, uhs) = try await xbox(msaToken)
        } catch {
            (xblToken, uhs) = try await xbox("d=" + msaToken)
        }

        let xstsBody: [String: Any] = [
            "Properties": ["SandboxId": "RETAIL", "UserTokens": [xblToken]],
            "RelyingParty": "rp://api.minecraftservices.com/",
            "TokenType": "JWT",
        ]
        let (xstsStatus, xsts) = try await HTTP.postJSON("https://xsts.auth.xboxlive.com/xsts/authorize", body: xstsBody)
        guard (200...299).contains(xstsStatus), let xstsToken = xsts["Token"] as? String else {
            if let xerr = xsts["XErr"] as? Int {
                throw LauncherError.message("Xbox Live recusou (XErr \(xerr)). Esta conta da Microsoft pode ser de menor de idade ou não ter Xbox.")
            }
            throw LauncherError.message("A Xbox Live recusou (HTTP \(xstsStatus))")
        }

        let (_, mc) = try await HTTP.postJSON(
            "https://api.minecraftservices.com/authentication/login_with_xbox",
            body: ["identityToken": "XBL3.0 x=\(uhs);\(xstsToken)"]
        )
        guard let token = mc["access_token"] as? String else {
            throw LauncherError.message("O Minecraft recusou o login")
        }

        let (_, entitlements) = try await HTTP.getJSON("https://api.minecraftservices.com/entitlements/mcstore", token: token)
        let items = entitlements["items"] as? [Any] ?? []
        guard !items.isEmpty else {
            throw LauncherError.message("Esta conta Microsoft não tem o Minecraft: Java Edition")
        }

        let (_, profile) = try await HTTP.getJSON("https://api.minecraftservices.com/minecraft/profile", token: token)
        guard let name = profile["name"] as? String, let id = profile["id"] as? String else {
            throw LauncherError.message("O Minecraft não devolveu o perfil")
        }
        return Profile(
            name: name,
            microsoft: true,
            uuid: id,
            accessToken: token,
            refreshToken: refreshToken,
            expiresAt: Date().timeIntervalSince1970 + Double(mc["expires_in"] as? Int ?? 86400),
            xuid: uhs
        )
    }

    // Refreshes a Microsoft profile's access token when it is about to expire.
    @MainActor
    func refreshed(_ profile: Profile) async -> Profile {
        guard profile.microsoft, profile.isExpired, !profile.refreshToken.isEmpty else { return profile }
        do {
            let (_, json) = try await HTTP.postForm(
                "https://login.microsoftonline.com/consumers/oauth2/v2.0/token",
                form: [
                    "grant_type": "refresh_token",
                    "client_id": "00000000402b5328",
                    "refresh_token": profile.refreshToken,
                    "scope": "XboxLive.signin",
                ]
            )
            let updated = try await minecraftLogin(
                msaToken: json["access_token"] as? String ?? "",
                refreshToken: json["refresh_token"] as? String ?? profile.refreshToken
            )
            save(updated)
            return updated
        } catch {
            Paths.appendLog("Não consegui renovar a sessão Microsoft: \(error.localizedDescription)")
            return profile
        }
    }
}

// MARK: - Tiny HTTP helpers (JSONSerialization-based, like the Android app's org.json)

enum HTTP {
    static func postForm(_ url: String, form: [String: String]) async throws -> (Int, [String: Any]) {
        var components = URLComponents()
        components.queryItems = form.map { URLQueryItem(name: $0.key, value: $0.value) }
        let body = (components.percentEncodedQuery ?? "").data(using: .utf8) ?? Data()
        var request = URLRequest(url: try urlObject(url))
        request.httpMethod = "POST"
        request.setValue("application/x-www-form-urlencoded", forHTTPHeaderField: "Content-Type")
        request.httpBody = body
        return try await run(request)
    }

    static func postJSON(_ url: String, body: [String: Any], token: String? = nil) async throws -> (Int, [String: Any]) {
        var request = URLRequest(url: try urlObject(url))
        request.httpMethod = "POST"
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")
        request.setValue("application/json", forHTTPHeaderField: "Accept")
        if let token, !token.isEmpty { request.setValue("Bearer \(token)", forHTTPHeaderField: "Authorization") }
        request.httpBody = try JSONSerialization.data(withJSONObject: body)
        return try await run(request)
    }

    static func getJSON(_ url: String, token: String? = nil) async throws -> (Int, [String: Any]) {
        var request = URLRequest(url: try urlObject(url))
        request.setValue("application/json", forHTTPHeaderField: "Accept")
        if let token, !token.isEmpty { request.setValue("Bearer \(token)", forHTTPHeaderField: "Authorization") }
        return try await run(request)
    }

    private static func urlObject(_ string: String) throws -> URL {
        guard let url = URL(string: string) else { throw LauncherError.message("URL inválida: \(string)") }
        return url
    }

    private static func run(_ request: URLRequest) async throws -> (Int, [String: Any]) {
        let (data, response) = try await URLSession.shared.data(for: request)
        let status = (response as? HTTPURLResponse)?.statusCode ?? 0
        var json: [String: Any] = [:]
        if !data.isEmpty,
           let object = try? JSONSerialization.jsonObject(with: data),
           let dict = object as? [String: Any] {
            json = dict
        }
        if json.isEmpty, let text = String(data: data, encoding: .utf8), !text.isEmpty {
            json = ["error": String(text.prefix(300))]
        }
        return (status, json)
    }
}
