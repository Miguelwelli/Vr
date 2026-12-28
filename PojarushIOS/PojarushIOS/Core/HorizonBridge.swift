import Foundation
#if canImport(PojarushHorizon)
import PojarushHorizon
#endif

// Bridge to the Horizon engine (PojarushHorizon.xcframework, built by
// Scripts/build-horizon.sh). This is the iOS twin of Android's
// HorizonBridge JNI surface: same commands, same input queue semantics.
// Every call is a safe no-op when the framework is absent (e.g. a first
// Xcode open before building it); `available` mirrors the engine's own
// answer (false for the stub build).
enum HorizonBridge {
    static var available: Bool {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_available()
        #else
        return false
        #endif
    }

    /// Starts the game on a worker thread. Returns 0 started, 1 already
    /// started this process, -1 unavailable/bad arguments.
    static func start(gameDir: URL, homeDir: URL, args: [String], exitFile: URL,
                      logsRoot: URL, cacheDir: URL, modsDir: URL, modDataDir: URL,
                      graphicsAPI: String, refreshRate: Double) -> Int32 {
        #if canImport(PojarushHorizon)
        let joined = args.joined(separator: "\u{1f}")
        return pojarush_horizon_start(gameDir.path, homeDir.path, joined, exitFile.path,
                                      logsRoot.path, cacheDir.path, modsDir.path,
                                      modDataDir.path, graphicsAPI, refreshRate)
        #else
        return -1
        #endif
    }

    static var exited: Bool {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_exited()
        #else
        return false
        #endif
    }

    static var exitCode: Int32 {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_exit_code()
        #else
        return 0
        #endif
    }

    static var isReady: Bool {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_is_ready()
        #else
        return false
        #endif
    }

    static var isCaptured: Bool {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_is_captured()
        #else
        return false
        #endif
    }

    static var isTyping: Bool {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_is_typing()
        #else
        return false
        #endif
    }

    static var fieldBottom: Float {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_field_bottom()
        #else
        return 0
        #endif
    }

    static func command(_ line: String) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_command(line)
        #endif
    }

    static func look(dx: Float, dy: Float) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_look(dx, dy)
        #endif
    }

    static func wheel(lines: Float) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_wheel(lines)
        #endif
    }

    static func cursor(x: Float, y: Float) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_cursor(x, y)
        #endif
    }

    static func button(_ button: Int32, down: Bool) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_button(button, down)
        #endif
    }

    static func setScale(x: Float, y: Float) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_set_scale(x, y)
        #endif
    }

    static func hotbarSlot(x: Float, y: Float) -> Int32 {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_hotbar_slot(x, y)
        #else
        return -1
        #endif
    }

    static func setBackground(_ background: Bool) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_set_background(background)
        #endif
    }

    static func quit() {
        #if canImport(PojarushHorizon)
        pojarush_horizon_quit()
        #endif
    }

    static func hudDragStart(x: Float, y: Float) -> Bool {
        #if canImport(PojarushHorizon)
        return pojarush_horizon_hud_drag_start(x, y)
        #else
        return false
        #endif
    }

    static func hudDragMove(x: Float, y: Float, done: Bool) {
        #if canImport(PojarushHorizon)
        pojarush_horizon_hud_drag_move(x, y, done)
        #endif
    }

    // MARK: - horizon-prepare (Java-free resource assembly)

    /// Assembles prepared resources from the facts archive + the player's
    /// pinned client jar and asset store. Synchronous: call from a detached
    /// task. Returns true on success.
    static func prepareAssemble(factsZip: URL, clientJar: URL, assetIndex: URL,
                                outputDir: URL,
                                onLog: @escaping (String) -> Void,
                                onProgress: @escaping (Double) -> Void) -> Bool {
        #if canImport(PojarushHorizon)
        let box = CallbackBox(onLog: onLog, onProgress: onProgress)
        let result = withExtendedLifetime(box) {
            pojarush_prepare_assemble(factsZip.path, clientJar.path, assetIndex.path, nil,
                                      outputDir.path,
                                      Unmanaged.passUnretained(box).toOpaque(),
                                      horizonLogThunk, horizonProgressThunk)
        }
        return result == 0
        #else
        onLog("error: motor Horizon não embutido nesta build")
        return false
        #endif
    }

    /// Copies the version's sounds into the prepared resources.
    /// Synchronous: call from a detached task.
    static func prepareSounds(root: URL, minecraftDir: URL,
                              onLog: @escaping (String) -> Void) -> Bool {
        #if canImport(PojarushHorizon)
        let box = CallbackBox(onLog: onLog, onProgress: { _ in })
        let result = withExtendedLifetime(box) {
            pojarush_prepare_sounds(root.path, minecraftDir.path,
                                    Unmanaged.passUnretained(box).toOpaque(),
                                    horizonLogThunk)
        }
        return result == 0
        #else
        onLog("error: motor Horizon não embutido nesta build")
        return false
        #endif
    }
}

private final class CallbackBox {
    let onLog: (String) -> Void
    let onProgress: (Double) -> Void

    init(onLog: @escaping (String) -> Void, onProgress: @escaping (Double) -> Void) {
        self.onLog = onLog
        self.onProgress = onProgress
    }
}

#if canImport(PojarushHorizon)
private func horizonLogThunk(_ ctx: UnsafeMutableRawPointer?, _ line: UnsafePointer<CChar>?) {
    guard let ctx, let line else { return }
    let box = Unmanaged<CallbackBox>.fromOpaque(ctx).takeUnretainedValue()
    box.onLog(String(cString: line))
}

private func horizonProgressThunk(_ ctx: UnsafeMutableRawPointer?, _ fraction: Double) {
    guard let ctx else { return }
    let box = Unmanaged<CallbackBox>.fromOpaque(ctx).takeUnretainedValue()
    box.onProgress(fraction)
}
#endif
