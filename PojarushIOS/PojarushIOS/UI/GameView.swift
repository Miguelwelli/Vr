import SwiftUI
import UIKit

// Game screen: the touch overlay (joystick, layout buttons, virtual mouse,
// look area) exactly as driven by the active control layout, over the
// engine surface. When the native engine framework is embedded
// (HorizonIOS / JavaRuntimeIOS), the engine renders underneath this same
// overlay; until then the screen shows the prepared state and keeps the
// overlay fully operable (this is the layer the iOS port reuses as-is).
struct GameView: View {
    @EnvironmentObject var accounts: AccountStore
    @EnvironmentObject var settingsStore: SettingsStore
    @Environment(\.dismiss) private var dismiss

    @State private var stickOffset: CGSize = .zero
    @State private var cursorPoint: CGPoint = CGPoint(x: 200, y: 140)
    @State private var showMouse = false
    @State private var lastAction = "—"
    @State private var menuOpen = false
    @State private var lookTotal: CGSize = .zero
    @State private var lastLookTranslation: CGSize = .zero
    @State private var lastCursorTranslation: CGSize = .zero
    @State private var preparing = false
    @State private var prepStage = ""
    @State private var prepFraction: Double = 0
    @State private var prepError: String?

    private var engineAvailable: Bool {
        settingsStore.settings.area == .rust ? EngineStore.horizonAvailable : EngineStore.javaRuntimeAvailable
    }

    private var currentVersionId: String {
        settingsStore.settings.area == .rust ? settingsStore.settings.rustVersionId : settingsStore.settings.javaVersionId
    }

    private var isPreparedCurrent: Bool {
        settingsStore.settings.area == .rust
            ? Paths.isPreparedRust(versionId: settingsStore.settings.rustVersionId)
            : Paths.isPreparedJava(versionId: settingsStore.settings.javaVersionId)
    }

    var body: some View {
        GeometryReader { geometry in
            ZStack {
                engineSurface
                if engineAvailable {
                    lookLayer(size: geometry.size)
                    if showMouse || settingsStore.settings.virtualMouse {
                        virtualCursor(size: geometry.size)
                    }
                    stickLayer
                    buttonsLayer(size: geometry.size)
                    topBar
                    bottomBanner
                    if menuOpen { floatingMenu }
                }
            }
        }
        .ignoresSafeArea()
        .statusBarHidden(true)
        .onAppear {
            showMouse = settingsStore.settings.virtualMouse
            Paths.appendLog("Tela de jogo aberta (área \(settingsStore.settings.area.rawValue), motor embutido: \(engineAvailable))")
        }
    }

    // Surface shown to the player. With an embedded engine, the engine
    // draws here (Metal layer) under the touch overlay. Without one (every
    // build so far) this is an honest status screen instead of a fake
    // scenery: the launcher did its part (account + downloaded files),
    // the native game engine has not been ported to iOS yet, so there is
    // no world to render. Do not fake a landscape gradient here.
    @ViewBuilder
    private var engineSurface: some View {
        if engineAvailable {
            LinearGradient(
                colors: [Color(red: 0.45, green: 0.68, blue: 0.95), Color(red: 0.62, green: 0.78, blue: 0.55), Color(red: 0.35, green: 0.28, blue: 0.20)],
                startPoint: .top,
                endPoint: .bottom
            )
            .overlay(
                VStack {
                    Spacer()
                    Rectangle().fill(Color.brown.opacity(0.55)).frame(height: 90)
                }
            )
        } else {
            engineMissingScreen
        }
    }

    private var engineMissingScreen: some View {
        ZStack {
            Theme.background.ignoresSafeArea()
            ScrollView {
                VStack(alignment: .leading, spacing: 14) {
                    HStack(spacing: 12) {
                        Image(systemName: "gamecontroller.fill")
                            .font(.system(size: 30))
                            .foregroundStyle(Color.orange)
                        Text("O jogo ainda não roda nesta build")
                            .font(.title3.weight(.bold))
                    }

                    Text(settingsStore.settings.area == .rust
                         ? "O Pojarush já baixa e prepara os arquivos do Minecraft \(currentVersionId) dentro do app, mas o motor que roda o mundo (Horizon, em Rust) ainda só existe para Android. Neste IPA ele ainda não foi portado para iOS/Metal — por isso tocar em Jogar não abre o mundo."
                         : "Na área Java, quem roda o jogo é o Minecraft original sobre uma JVM. Uma JVM para iOS ainda não está embutida neste IPA (o iOS também restringe JIT), então ainda não há como executar o Minecraft Java aqui.")
                        .font(.subheadline)
                        .foregroundStyle(.secondary)

                    VStack(alignment: .leading, spacing: 10) {
                        statusRow("Conta", value: accounts.active?.name ?? "nenhuma", ok: accounts.active != nil)
                        statusRow("Arquivos do Minecraft \(currentVersionId)", value: isPreparedCurrent ? "baixados e preparados" : "ainda não", ok: isPreparedCurrent)
                        statusRow("Motor do jogo (iOS)", value: settingsStore.settings.area == .rust ? "HorizonIOS não embutido" : "JVM iOS não embutida", ok: false)
                    }
                    .pojarushCard()

                    if preparing {
                        VStack(alignment: .leading, spacing: 8) {
                            ProgressView(value: prepFraction)
                            Text(prepStage).font(.subheadline).foregroundStyle(.secondary)
                        }
                        .pojarushCard()
                    }

                    if let prepError {
                        Text(prepError).font(.subheadline).foregroundStyle(.red).pojarushCard()
                    }

                    if !isPreparedCurrent {
                        Button(preparing ? "Preparando…" : "Baixar e preparar agora") {
                            Task { await prepareNow() }
                        }
                        .buttonStyle(.borderedProminent)
                        .controlSize(.large)
                        .disabled(preparing)
                    }

                    Button("Voltar ao launcher") { dismiss() }
                        .buttonStyle(.bordered)
                        .controlSize(.large)

                    Link("O que falta para rodar de verdade? (mapa do port)",
                         destination: URL(string: "https://github.com/Miguelwelli/Vr/blob/arena/679c627b-vr/docs/PORT-MAP.md")!)
                        .font(.subheadline.weight(.semibold))
                }
                .padding(20)
                .frame(maxWidth: 640, alignment: .leading)
                .frame(maxWidth: .infinity, alignment: .center)
            }
        }
    }

    private func statusRow(_ title: String, value: String, ok: Bool) -> some View {
        HStack(spacing: 10) {
            Image(systemName: ok ? "checkmark.circle.fill" : "xmark.circle.fill")
                .foregroundStyle(ok ? Color.green : Color.orange)
            Text(title).font(.subheadline.weight(.semibold))
            Spacer()
            Text(value).font(.caption).foregroundStyle(.secondary)
        }
    }

    @MainActor
    private func prepareNow() async {
        preparing = true
        prepError = nil
        do {
            let onProgress: (PrepareService.Progress) -> Void = { progress in
                DispatchQueue.main.async {
                    prepStage = progress.stage
                    prepFraction = progress.fraction
                }
            }
            if settingsStore.settings.area == .rust {
                try await PrepareService.prepareRust(versionId: settingsStore.settings.rustVersionId, onProgress: onProgress)
            } else {
                try await PrepareService.prepareJava(versionId: settingsStore.settings.javaVersionId, onProgress: onProgress)
            }
        } catch {
            prepError = "Não consegui preparar: \(error.localizedDescription)"
        }
        preparing = false
    }

    private func lookLayer(size: CGSize) -> some View {
        Rectangle()
            .fill(Color.clear)
            .contentShape(Rectangle())
            .gesture(
                DragGesture(minimumDistance: 0)
                    .onChanged { value in
                        lookTotal = CGSize(
                            width: lookTotal.width + value.translation.width * settingsStore.settings.cameraSensitivity,
                            height: lookTotal.height + value.translation.height * settingsStore.settings.cameraSensitivity
                        )
                        lastAction = "Câmera \(Int(lookTotal.width)), \(Int(lookTotal.height))"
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
                        cursorPoint = CGPoint(
                            x: cursorPoint.x + value.translation.width * settingsStore.settings.mouseSpeed,
                            y: cursorPoint.y + value.translation.height * settingsStore.settings.mouseSpeed
                        )
                    }
            )
    }

    private func clampedCursor(_ size: CGSize) -> CGPoint {
        CGPoint(
            x: min(max(cursorPoint.x, 16), max(size.width - 16, 16)),
            y: min(max(cursorPoint.y, 16), max(size.height - 16, 16))
        )
    }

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
                            lastAction = "Mover \(String(format: "%.2f", dx / 38)), \(String(format: "%.2f", -dy / 38))"
                        }
                        .onEnded { _ in stickOffset = .zero }
                )
                Spacer()
            }
        }
    }

    private func buttonsLayer(size: CGSize) -> some View {
        let layout = settingsStore.activeLayout
        let buttons = layout?.buttons.filter { $0.id != "stick" } ?? []
        return ZStack {
            ForEach(buttons) { button in
                let diameter = CGFloat(button.width?.dp ?? 48) * CGFloat(settingsStore.settings.buttonScale)
                Button {
                    tapButton(button)
                } label: {
                    Text(button.text ?? button.id)
                        .font(.system(size: 15, weight: .bold, design: .rounded))
                        .foregroundStyle(.white)
                        .frame(width: diameter, height: diameter)
                        .background(Color.black.opacity(0.38 * settingsStore.settings.controlsOpacity), in: Circle())
                        .overlay(Circle().strokeBorder(Color.white.opacity(0.35), lineWidth: 2))
                }
                .position(
                    x: min(max(CGFloat(button.x) * size.width + diameter / 2, diameter / 2 + 4), size.width - diameter / 2 - 4),
                    y: min(max(CGFloat(button.y) * size.height + diameter / 2, diameter / 2 + 4), size.height - diameter / 2 - 4)
                )
            }
        }
    }

    private func tapButton(_ button: ControlButton) {
        if settingsStore.settings.vibrateOnTouch {
            UIImpactFeedbackGenerator(style: .light).impactOccurred()
        }
        let action = button.tap?.first
        if let action {
            lastAction = "Botão \(button.id) · \(action.t)\(action.code.map { " \($0)" } ?? "")"
        } else {
            lastAction = "Botão \(button.id)"
        }
        if button.id == "menu" { menuOpen.toggle() }
        Paths.appendLog("Overlay: \(lastAction)")
    }

    private var topBar: some View {
        VStack {
            HStack(spacing: 10) {
                Button {
                    dismiss()
                } label: {
                    Image(systemName: "xmark")
                        .font(.system(size: 15, weight: .bold))
                        .frame(width: 40, height: 40)
                        .background(Color.black.opacity(0.45), in: Circle())
                        .foregroundStyle(.white)
                }
                Text("\(accounts.active?.name ?? "Jogador") · \(settingsStore.settings.area == .rust ? settingsStore.settings.rustVersionId : settingsStore.settings.javaVersionId)")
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
                Button {
                    lastAction = "Teclado"
                } label: {
                    Image(systemName: "keyboard")
                        .frame(width: 40, height: 40)
                        .background(Color.black.opacity(0.45), in: Circle())
                        .foregroundStyle(.white)
                }
            }
            .padding(12)
            Spacer()
        }
    }

    private var bottomBanner: some View {
        VStack {
            Spacer()
            VStack(spacing: 6) {
                Text(lastAction)
                    .font(.caption.monospaced())
                    .foregroundStyle(.white.opacity(0.85))
                if !engineAvailable {
                    Text(settingsStore.settings.area == .rust
                         ? "Motor Horizon (iOS) ainda não embutido nesta build — overlay de toque funcionando; veja docs/PORT-MAP.md."
                         : "JVM do iOS ainda não embutida nesta build — versões/mods baixados; execute quando a JVM portada entrar (docs/PORT-MAP.md).")
                        .font(.caption2)
                        .foregroundStyle(.white)
                        .multilineTextAlignment(.center)
                }
            }
            .padding(.horizontal, 14)
            .padding(.vertical, 8)
            .background(Color.black.opacity(0.5), in: RoundedRectangle(cornerRadius: 12, style: .continuous))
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
            if title == "Fechar" { menuOpen = false }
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
