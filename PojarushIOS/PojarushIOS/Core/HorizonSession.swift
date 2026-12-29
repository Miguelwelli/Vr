import Foundation
import SwiftUI
import UIKit

// A transparent window floating above everything (including the engine's
// own winit window) that only intercepts touches on the overlay controls:
// empty areas fall through to the game surface below.
final class PassthroughWindow: UIWindow {
    override func hitTest(_ point: CGPoint, with event: UIEvent?) -> UIView? {
        let hit = super.hitTest(point, with: event)
        if hit === rootViewController?.view {
            return nil
        }
        return hit
    }
}

// Owns the one-shot iOS engine session: starts Horizon on its worker
// thread, installs the touch overlay in a window above the game's winit
// window, polls ready/exited, and on exit hides the engine window and
// brings the launcher back to the front (the engine cannot be restarted
// in this process — winit allows a single event loop — so a new game
// session needs an app relaunch, exactly like Android's per-process game).
final class HorizonSession: ObservableObject {
    static let shared = HorizonSession()

    enum Phase: Equatable {
        case idle
        case starting
        case running
        case exited(Int32)
        case failed(String)
    }

    @Published private(set) var phase: Phase = .idle
    @Published private(set) var ready = false
    @Published private(set) var exitReason: String?

    private var overlayWindow: PassthroughWindow?
    private var launcherWindow: UIWindow?
    private var pollTimer: Timer?
    private var exitFileURL: URL?
    private var observingBackground = false
    private(set) var startedOnce = false

    private init() {}

    struct StartRequest {
        var gameDir: URL
        var homeDir: URL
        var args: [String]
        var exitFile: URL
        var logsRoot: URL
        var cacheDir: URL
        var modsDir: URL
        var modDataDir: URL
        var graphicsAPI: String
        var refreshRate: Double
    }

    func start(_ request: StartRequest, overlay: AnyView) {
        guard !startedOnce else {
            phase = .failed("O motor já rodou nesta sessão do app. Feche e reabra o Pojarush para jogar de novo.")
            return
        }
        startedOnce = true
        exitFileURL = request.exitFile
        exitReason = nil
        launcherWindow = UIApplication.shared.windows.first { $0.isKeyWindow }
        installOverlay(overlay)
        observeBackground()
        phase = .starting
        ready = false
        Paths.appendLog("Iniciando o motor Horizon (iOS)…")
        let rc = HorizonBridge.start(
            gameDir: request.gameDir, homeDir: request.homeDir, args: request.args,
            exitFile: request.exitFile, logsRoot: request.logsRoot,
            cacheDir: request.cacheDir, modsDir: request.modsDir,
            modDataDir: request.modDataDir, graphicsAPI: request.graphicsAPI,
            refreshRate: request.refreshRate)
        if rc != 0 {
            phase = .failed(rc == 1
                ? "O motor já rodou nesta sessão do app. Feche e reabra o Pojarush para jogar de novo."
                : "O motor Horizon não está disponível nesta build.")
            removeOverlay()
            Paths.appendLog("Motor Horizon recusou iniciar (rc=\(rc))")
            return
        }
        startPolling()
    }

    /// Asks the game to save and end; the poll loop notices the exit and
    /// restores the launcher.
    func stop() {
        Paths.appendLog("Encerrando o jogo pelo overlay…")
        HorizonBridge.quit()
    }

    private func installOverlay(_ view: AnyView) {
        let window = PassthroughWindow(frame: UIScreen.main.bounds)
        window.windowLevel = UIWindow.Level(rawValue: UIWindow.Level.alert.rawValue + 1)
        let hosting = UIHostingController(rootView: view)
        hosting.view.backgroundColor = .clear
        window.rootViewController = hosting
        window.isHidden = false
        overlayWindow = window
    }

    private func removeOverlay() {
        overlayWindow?.isHidden = true
        overlayWindow = nil
    }

    private func observeBackground() {
        guard !observingBackground else { return }
        observingBackground = true
        NotificationCenter.default.addObserver(
            forName: UIApplication.didEnterBackgroundNotification, object: nil, queue: .main
        ) { _ in
            HorizonBridge.setBackground(true)
        }
        NotificationCenter.default.addObserver(
            forName: UIApplication.willEnterForegroundNotification, object: nil, queue: .main
        ) { _ in
            HorizonBridge.setBackground(false)
        }
    }

    private func startPolling() {
        pollTimer?.invalidate()
        pollTimer = Timer.scheduledTimer(withTimeInterval: 0.2, repeats: true) { [weak self] _ in
            guard let self else { return }
            Task { @MainActor in self.poll() }
        }
    }

    private func poll() {
        if HorizonBridge.exited {
            finish()
            return
        }
        if !ready && HorizonBridge.isReady {
            ready = true
            if phase == .starting { phase = .running }
            Paths.appendLog("Motor Horizon pronto (mundo carregado)")
        }
    }

    private func finish() {
        pollTimer?.invalidate()
        pollTimer = nil
        let code = HorizonBridge.exitCode
        if let dir = exitFileURL?.deletingLastPathComponent() {
            var parts: [String] = []
            let reasonURL = dir.appendingPathComponent("exit-reason")
            if let reason = (try? String(contentsOf: reasonURL, encoding: .utf8))?
                .trimmingCharacters(in: .whitespacesAndNewlines), !reason.isEmpty {
                parts.append(reason)
            }
            // Engine panics land here (bridge panic hook): show the tail so
            // a crash is diagnosable from the launcher error screen.
            let crashURL = dir.appendingPathComponent("crash.log")
            if let crash = try? String(contentsOf: crashURL, encoding: .utf8) {
                let tail = crash.components(separatedBy: "\n").suffix(14)
                    .joined(separator: "\n")
                    .trimmingCharacters(in: .whitespacesAndNewlines)
                if !tail.isEmpty { parts.append(tail) }
            }
            exitReason = parts.isEmpty ? nil : parts.joined(separator: "\n\n")
        }
        phase = .exited(code)
        ready = false
        removeOverlay()
        // Hide the engine's winit window(s) and give the key window back
        // to the launcher, like Android returning from HorizonActivity.
        for window in UIApplication.shared.windows where window !== launcherWindow {
            if !window.isHidden { window.isHidden = true }
        }
        launcherWindow?.makeKeyAndVisible()
        Paths.appendLog("Motor Horizon encerrou (código \(code))\(exitReason.map { ": \($0)" } ?? "")")
    }
}
