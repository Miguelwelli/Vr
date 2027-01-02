import SwiftUI
import UIKit

/// MG Horizon's own visual language, layered on top of the launcher's shared `Theme`.
///
/// The design is a dark, premium purple with a gold "black hole" accent. These tokens
/// are the only place the purple/gold palette lives, so every MG Horizon screen reads
/// from the same source and a future palette change touches one file.
enum MGHorizon {
    // MARK: - Background & surfaces (dark purple)

    /// The deepest background: near-black with a violet tint.
    static let void = Color(hex: 0x0A0612)
    /// The page background behind content: a dark purple.
    static let abyss = Color(hex: 0x120A22)
    /// A raised surface (cards, dock): a touch lighter than the page.
    static let surface = Color(hex: 0x1B1230)
    /// A sunken surface (inputs, inactive rows).
    static let surfaceSunken = Color(hex: 0x100919)
    /// A hairline border on glass surfaces.
    static let border = Color(hex: 0x2E2148).opacity(0.7)

    // MARK: - Accent (gold "black hole")

    /// The gold accent: the "black hole" signature and the active dock item.
    static let gold = Color(hex: 0xE8B34A)
    /// A brighter gold for text and highlights on dark.
    static let goldBright = Color(hex: 0xF4C869)
    /// A soft gold glow.
    static let goldGlow = Color(hex: 0xE8B34A).opacity(0.28)

    // MARK: - Purple accent (interactive, secondary)

    /// The purple used for emphasis and the active state's companion.
    static let royal = Color(hex: 0x7B3FE4)
    /// A lighter royal for gradients.
    static let royalLight = Color(hex: 0x9B5CF0)

    // MARK: - Text

    static let text = Color(hex: 0xF3EEFB)
    static let textMuted = Color(hex: 0xA99CC4)
    static let textFaint = Color(hex: 0x6E5E8E)

    // MARK: - Semantic

    static let ready = Color(hex: 0x4ADE80)
    static let warn = Color(hex: 0xFBBF24)
    static let danger = Color(hex: 0xF87171)

    /// The gradient behind the hero: deep purple rising to a violet glow.
    static var heroGradient: LinearGradient {
        LinearGradient(colors: [MGHorizon.void, MGHorizon.abyss, MGHorizon.royal.opacity(0.25)],
                       startPoint: .top, endPoint: .bottom)
    }

    /// The gold radial glow used behind the "black hole" motif.
    static var goldGlowGradient: RadialGradient {
        RadialGradient(colors: [MGHorizon.gold.opacity(0.55), MGHorizon.gold.opacity(0.12), .clear],
                       center: .center, startRadius: 4, endRadius: 160)
    }
}

extension View {
    /// The MG Horizon card: a dark-purple raised surface with a hairline border.
    func mgCard(radius: CGFloat = 16) -> some View {
        background(MGHorizon.surface, in: RoundedRectangle(cornerRadius: radius, style: .continuous))
            .overlay(RoundedRectangle(cornerRadius: radius, style: .continuous).strokeBorder(MGHorizon.border))
    }

    /// A glass surface tuned for the dark purple background.
    @ViewBuilder
    func mgGlass(radius: CGFloat = 16) -> some View {
        if #available(iOS 26.0, *) {
            glassEffect(.regular, in: .rect(cornerRadius: radius))
        } else {
            background(.ultraThinMaterial, in: RoundedRectangle(cornerRadius: radius, style: .continuous))
        }
    }

    /// The primary gold action button.
    @ViewBuilder
    func mgPrimary() -> some View {
        if #available(iOS 26.0, *) {
            buttonStyle(.glassProminent).tint(MGHorizon.gold)
        } else {
            buttonStyle(.borderedProminent).tint(MGHorizon.gold)
        }
    }

    /// A secondary purple action button.
    @ViewBuilder
    func mgSecondary() -> some View {
        if #available(iOS 26.0, *) {
            buttonStyle(.glass).tint(MGHorizon.royal)
        } else {
            buttonStyle(.bordered).tint(MGHorizon.royal)
        }
    }
}

/// The blocky hooded character from the design: a pixel-art figure in a black/purple
/// hoodie, drawn with rectangles so it needs no bundled artwork. Used as the hero
/// motif on the Início screen.
struct MGCharacter: View {
    var body: some View {
        // A simple blocky hooded figure: head, hood, body, arms.
        ZStack {
            // Body / hoodie
            RoundedRectangle(cornerRadius: 6)
                .fill(Color(hex: 0x1A1226))
                .frame(width: 56, height: 72)
            // Hood
            RoundedRectangle(cornerRadius: 10)
                .fill(Color(hex: 0x241634))
                .frame(width: 48, height: 40)
                .position(x: 0, y: -44)
            // Face shadow
            RoundedRectangle(cornerRadius: 6)
                .fill(Color(hex: 0x0A0612))
                .frame(width: 30, height: 16)
                .position(x: 0, y: -42)
            // Gold rim light on the hood edge
            RoundedRectangle(cornerRadius: 10)
                .stroke(MGHorizon.gold.opacity(0.5), lineWidth: 2)
                .frame(width: 48, height: 40)
                .position(x: 0, y: -44)
        }
        .accessibilityHidden(true)
    }
}

/// The gold "black hole" motif: a radial glow with a dark core, the design's signature.
struct MGBlackHole: View {
    var size: CGFloat = 220
    var body: some View {
        ZStack {
            Circle().fill(MGHorizon.goldGlowGradient).frame(width: size, height: size)
            Circle().fill(MGHorizon.void)
                .frame(width: size * 0.34, height: size * 0.34)
                .overlay(Circle().stroke(MGHorizon.gold.opacity(0.6), lineWidth: 2))
            // A thin ring to read as a swirl.
            Circle()
                .stroke(MGHorizon.goldBright.opacity(0.35), style: StrokeStyle(lineWidth: 1.5))
                .frame(width: size * 0.5, height: size * 0.5)
        }
        .accessibilityHidden(true)
    }
}
