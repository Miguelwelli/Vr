import SwiftUI
import UIKit

/// The launcher's wallpaper: the generated MG Horizon wallpaper, full-bleed behind
/// every screen. It is a real bundled image asset, not a fake screenshot — the
/// dock, top bar and content sit on top of it. Falls back to a purple gradient if the
/// asset is ever missing, so the launcher never renders blank.
struct MGBackground: View {
    @MainActor private static let image: UIImage? = Kit.bundle
        .url(forResource: "mg-horizon-wallpaper", withExtension: "png")
        .flatMap { UIImage(contentsOfFile: $0.path) }

    var body: some View {
        ZStack {
            if let image = Self.image {
                Image(uiImage: image).resizable().scaledToFill()
            } else {
                MGHorizon.heroGradient.ignoresSafeArea()
            }
            // A translucent wash so the wallpaper reads as a backdrop and content stays legible.
            MGHorizon.void.opacity(0.32).ignoresSafeArea()
        }
        .clipped()
        .ignoresSafeArea()
        .accessibilityHidden(true)
    }
}
