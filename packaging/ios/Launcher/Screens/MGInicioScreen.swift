import SwiftUI

/// The Início screen: the version, the signed-in account, and the Jogar button. It is
/// the launcher's home. The Jogar button calls the existing `LauncherStore.launch()`,
/// which hands the session to the engine and shows the loading screen. Everything here
/// is a real, working control wired to the existing launch path.
struct MGInicioScreen: View {
    @EnvironmentObject private var store: LauncherStore
    @EnvironmentObject private var accounts: AccountStore
    @EnvironmentObject private var addons: AddonStore

    var body: some View {
        ScrollView {
            VStack(spacing: 20) {
                hero
                accountCard
                playCard
                versionFooter
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
    }

    // MARK: - Hero

    private var hero: some View {
        ZStack(alignment: .topTrailing) {
            MGBlackHole(size: 200)
                .frame(maxWidth: .infinity, maxHeight: 260, alignment: .topLeading)
                .opacity(0.9)
            VStack(alignment: .leading, spacing: 10) {
                Text("Horizon")
                    .font(.system(size: 52, weight: .bold, design: .rounded))
                    .tracking(-1.2)
                    .foregroundStyle(MGHorizon.text)
                Text("Minecraft · \(store.game?.id ?? "26.3")")
                    .font(.subheadline.weight(.semibold))
                    .foregroundStyle(MGHorizon.gold)
            }
            .frame(maxWidth: .infinity, alignment: .leading)
            .padding(20)
        }
        .frame(height: 260)
        .mgGlass(radius: 20)
    }

    // MARK: - Account

    private var accountCard: some View {
        HStack(spacing: 14) {
            if let account = accounts.selected {
                PlayerHead(url: account.skinURL, size: 44)
                VStack(alignment: .leading, spacing: 2) {
                    Text(account.name).font(.headline).foregroundStyle(MGHorizon.text)
                    Text("Conta Microsoft")
                        .font(.caption).foregroundStyle(MGHorizon.textMuted)
                }
            } else {
                Image(systemName: "person.crop.circle.badge.questionmark")
                    .font(.title2)
                    .foregroundStyle(MGHorizon.textFaint)
                VStack(alignment: .leading, spacing: 2) {
                    Text("Sem conta")
                        .font(.headline).foregroundStyle(MGHorizon.text)
                    Text("Toque em Contas para entrar")
                        .font(.caption).foregroundStyle(MGHorizon.textMuted)
                }
            }
            Spacer()
            Image(systemName: "chevron.right")
                .font(.caption.weight(.semibold))
                .foregroundStyle(MGHorizon.textFaint)
        }
        .padding(16)
        .mgCard()
    }

    // MARK: - Play

    private var playCard: some View {
        VStack(spacing: 14) {
            Button {
                Haptics.launch()
                Task { await store.launch() }
            } label: {
                Label("Jogar", systemImage: "play.fill")
                    .font(.system(size: 20, weight: .bold))
                    .foregroundStyle(MGHorizon.void)
                    .frame(maxWidth: .infinity, minHeight: 56)
                    .background(
                        LinearGradient(colors: [MGHorizon.goldBright, MGHorizon.gold],
                                       startPoint: .leading, endPoint: .trailing),
                        in: Capsule()
                    )
            }
            .buttonStyle(.plain)

            switch store.install {
            case .downloading, .decrypting, .verifying:
                HStack(spacing: 10) {
                    ProgressView(value: store.install?.fraction ?? 0).tint(MGHorizon.gold)
                    Text(store.install?.fraction ?? 0, format: .percent.precision(.fractionLength(0)))
                        .monospacedDigit()
                        .foregroundStyle(MGHorizon.textMuted)
                }
            case .failed(let message):
                Label(message, systemImage: "exclamationmark.triangle")
                    .font(.caption).foregroundStyle(MGHorizon.danger)
            case nil:
                if let game = store.game, !game.installed {
                    Button {
                        Task { store.installGame() }
                    } label: {
                        Label("Baixar jogo · \(game.downloadSize.byteString)", systemImage: "arrow.down.circle")
                            .font(.subheadline.weight(.semibold))
                            .foregroundStyle(MGHorizon.gold)
                    }
                    .buttonStyle(.plain)
                } else if store.game?.installed == true {
                    Label("Pronto para jogar", systemImage: "checkmark.circle.fill")
                        .font(.subheadline.weight(.medium))
                        .foregroundStyle(MGHorizon.ready)
                }
            }
        }
        .padding(16)
        .mgCard()
    }

    // MARK: - Footer

    private var versionFooter: some View {
        HStack {
            Label("\(addons.installed.count) adicionais", systemImage: "puzzlepiece")
                .font(.caption).foregroundStyle(MGHorizon.textMuted)
            Spacer()
            Text("Horizon \(store.game?.id ?? "26.3")")
                .font(.caption.weight(.semibold))
                .foregroundStyle(MGHorizon.textFaint)
        }
    }
}
