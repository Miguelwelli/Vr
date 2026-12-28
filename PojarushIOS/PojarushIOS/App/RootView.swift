import SwiftUI

// Root shell: the Rust/Java area switch at the top (one tap apart, like the
// Android app), the section tabs on the side (em paisagem, tela cheia) or
// bottom (retrato) and the profile button at the top right.
//
// Navigation is a plain switch — NOT a paged TabView: exactly one section
// is mounted at a time, so paging gestures can never swallow taps, and no
// hidden view loads/renders behind the current one (keeping every section
// mounted at once made the window render black on device — do not revert
// to an all-mounted ZStack). The music player lives here so playback
// survives section switches. Fullscreen comes from the landscape-only
// Info.plist on iPhone; system overlays are only hidden inside GameView,
// never on the root (hiding them here also blanked the window).
struct RootView: View {
    @EnvironmentObject var accounts: AccountStore
    @EnvironmentObject var settingsStore: SettingsStore
    @StateObject private var musicPlayer = MusicPlayer()
    @State private var section: Section = .home
    @State private var accountsOpen = false

    private var needsOnboarding: Bool {
        !settingsStore.settings.onboardingDone && accounts.active == nil
    }

    var body: some View {
        ZStack {
            Theme.background.ignoresSafeArea()

            if needsOnboarding {
                OnboardingView(openAccounts: { accountsOpen = true })
            } else {
                mainShell
            }
        }
        .sheet(isPresented: $accountsOpen) {
            NavigationStack {
                AccountsView()
            }
        }
    }

    private var mainShell: some View {
        GeometryReader { geometry in
            let landscape = geometry.size.width > geometry.size.height
            if landscape {
                HStack(spacing: 0) {
                    sidebar
                    VStack(spacing: 0) {
                        header
                        sectionStack
                    }
                }
            } else {
                VStack(spacing: 0) {
                    header
                    sectionStack
                    bottomBar
                }
            }
        }
    }

    // Exactly one section mounted at a time (see note on RootView above).
    private var sectionStack: some View {
        Group {
            switch section {
            case .home:
                PlayView(onAddAccount: { accountsOpen = true })
            case .controls:
                ControlsView()
            case .mouse:
                MouseView()
            case .packs:
                PacksView()
            case .graphics:
                GraphicsView()
            case .music:
                MusicView().environmentObject(musicPlayer)
            case .interface:
                InterfaceView()
            case .others:
                OthersView()
            }
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
    }

    private var sidebar: some View {
        ScrollView(.vertical, showsIndicators: false) {
            VStack(spacing: 4) {
                Text("P")
                    .font(.system(size: 22, weight: .black, design: .rounded))
                    .foregroundStyle(Color.accentColor)
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 10)

                ForEach(Section.allCases) { item in
                    tabButton(item, vertical: true)
                }
            }
            .padding(.horizontal, 6)
            .padding(.vertical, 4)
        }
        .frame(width: 92)
        .background(.ultraThinMaterial)
    }

    private var bottomBar: some View {
        HStack(spacing: 0) {
            ForEach(Section.allCases) { item in
                tabButton(item, vertical: false)
            }
        }
        .background(.ultraThinMaterial)
    }

    private func tabButton(_ item: Section, vertical: Bool) -> some View {
        let selected = section == item
        return Button {
            section = item
        } label: {
            VStack(spacing: 3) {
                Image(systemName: item.systemImage)
                    .font(.system(size: vertical ? 21 : 19, weight: .semibold))
                Text(item.title)
                    .font(.system(size: 10, weight: .semibold))
                    .lineLimit(1)
                    .minimumScaleFactor(0.7)
            }
            .foregroundStyle(selected ? Color.accentColor : Color.secondary)
            .frame(maxWidth: .infinity, minHeight: vertical ? 54 : 50)
            .background(selected ? Color.accentColor.opacity(0.16) : Color.clear,
                        in: RoundedRectangle(cornerRadius: 12, style: .continuous))
            .contentShape(Rectangle())
        }
        .buttonStyle(.plain)
        .padding(.horizontal, vertical ? 2 : 0)
        .padding(.vertical, vertical ? 2 : 0)
    }

    private var header: some View {
        HStack(spacing: 12) {
            Text("Pojarush")
                .font(.system(size: 20, weight: .black, design: .rounded))
                .foregroundStyle(.white)

            Picker("Área", selection: Binding(
                get: { settingsStore.settings.area },
                set: { settingsStore.settings.area = $0 }
            )) {
                ForEach(GameArea.allCases, id: \.self) { area in
                    Text(area.rawValue).tag(area)
                }
            }
            .pickerStyle(.segmented)
            .frame(maxWidth: 220)

            Spacer()

            if settingsStore.settings.area == .rust {
                Text(settingsStore.settings.rustVersionId)
                    .font(.caption.weight(.semibold))
                    .foregroundStyle(.secondary)
            } else {
                Text(settingsStore.settings.javaVersionId)
                    .font(.caption.weight(.semibold))
                    .foregroundStyle(.secondary)
            }

            Button {
                accountsOpen = true
            } label: {
                HStack(spacing: 8) {
                    SkinAvatar(name: accounts.active?.name ?? "", size: 28)
                    Text(accounts.active?.name ?? "Conta")
                        .font(.subheadline.weight(.semibold))
                        .lineLimit(1)
                }
                .padding(.horizontal, 12)
                .padding(.vertical, 8)
                .background(.ultraThinMaterial, in: Capsule())
                .contentShape(Capsule())
            }
            .buttonStyle(.plain)
        }
        .padding(.horizontal, 14)
        .padding(.vertical, 10)
    }
}

// Small pixel-style skin head (rented from Minotar; falls back to a cube with
// the player's initials so the UI never depends on the network).
struct SkinAvatar: View {
    var name: String
    var size: CGFloat = 44

    var body: some View {
        ZStack {
            RoundedRectangle(cornerRadius: size * 0.22, style: .continuous)
                .fill(LinearGradient(colors: [.green.opacity(0.75), .brown.opacity(0.8)], startPoint: .top, endPoint: .bottom))
            if name.isEmpty {
                Image(systemName: "person.crop.circle.fill")
                    .font(.system(size: size * 0.55))
                    .foregroundStyle(.white.opacity(0.85))
            } else {
                AsyncImage(url: URL(string: "https://minotar.net/helm/\(name)/\(Int(size * 2)).png")) { phase in
                    if let image = phase.image {
                        image.interpolation(.none).resizable().scaledToFill()
                    } else {
                        Text(String(name.prefix(1)).uppercased())
                            .font(.system(size: size * 0.45, weight: .black, design: .rounded))
                            .foregroundStyle(.white)
                    }
                }
                .clipShape(RoundedRectangle(cornerRadius: size * 0.22, style: .continuous))
            }
        }
        .frame(width: size, height: size)
        .clipped()
    }
}

// First-run screen (full-screen content, not a stacked sheet — the old
// sheet-on-sheet presentation could swallow the tap that opens Accounts).
// The header account button is always reachable; "Pular" marks it done.
struct OnboardingView: View {
    var openAccounts: () -> Void
    @EnvironmentObject var settingsStore: SettingsStore

    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(alignment: .leading, spacing: 16) {
                    Text("Bem-vindo ao Pojarush")
                        .font(.largeTitle.weight(.black))
                    Text("Minecraft: Java Edition no iPhone/iPad — na área Rust (motor Horizon) ou na área Java (o jogo original da Mojang).")
                        .foregroundStyle(.secondary)
                    VStack(alignment: .leading, spacing: 8) {
                        Label("Adicione uma conta: Microsoft, Ely.by ou um nome offline.", systemImage: "person.crop.circle.badge.checkmark")
                        Label("Os arquivos ficam em Files → No iPhone → Pojarush_Test3.", systemImage: "folder.fill")
                        Label("O Pojarush não traz arquivos da Mojang: ele baixa o jogo da Mojang. É preciso ter o Minecraft: Java Edition.", systemImage: "info.circle.fill")
                    }
                    .font(.subheadline)
                    Button("Adicionar conta") {
                        openAccounts()
                    }
                    .buttonStyle(.borderedProminent)
                    .controlSize(.large)
                    Button("Pular por enquanto") {
                        settingsStore.settings.onboardingDone = true
                    }
                    .buttonStyle(.borderless)
                }
                .padding(20)
                .frame(maxWidth: .infinity, alignment: .leading)
            }
            .background(Theme.background.ignoresSafeArea())
            .navigationTitle("Primeira vez")
            .navigationBarTitleDisplayMode(.inline)
        }
    }
}
