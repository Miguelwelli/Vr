import SwiftUI

/// The "Carregando" screen shown the moment Jogar is tapped. It is full-screen with
/// no dock and no top bar, just the wallpaper behind a centered spinner and the
/// Horizon wordmark. The game starts under it; the engine's commit dismisses it.
struct MGLoadingScreen: View {
    var body: some View {
        ZStack {
            MGBackground()
            VStack(spacing: 24) {
                MGBlackHole(size: 96)
                Text("Horizon")
                    .font(.system(size: 40, weight: .bold, design: .rounded))
                    .tracking(-1)
                    .foregroundStyle(MGHorizon.text)
                ProgressView()
                    .controlSize(.large)
                    .tint(MGHorizon.gold)
                Text("Carregando")
                    .font(.subheadline.weight(.medium))
                    .foregroundStyle(MGHorizon.textMuted)
            }
        }
        .ignoresSafeArea()
    }
}
