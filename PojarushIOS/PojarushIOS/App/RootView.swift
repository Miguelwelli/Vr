import SwiftUI

// Root shell: the Rust/Java area switch at the top (one tap apart, like the
// Android app), the section tabs below (Jogar, Controles, Mouse, Pacotes,
// Gráficos, Música, Interface, Outros) and the profile button at the top
// right. The first-run onboarding opens when there is no account yet.
struct RootView: View {
    @EnvironmentObject var accounts: AccountStore
    @EnvironmentObject var settingsStore: SettingsStore
    @State private var section: Section = .home
    @State private var accountsOpen = false
    @State private var onboardingOpen = false

    var body: some View {
        ZStack {
            Theme.background.ignoresSafeArea()

            VStack(spacing: 0) {
                header
                TabView(selection: $section) {
                    PlayView()
                        .tag(Section.home)
                    ControlsView()
                        .tag(Section.controls)
                    MouseView()
                        .tag(Section.mouse)
                    PacksView()
                        .tag(Section.packs)
                    GraphicsView()
                        .tag(Section.graphics)
                    MusicView()
                        .tag(Section.music)
                    InterfaceView()
                        .tag(Section.interface)
                    OthersView()
                        .tag(Section.others)
                }
                .tabViewStyle(.page(indexDisplayMode: .never))
                .animation(.easeInOut(duration: 0.18), value: section)

                // Tab bar (labels always visible; the Android app docks its
                // sections the same way). Doubles as the page switcher.
                HStack(spacing: 0) {
                    ForEach(Section.allCases) { item in
                        Button {
                            section = item
                        } label: {
                            VStack(spacing: 3) {
                                Image(systemName: item.systemImage)
                                    .font(.system(size: 19, weight: .semibold))
                                Text(item.title)
                                    .font(.system(size: 10, weight: .semibold))
                                    .lineLimit(1)
                            }
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 7)
                            .foregroundStyle(section == item ? Color.accentColor : Color.secondary)
                        }
                        .buttonStyle(.plain)
                    }
                }
                .background(.ultraThinMaterial)
            }
        }
        .sheet(isPresented: $accountsOpen) {
            NavigationStack {
                AccountsView()
            }
        }
        .onAppear {
            if !settingsStore.settings.onboardingDone && accounts.active == nil {
                onboardingOpen = true
            }
        }
        .sheet(isPresented: $onboardingOpen, onDismiss: {
            settingsStore.settings.onboardingDone = true
        }) {
            OnboardingView(openAccounts: {
                onboardingOpen = false
                accountsOpen = true
            })
        }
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
                .padding(.horizontal, 10)
                .padding(.vertical, 6)
                .background(.ultraThinMaterial, in: Capsule())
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

// First-run tour: account first (everything else waits for a profile),
// then a note about where the files live. Skipping is one tap anywhere
// on the later pages, like the Android tour.
struct OnboardingView: View {
    var openAccounts: () -> Void
    @Environment(\.dismiss) private var dismiss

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
                    Button("Pular por enquanto") { dismiss() }
                        .buttonStyle(.borderless)
                }
                .padding(20)
                .frame(maxWidth: .infinity, alignment: .leading)
            }
            .navigationTitle("Primeira vez")
            .navigationBarTitleDisplayMode(.inline)
        }
    }
}
