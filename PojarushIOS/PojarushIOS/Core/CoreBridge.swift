import Foundation
#if canImport(PojarushCore)
import PojarushCore
#endif
#if canImport(CommonCrypto)
import CommonCrypto
#endif

// Bridge to the Rust core (PojarushCore.xcframework, built by
// Scripts/build-core.sh). Every call has a pure-Swift fallback so the very
// same source also builds without the XCFramework (e.g. a first Xcode open
// before running the script); the shipped IPA always links the Rust core.
enum CoreBridge {
    static var version: String {
        #if canImport(PojarushCore)
        if let ptr = pojarush_version() {
            let value = String(cString: ptr)
            pojarush_free_string(ptr)
            return value
        }
        #endif
        return "1.0.0"
    }

    // Mojang offline UUID: MD5("OfflinePlayer:<name>") as UUIDv3.
    static func offlineUUID(name: String) -> String {
        #if canImport(PojarushCore)
        let fromCore: String? = name.withCString { ptr in
            guard let result = pojarush_offline_uuid(ptr) else { return nil }
            let value = String(cString: result)
            pojarush_free_string(result)
            return value
        }
        if let fromCore { return fromCore }
        #endif
        return fallbackOfflineUUID(name: name)
    }

    // Returns a problem message, or nil when the layout JSON is acceptable.
    static func controlsError(json: String) -> String? {
        #if canImport(PojarushCore)
        let fromCore: String? = json.withCString { ptr in
            guard let result = pojarush_controls_error(ptr) else { return nil }
            let value = String(cString: result)
            pojarush_free_string(result)
            return value
        }
        if let fromCore { return fromCore }
        return nil // structurally checked by the Swift-side decode in the editor
        #endif
        return nil
    }

    // MARK: - Fallback (CommonCrypto MD5), used only without the Rust core

    static func fallbackOfflineUUID(name: String) -> String {
        let input = "OfflinePlayer:\(name)"
        var digest = [UInt8](repeating: 0, count: 16)
        #if canImport(CommonCrypto)
        if let data = input.data(using: .utf8) {
            data.withUnsafeBytes { raw in
                guard let base = raw.baseAddress else { return }
                let ptr = base.assumingMemoryBound(to: UInt8.self)
                CC_MD5(ptr, CC_LONG(data.count), &digest)
            }
        }
        #endif
        digest[6] = (digest[6] & 0x0f) | 0x30
        digest[8] = (digest[8] & 0x3f) | 0x80
        let hex = digest.map { String(format: "%02x", $0) }.joined()
        return "\(hex.prefix(8))-\(hex.dropFirst(8).prefix(4))-\(hex.dropFirst(12).prefix(4))-\(hex.dropFirst(16).prefix(4))-\(hex.dropFirst(20))"
    }
}

// Whether the native game engines are embedded in this build.
// The Android build packs libhorizon_android.so (Rust game) and the Java
// bridge libraries; the iOS build looks for the same engines as frameworks.
enum EngineStore {
    static var horizonFrameworkName = "HorizonIOS"
    static var javaRuntimeName = "JavaRuntimeIOS"

    static var horizonAvailable: Bool {
        Bundle.main.url(forResource: horizonFrameworkName, withExtension: "framework", subdirectory: "Frameworks") != nil
            || Bundle.main.url(forResource: horizonFrameworkName, withExtension: "framework") != nil
    }

    static var javaRuntimeAvailable: Bool {
        Bundle.main.url(forResource: javaRuntimeName, withExtension: "framework", subdirectory: "Frameworks") != nil
            || Bundle.main.url(forResource: javaRuntimeName, withExtension: "framework") != nil
    }
}
