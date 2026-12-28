import SwiftUI

// Pojarush_Test3 for iOS — a recreation of the Android launcher
// (https://github.com/WandersTest3/Pojarush_Test3) for iPhone/iPad (.ipa):
// SwiftUI shell, portable Rust core (PojarushCore.xcframework), files in
// Documents/Pojarush_Test3 (visible in the Files app).
@main
struct PojarushIOSApp: App {
    @StateObject private var accounts = AccountStore()
    @StateObject private var settings = SettingsStore()

    var body: some Scene {
        WindowGroup {
            RootView()
                .environmentObject(accounts)
                .environmentObject(settings)
                .tint(accentColor)
                .preferredColorScheme(.dark)
        }
    }

    private var accentColor: Color {
        switch settings.settings.accentName {
        case "blue": return .blue
        case "orange": return .orange
        case "purple": return .purple
        case "pink": return .pink
        default: return .green
        }
    }
}

// Shared visual language: dark glass cards over a green-tinted backdrop,
// echoing the Android app's theme without copying its assets.
enum Theme {
    static var background: LinearGradient {
        LinearGradient(
            colors: [Color(red: 0.05, green: 0.10, blue: 0.05), Color(red: 0.03, green: 0.05, blue: 0.08)],
            startPoint: .topLeading,
            endPoint: .bottomTrailing
        )
    }
}

extension View {
    func pojarushCard() -> some View {
        self
            .padding(14)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(.ultraThinMaterial, in: RoundedRectangle(cornerRadius: 18, style: .continuous))
            .overlay(
                RoundedRectangle(cornerRadius: 18, style: .continuous)
                    .strokeBorder(.white.opacity(0.12), lineWidth: 1)
            )
    }

    func cardTitle(_ text: String) -> some View {
        Text(text)
            .font(.headline)
            .padding(.bottom, 4)
    }
}
