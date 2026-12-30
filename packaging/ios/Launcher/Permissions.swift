import SwiftUI
import AVFoundation
import CoreMotion
import UIKit

/// The device permissions Horizon asks for: the camera and motion (the gyroscope, and the
/// rest of the Motion & Fitness family). iOS shows one system prompt per kind the first
/// time an app asks for it, and afterwards the answer only changes in the system Settings,
/// so every request here is made while the status is still undecided.
///
/// The launcher asks for both when it covers the game (Present.swift), and Settings shows
/// the current answer and lets the user ask again or open the system's own screen.
@MainActor
final class DevicePermissions: ObservableObject {
    static let shared = DevicePermissions()

    enum Status: String {
        case notDetermined, authorized, denied, restricted, unavailable

        var label: String {
            switch self {
            case .notDetermined: return "Not asked yet"
            case .authorized: return "Allowed"
            case .denied: return "Denied"
            case .restricted: return "Restricted"
            case .unavailable: return "Not available"
            }
        }
    }

    enum Kind: Hashable { case camera, motion }

    @Published private(set) var camera: Status = .notDetermined
    @Published private(set) var motion: Status = .notDetermined
    /// A request is in flight, so a second tap does not stack a second prompt.
    @Published private(set) var asking: Bool = false

    private let activityManager = CMMotionActivityManager()
    private var motionWaiter: CheckedContinuation<Void, Never>?

    /// Read what the system already knows. Cheap, and the first thing every view shows.
    func refresh() {
        switch AVCaptureDevice.authorizationStatus(for: .video) {
        case .authorized: camera = .authorized
        case .denied: camera = .denied
        case .restricted: camera = .restricted
        default: camera = .notDetermined
        }
        motion = motionStatus()
    }

    /// Ask for every permission that has not been answered yet. Called once when the
    /// launcher comes up; it never blocks, and the prompts sit over the launcher.
    func requestIfNeeded() async {
        guard !asking else { return }
        asking = true
        defer { asking = false }
        refresh()
        if camera == .notDetermined { await request(.camera) }
        if motion == .notDetermined { await request(.motion) }
        refresh()
    }

    /// Ask for one permission. A kind that is already answered (or cannot be asked for)
    /// leaves its status alone.
    func request(_ kind: Kind) async {
        guard !asking else { return }
        asking = true
        defer { asking = false }
        refresh()
        switch kind {
        case .camera:
            if camera == .notDetermined { await askCamera() }
        case .motion:
            if motion == .notDetermined { await askMotion() }
        }
        refresh()
    }

    /// Open the system's own screen for this app, where a denied permission can be
    /// re-enabled. iOS 8+ has one URL for the app's own settings page.
    func openSystemSettings() {
        if let url = URL(string: UIApplication.openSettingsURLString) {
            UIApplication.shared.open(url)
        }
    }

    private func askCamera() async {
        await withCheckedContinuation { continuation in
            AVCaptureDevice.requestAccess(for: .video) { _ in
                continuation.resume()
            }
        }
    }

    private func motionStatus() -> Status {
        // Motion & Fitness is the switch that governs the gyroscope's family of sensors;
        // a device without the hardware to answer for it is reported as unavailable rather
        // than asked for something it cannot do.
        guard CMMotionActivityManager.isActivityAvailable() else { return .unavailable }
        switch CMMotionActivityManager.authorizationStatus() {
        case .authorized: return .authorized
        case .denied: return .denied
        case .restricted: return .restricted
        default: return .notDetermined
        }
    }

    /// Core Motion has no request method of its own: the alert appears the first time an
    /// app calls a protected API, and that call's handler waits for the answer. A query
    /// for an empty slice of activity history is the documented way to put the prompt up
    /// on purpose.
    private func askMotion() async {
        guard CMMotionActivityManager.isActivityAvailable(),
              CMMotionActivityManager.authorizationStatus() == .notDetermined else { return }
        await withCheckedContinuation { (continuation: CheckedContinuation<Void, Never>) in
            let now = Date()
            activityManager.queryActivityStarting(from: now, to: now, to: .main) { _, _ in
                continuation.resume()
            }
        }
    }
}

// The iOS build workflow signs the app bundle with the repository's Apple
// developer certificate when the signing secrets are configured, so the
// delivered .ipa installs directly on the covered devices.
