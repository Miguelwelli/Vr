import SwiftUI

/// The Perfil screen: the signed-in player's profile, skin and cape, and achievements.
/// The profile and skin are real (from the existing `AccountStore`). Achievements have
/// no data source in the app yet, so that section is visual-only and clearly marked —
/// it is not a fake button pretending to fetch anything.
struct MGPerfilScreen: View {
    @EnvironmentObject private var accounts: AccountStore
    @EnvironmentObject private var addons: AddonStore

    var body: some View {
        ScrollView {
            VStack(spacing: 18) {
                if let account = accounts.selected {
                    profileCard(account)
                } else {
                    signedOut
                }
                inventoryCard
                achievementsCard
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
    }

    private var signedOut: some View {
        VStack(spacing: 12) {
            Image(systemName: "person.crop.circle.badge.questionmark")
                .font(.system(size: 36))
                .foregroundStyle(MGHorizon.textFaint)
            Text("Sem perfil")
                .font(.headline).foregroundStyle(MGHorizon.text)
            Text("Entre com uma conta em Contas para ver seu perfil, skin e conquistas.")
                .font(.subheadline).foregroundStyle(MGHorizon.textMuted)
                .multilineTextAlignment(.center)
        }
        .frame(maxWidth: .infinity)
        .padding(28)
        .mgCard()
    }

    private func profileCard(_ account: Account) -> some View {
        VStack(spacing: 16) {
            ZStack {
                MGBlackHole(size: 120)
                PlayerHead(url: account.skinURL, size: 88)
            }
            VStack(spacing: 4) {
                Text(account.name)
                    .font(.system(size: 24, weight: .bold, design: .rounded))
                    .foregroundStyle(MGHorizon.text)
                Text("Conta Microsoft · \(account.id)")
                    .font(.caption).foregroundStyle(MGHorizon.textMuted)
                    .monospacedDigit()
            }
            HStack(spacing: 20) {
                stat("Mods", "\(addons.installed.count)")
                stat("Conta", "Microsoft")
            }
        }
        .padding(20)
        .mgCard()
    }

    private func stat(_ label: String, _ value: String) -> some View {
        VStack(spacing: 2) {
            Text(value).font(.headline.weight(.bold)).foregroundStyle(MGHorizon.gold)
            Text(label).font(.caption).foregroundStyle(MGHorizon.textMuted)
        }
    }

    private var inventoryCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Skin e capa")
                .font(.subheadline.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            if let account = accounts.selected {
                HStack(spacing: 16) {
                    VStack(spacing: 6) {
                        PlayerHead(url: account.skinURL, size: 56)
                        Text("Skin")
                            .font(.caption).foregroundStyle(MGHorizon.textMuted)
                    }
                    VStack(spacing: 6) {
                        Image(systemName: "photo")
                            .font(.title2)
                            .foregroundStyle(MGHorizon.textFaint)
                        Text("Capa")
                            .font(.caption).foregroundStyle(MGHorizon.textMuted)
                    }
                }
            }
        }
        .padding(16)
        .mgCard()
    }

    // MARK: - Achievements (visual-only: no data source yet)

    private var achievementsCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("Conquistas")
                    .font(.subheadline.weight(.bold))
                    .foregroundStyle(MGHorizon.textMuted)
                Spacer()
                Label("Sob demanda", systemImage: "exclamationmark.triangle")
                    .font(.caption2.weight(.semibold))
                    .foregroundStyle(MGHorizon.warn)
            }
            Text("As conquistas do seu Horizon aparecem aqui quando houver uma fonte de dados no app. Esta seção é apenas visual por enquanto.")
                .font(.caption)
                .foregroundStyle(MGHorizon.textFaint)
                .fixedSize(horizontal: false, vertical: true)
            ForEach(Array(0..<3), id: \.self) { _ in
                HStack(spacing: 12) {
                    Image(systemName: "trophy")
                        .font(.title3)
                        .foregroundStyle(MGHorizon.textFaint.opacity(0.7))
                    Text("Conquista")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textFaint.opacity(0.7))
                    Spacer()
                }
                .padding(12)
                .mgCard(radius: 12)
            }
        }
        .padding(16)
        .mgCard()
    }
}
