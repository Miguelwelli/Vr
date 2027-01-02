import SwiftUI

// NOTE: This branch carries the full MG-Horizon launcher redesign on the real iPhone
// screen (Root.swift + Launcher/Screens + Launcher/Design). CI build runs are triggered
// by code pushes; a run that fails only in the Rust toolchain setup step is transient
// and is re-triggered by the next push.
/// The launcher's own window: the MG Horizon dock (Início, Contas, Mods, Versões,
/// Servidores, Perfil, Ajustes) over the game. `horizon_launcher_present` (Present.swift)
/// puts this in a hosting controller once the engine's window is up; Jogar and a failed
/// start are the two ways back to the game under it.
struct LauncherRoot: View {
    @StateObject private var store = LauncherStore()
    @StateObject private var addons = AddonStore()
    @StateObject private var updates = UpdateChecker()
    @StateObject private var accounts = AccountStore()
    @StateObject private var mods = ModStore()
    @StateObject private var permissions = ModPermissionStore()
    @Environment(\.scenePhase) private var scenePhase

    var body: some View {
        RootView()
            .environmentObject(store)
            .environmentObject(addons)
            .environmentObject(updates)
            .environmentObject(accounts)
            .environmentObject(mods)
            .environmentObject(permissions)
            .tint(.ember)
            .task { await store.load() }
            .task { handOverAccounts() }
            .onChange(of: scenePhase) { phase in
                if phase == .active { Task { await updates.check() } }
            }
    }

    /// Every Play waits for an account, and the game takes the choice from here (GameLink's
    /// `prepareSession`): a signed-in account, or explicitly offline.
    private func handOverAccounts() {
        RealLauncherService.shared.prepareSession = {
            guard let account = accounts.selected else {
                let answer = await Bridge.send("launcher-session off")
                guard answer.acknowledged, answer.error == nil else {
                    throw LauncherError(message: answer.error ?? "The game could not accept offline play. Try Play again.")
                }
                return
            }
            let token = try await accounts.minecraftToken(for: account)
            let data = try JSONSerialization.data(withJSONObject: [
                "name": account.name, "uuid": account.id, "access_token": token, "user_type": "msa",
            ])
            let answer = await Bridge.send("launcher-session " + String(decoding: data, as: UTF8.self))
            guard answer.acknowledged, answer.error == nil else {
                throw LauncherError(message: answer.error ?? "The game could not accept your account. Try Play again.")
            }
        }
    }
}

/// The MG Horizon launcher's root: a single dock of seven destinations over the
/// wallpaper, with the top bar fixed above and the dock fixed below. Switching dock
/// items swaps the content without moving the dock or the top bar. The loading screen
/// (shown the moment Jogar is tapped) is a full-screen cover with no dock.
struct RootView: View {
    @EnvironmentObject private var store: LauncherStore
    @State private var dock: MGDock = .inicio

    var body: some View {
        ZStack(alignment: .top) {
            content
            UpdateBannerLayer()
                .zIndex(1)
        }
        // The loading screen covers everything — wallpaper, top bar and dock — for as
        // long as the game is starting. The engine's commit dismisses the launcher.
        .fullScreenCover(isPresented: .constant(store.isLaunching)) {
            MGLoadingScreen()
        }
        .alert("Não foi possível iniciar o jogo",
               isPresented: Binding(get: { store.launchError != nil }, set: { if !$0 { store.launchError = nil } })) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(store.launchError ?? "")
        }
    }

    @ViewBuilder private var content: some View {
        ZStack {
            MGBackground()
            VStack(spacing: 0) {
                MGTopBar(version: store.game?.id ?? "26.3")
                screen
                Spacer(minLength: 0)
                MGDockBar(selection: $dock)
                    .padding(.horizontal, 16)
                    .padding(.bottom, 8)
            }
        }
        // The game-download bar floats above the dock while a download runs.
        .safeAreaInset(edge: .bottom) {
            if store.install?.isActive == true {
                DownloadAccessory()
                    .padding(.bottom, 8)
                    .background(.bar)
            }
        }
    }

    @ViewBuilder private var screen: some View {
        switch dock {
        case .inicio: MGInicioScreen()
        case .contas: MGContasScreen()
        case .mods: MGModsScreen()
        case .versoes: MGVersoesScreen()
        case .servidores: MGServidoresScreen()
        case .perfil: MGPerfilScreen()
        case .ajustes: MGAjustesScreen()
        }
    }
}

/// The update banner, shown on every tab while a newer build exists.
private struct UpdateBannerLayer: View {
    @EnvironmentObject private var updates: UpdateChecker
    @EnvironmentObject private var store: LauncherStore
    @State private var whatsNew: AppRelease?

    var body: some View {
        VStack {
            if let release = updates.available {
                UpdateBanner(release: release,
                             showNotes: { whatsNew = release },
                             dismiss: { withAnimation(.easeInOut(duration: 0.35)) { updates.dismiss() } })
                    .transition(.move(edge: .top).combined(with: .opacity))
            }
        }
        .sheet(item: $whatsNew) { WhatsNewSheet(release: $0) }
        .animation(.easeInOut(duration: 0.4), value: updates.available)
    }
}
