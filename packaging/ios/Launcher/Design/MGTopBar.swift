import SwiftUI

/// The launcher's top bar, identical on every screen: the Horizon logo and the
/// current account on the left, the version ("Horizon 26.3") on the right. It sits
/// above the content and the dock stays below, so switching screens never moves it.
struct MGTopBar: View {
    @EnvironmentObject private var accounts: AccountStore
    let version: String

    var body: some View {
        HStack(spacing: 12) {
            // Logo + version lockup on the left.
            HStack(spacing: 8) {
                Kit.image("horizon-mark")
                    .resizable()
                    .renderingMode(.template)
                    .scaledToFit()
                    .frame(width: 26, height: 26)
                    .foregroundStyle(MGHorizon.gold)
                Text("Horizon")
                    .font(.system(.title3, design: .rounded).weight(.bold))
                    .foregroundStyle(MGHorizon.text)
            }

            Spacer(minLength: 8)

            // The account on the right, before the version.
            if let account = accounts.selected {
                HStack(spacing: 6) {
                    PlayerHead(url: account.skinURL, size: 20)
                    Text(account.name)
                        .font(.subheadline.weight(.semibold))
                        .foregroundStyle(MGHorizon.textMuted)
                        .lineLimit(1)
                }
            } else {
                Image(systemName: "person.crop.circle.badge.questionmark")
                    .foregroundStyle(MGHorizon.textFaint)
            }

            Text("Horizon \(version)")
                .font(.caption.weight(.semibold))
                .foregroundStyle(MGHorizon.gold)
                .padding(.horizontal, 8)
                .padding(.vertical, 3)
                .background(MGHorizon.goldGlow, in: Capsule())
        }
        .padding(.horizontal, 16)
        .padding(.vertical, 10)
        .background(MGHorizon.void.opacity(0.6))
        .overlay(BottomBorder().foregroundStyle(MGHorizon.border))
    }
}

/// A hairline separator along the bottom edge of the top bar.
private struct BottomBorder: Shape {
    func path(in rect: CGRect) -> Path {
        Path(rect: CGRect(x: rect.minX, y: rect.maxY - 0.5,
                          width: rect.width, height: 0.5))
    }
}
