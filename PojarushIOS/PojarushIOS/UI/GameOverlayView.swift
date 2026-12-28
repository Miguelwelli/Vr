import SwiftUI
import UIKit

// The in-game touch overlay, hosted in its own pass-through window above
// the engine's surface (see HorizonSession). Every control talks to the
// running Horizon engine through HorizonBridge — the iOS twin of the
// Android HorizonOverlay: layout buttons send agent-control commands
// (`key w down`, `mouse left click`, …), drags look around while the game
// captures the pointer, taps on the hotbar select slots, and touches on
// empty areas fall through to the game's own surface (menus).
struct GameOverlayView: View {
    @EnvironmentObject var accounts: AccountStore
    @EnvironmentObject var settingsStore: SettingsStore
    @EnvironmentObject var session: HorizonSession

    @State private var stickOffset: CGSize = .zero
    @State private var cursorPoint: CGPoint = CGPoint(x: 200, y: 140)
    @State private var showMouse = false
    @State private var menuOpen = false
    @State private var lastAction = ""
    @State private var captured = false
    @State private var typing = false
    @State private var heldDirections: Set<String> = []
    @State private var toggles: [String: Bool] = [:]
    @State private var lookLastTranslation: CGSize = .zero
    @State private var lookStartPoint: CGPoint = .zero
    @State private var lookMaxMove: CGFloat = 0
    @State private var lookStartedAt = Date()

    private let inputTicker = Timer.publish(every: 0.25, on: .main, in: .common).autoconnect()

    var body: some View {
        GeometryReader { geometry in
            ZStack {
                if captured {
                    lookLayer(size: geometry.size)
                } else if showMouse {
                    cursorLayer(size: geometry.size)
                }
                if !captured && (showMouse || settingsStore.settings.virtualMouse) {
                    virtualCursor(size: geometry.size)
                }
                stickLayer
                if !typing {
                    buttonsLayer(size: geometry.size)
                }
                topBar
                if !lastAction.isEmpty {
                    actionBanner
                }
                if menuOpen { floatingMenu }
                if !session.ready {
                    loadingVeil
                }
            }
        }
        .ignoresSafeArea()
        .statusBarHidden(true)
        .onAppear {
            showMouse = settingsStore.settings.virtualMouse
            refreshInputState()
        }
        .onReceive(inputTicker) { _ in refreshInputState() }
    }

    private func refreshInputState() {
        let nowCaptured = HorizonBridge.isCaptured
        if nowCaptured != captured {
            captured = nowCaptured
            if !nowCaptured { releaseDirections() }
        }
        typing = HorizonBridge.isTyping
    }

    // MARK: - Loading veil (the game's own loading screen draws beneath)

    private var loadingVeil: some View {
        ZStack {
            Color.black.opacity(0.45).ignoresSafeArea()
            VStack(spacing: 10) {
                ProgressView().tint(.white)
                Text(session.phase == .starting ? "Carregando o jogo…" : "Entrando no mundo…")
                    .font(.subheadline.weight(.semibold))
                    .foregroundStyle(.white)
            }
            .padding(18)
            .background(Color.black.opacity(0.55), in: RoundedRectangle(cornerRadius: 16, style: .continuous))
        }
    }

    // MARK: - Look (drag while captured), cursor (drag while not)

    private func lookLayer(size: CGSize) -> some View {
        let scale = max(UIScreen.main.scale, 1)
        let sensitivity = Float(settingsStore.settings.cameraSensitivity * scale)
        return Rectangle()
            .fill(Color.clear)
            .contentShape(Rectangle())
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { value in
                        if value.translation == .zero {
                            lookStartPoint = value.startLocation
                            lookStartedAt = Date()
                            lookMaxMove = 0
                        }
                        let dx = value.translation.width - lookLastTranslation.width
                        let dy = value.translation.height - lookLastTranslation.height
                        lookLastTranslation = value.translation
                        lookMaxMove = max(lookMaxMove, hypot(value.translation.width, value.translation.height))
                        if dx != 0 || dy != 0 {
                            HorizonBridge.look(dx: Float(dx) * sensitivity, dy: Float(dy) * sensitivity)
                        }
                    }
                    .onEnded { _ in
                        lookLastTranslation = .zero
                        // A short, still tap while playing selects a hotbar slot.
                        if lookMaxMove < 12 && Date().timeIntervalSince(lookStartedAt) < 0.35 {
                            let slot = HorizonBridge.hotbarSlot(
                                x: Float(lookStartPoint.x * scale), y: Float(lookStartPoint.y * scale))
                            if slot >= 0 {
                                HorizonBridge.command("select \(slot + 1)")
                                lastAction = "slot \(slot + 1)"
                            }
                        }
                        lookMaxMove = 0
                    }
            )
            .frame(width: size.width, height: size.height)
    }

    private func cursorLayer(size: CGSize) -> some View {
        Rectangle()
            .fill(Color.clear)
            .contentShape(Rectangle())
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { value in
                        let scale = Float(max(UIScreen.main.scale, 1))
                        HorizonBridge.cursor(x: Float(value.location.x) * scale,
                                             y: Float(value.location.y) * scale)
                        cursorPoint = value.location
                    }
            )
            .frame(width: size.width, height: size.height)
    }

    private func virtualCursor(size: CGSize) -> some View {
        Image(systemName: "cursorarrow")
            .font(.system(size: 24 * settingsStore.settings.mouseSize))
            .foregroundStyle(.white)
            .shadow(radius: 2)
            .position(clampedCursor(size))
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { value in
                        if value.translation.deltaMagnitude > 0 {
                            cursorPoint = CGPoint(
                                x: cursorPoint.x + value.translation.width * settingsStore.settings.mouseSpeed,
                                y: cursorPoint.y + value.translation.height * settingsStore.settings.mouseSpeed
                            )
                            let scale = Float(max(UIScreen.main.scale, 1))
                            HorizonBridge.cursor(x: Float(cursorPoint.x) * scale,
                                                 y: Float(cursorPoint.y) * scale)
                        }
                    }
            )
    }

    private func clampedCursor(_ size: CGSize) -> CGPoint {
        CGPoint(
            x: min(max(cursorPoint.x, 16), max(size.width - 16, 16)),
            y: min(max(cursorPoint.y, 16), max(size.height - 16, 16))
        )
    }

    // MARK: - Joystick (direction keys by dominant axis)

    private var stickLayer: some View {
        VStack {
            Spacer()
            HStack {
                ZStack {
                    Circle()
                        .fill(Color.white.opacity(0.12 * settingsStore.settings.controlsOpacity))
                        .frame(width: 128, height: 128)
                    Circle()
                        .fill(Color.white.opacity(0.35 * settingsStore.settings.controlsOpacity))
                        .frame(width: 56, height: 56)
                        .offset(stickOffset)
                }
                .padding(.leading, 36)
                .padding(.bottom, 36)
                .gesture(
                    DragGesture(minimumDistance: 0)
                        .onChanged { value in
                            let dx = value.translation.width
                            let dy = value.translation.height
                            let length = max(sqrt(dx * dx + dy * dy), 0.1)
                            let clamped = min(length, 38)
                            stickOffset = CGSize(width: dx / length * clamped, height: dy / length * clamped)
                            updateDirections(dx: dx / 38, dy: dy / 38)
                        }
                        .onEnded { _ in
                            stickOffset = .zero
                            releaseDirections()
                        }
                )
                Spacer()
            }
        }
    }

    private func updateDirections(dx: Double, dy: Double) {
        var wanted: Set<String> = []
        if dy < -0.35 { wanted.insert("w") }
        if dy > 0.35 { wanted.insert("s") }
        if dx < -0.35 { wanted.insert("a") }
        if dx > 0.35 { wanted.insert("d") }
        for name in wanted.subtracting(heldDirections) {
            HorizonBridge.command("key \(name) down")
        }
        for name in heldDirections.subtracting(wanted) {
            HorizonBridge.command("key \(name) up")
        }
        if wanted != heldDirections { heldDirections = wanted }
    }

    private func releaseDirections() {
        for name in heldDirections {
            HorizonBridge.command("key \(name) up")
        }
        heldDirections = []
    }

    // MARK: - Layout buttons

    private func buttonsLayer(size: CGSize) -> some View {
        let layout = settingsStore.activeLayout
        let buttons = layout?.buttons.filter { $0.id != "stick" } ?? []
        return ZStack {
            ForEach(buttons) { button in
                let diameter = CGFloat(button.width?.dp ?? 48) * CGFloat(settingsStore.settings.buttonScale)
                OverlayButton(
                    button: button,
                    diameter: diameter,
                    opacity: settingsStore.settings.controlsOpacity,
                    onPress: { runButton(button, phase: .press) },
                    onRelease: { runButton(button, phase: .release) },
                    onTap: { runButton(button, phase: .tap) }
                )
                .position(
                    x: min(max(CGFloat(button.x) * size.width + diameter / 2, diameter / 2 + 4), size.width - diameter / 2 - 4),
                    y: min(max(CGFloat(button.y) * size.height + diameter / 2, diameter / 2 + 4), size.height - diameter / 2 - 4)
                )
            }
        }
    }

    private enum Phase { case press, release, tap }

    private func runButton(_ button: ControlButton, phase: Phase) {
        if settingsStore.settings.vibrateOnTouch {
            UIImpactFeedbackGenerator(style: .light).impactOccurred()
        }
        // The built-in layouts' combat buttons are mouse buttons in the
        // game (attack = left, place/use = right); their stored Android
        // keycodes have no agent-command key name, so map by id.
        if button.id == "attack" {
            switch phase {
            case .press: HorizonBridge.command("mouse left down"); lastAction = "atacar"
            case .release: HorizonBridge.command("mouse left up")
            case .tap: HorizonBridge.command("mouse left click")
            }
            return
        }
        if button.id == "place" {
            switch phase {
            case .press: HorizonBridge.command("mouse right down"); lastAction = "usar"
            case .release: HorizonBridge.command("mouse right up")
            case .tap: HorizonBridge.command("mouse right click")
            }
            return
        }
        let actions: [ControlAction]
        switch phase {
        case .press: actions = button.press ?? []
        case .release: actions = button.press ?? []
        case .tap: actions = (button.tap ?? []) + (button.toggle ?? [])
        }
        for action in actions {
            runAction(action, button: button, phase: phase)
        }
        if phase == .tap {
            lastAction = button.text ?? button.id
        }
    }

    private func runAction(_ action: ControlAction, button: ControlButton, phase: Phase) {
        switch action.t {
        case "key":
            guard let code = action.code, let name = KeyNames.name(code) else { return }
            switch phase {
            case .press: HorizonBridge.command("key \(name) down")
            case .release: HorizonBridge.command("key \(name) up")
            case .tap:
                if button.toggle?.contains(where: { $0.t == "key" && $0.code == code }) == true {
                    let key = "\(button.id):\(code)"
                    let on = !(toggles[key] ?? false)
                    toggles[key] = on
                    HorizonBridge.command("key \(name) \(on ? "down" : "up")")
                } else {
                    HorizonBridge.command("key \(name) tap")
                }
            }
        case "mouse":
            let names = ["left", "right", "middle"]
            guard let code = action.code, names.indices.contains(code) else { return }
            switch phase {
            case .press: HorizonBridge.command("mouse \(names[code]) down")
            case .release: HorizonBridge.command("mouse \(names[code]) up")
            case .tap: HorizonBridge.command("mouse \(names[code]) click")
            }
        case "keyboard":
            if phase == .tap {
                HorizonBridge.command("key t tap")
            }
        case "menu":
            if phase == .tap {
                menuOpen.toggle()
            }
        default:
            break
        }
    }

    // MARK: - Chrome

    private var topBar: some View {
        VStack {
            HStack(spacing: 10) {
                Button {
                    session.stop()
                } label: {
                    Image(systemName: "xmark")
                        .font(.system(size: 15, weight: .bold))
                        .frame(width: 40, height: 40)
                        .background(Color.black.opacity(0.45), in: Circle())
                        .foregroundStyle(.white)
                }
                Text("\(accounts.active?.name ?? "Jogador") · \(settingsStore.settings.rustVersionId)")
                    .font(.caption.weight(.semibold))
                    .padding(.horizontal, 10)
                    .padding(.vertical, 7)
                    .background(Color.black.opacity(0.4), in: Capsule())
                    .foregroundStyle(.white)
                Spacer()
                Button {
                    showMouse.toggle()
                    lastAction = showMouse ? "Mouse virtual: ligado" : "Mouse virtual: desligado"
                } label: {
                    Image(systemName: "computermouse.fill")
                        .frame(width: 40, height: 40)
                        .background(Color.black.opacity(0.45), in: Circle())
                        .foregroundStyle(.white)
                }
            }
            .padding(12)
            Spacer()
        }
    }

    private var actionBanner: some View {
        VStack {
            Spacer()
            Text(lastAction)
                .font(.caption2.monospaced())
                .foregroundStyle(.white.opacity(0.85))
                .padding(.horizontal, 12)
                .padding(.vertical, 6)
                .background(Color.black.opacity(0.45), in: Capsule())
                .padding(.bottom, 10)
        }
    }

    private var floatingMenu: some View {
        VStack {
            HStack { Spacer() }
            VStack(alignment: .leading, spacing: 10) {
                Text("Menu rápido").font(.headline)
                menuRow("Pacotes e shaders", systemImage: "shippingbox.fill")
                menuRow("Música", systemImage: "music.note.list")
                menuRow("Mouse virtual", systemImage: "computermouse.fill")
                menuRow("Fechar", systemImage: "xmark")
            }
            .padding(16)
            .frame(width: 230, alignment: .leading)
            .background(.ultraThinMaterial, in: RoundedRectangle(cornerRadius: 18, style: .continuous))
            .padding(.top, 64)
            .padding(.trailing, 12)
            Spacer()
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .topTrailing)
    }

    private func menuRow(_ title: String, systemImage: String) -> some View {
        Button {
            if title == "Fechar" { session.stop() }
            if title == "Mouse virtual" { showMouse.toggle() }
            lastAction = title
        } label: {
            Label(title, systemImage: systemImage)
                .font(.subheadline.weight(.semibold))
                .frame(maxWidth: .infinity, alignment: .leading)
        }
        .buttonStyle(.plain)
    }
}

// One layout button with press/release/tap phases: press fires on
// touch-down, release on touch-up, tap on a short touch-up.
private struct OverlayButton: View {
    let button: ControlButton
    let diameter: CGFloat
    let opacity: Double
    let onPress: () -> Void
    let onRelease: () -> Void
    let onTap: () -> Void

    @State private var down = false
    @State private var downAt = Date()

    var body: some View {
        Text(button.text ?? button.id)
            .font(.system(size: 15, weight: .bold, design: .rounded))
            .foregroundStyle(.white)
            .frame(width: diameter, height: diameter)
            .background(Color.black.opacity((down ? 0.65 : 0.38) * opacity), in: Circle())
            .overlay(Circle().strokeBorder(Color.white.opacity(0.35), lineWidth: 2))
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { _ in
                        if !down {
                            down = true
                            downAt = Date()
                            onPress()
                        }
                    }
                    .onEnded { _ in
                        if down {
                            down = false
                            onRelease()
                            if Date().timeIntervalSince(downAt) < 0.4 {
                                onTap()
                            }
                        }
                    }
            )
    }
}

private enum KeyNames {
    /// Android KEYCODE_* → horizon-ctl key names (docs/horizon-ctl-commands.md).
    static func name(_ code: Int) -> String? {
        switch code {
        case 7: return "0"
        case 8...16: return String(code - 7)
        case 19: return "up"
        case 20: return "down"
        case 21: return "left"
        case 22: return "right"
        case 29...54: return String(UnicodeScalar(97 + code - 29)!)
        case 57, 58: return "alt"
        case 59, 60: return "shift"
        case 61: return "tab"
        case 62: return "space"
        case 66: return "enter"
        case 67: return "backspace"
        case 92: return "pageup"
        case 93: return "pagedown"
        case 111: return "esc"
        case 112: return "delete"
        case 113, 114: return "ctrl"
        case 122: return "home"
        case 123: return "end"
        case 124: return "insert"
        case 131...142: return "f\(code - 130)"
        case 4: return "esc"
        default: return nil
        }
    }
}

private extension CGSize {
    var deltaMagnitude: CGFloat { hypot(width, height) }
}
