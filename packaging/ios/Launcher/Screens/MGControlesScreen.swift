import SwiftUI

/// The Controles e HUDs screen: the touch controls (reusing the existing
/// `TouchControlsSettings`) and the HUD's normal/simple switch.
///
/// The touch-control toggles are fully functional (they write the real touch
/// preferences). The "HUD simples" switch persists a real launch preference but the
/// engine-side rendering of a simplified HUD is not wired yet, so it is clearly flagged
/// here as pending — not a fake toggle pretending to work.
struct MGControlesScreen: View {
    @EnvironmentObject private var store: LauncherStore

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Controles e HUDs")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("Controles de toque e a interface sobre o jogo.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                .padding(.top, 4)

                hudCard
                controlsCard
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
    }

    private var hudCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("HUD")
                .font(.caption.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            Picker("Versão do HUD", selection: $store.settings.simpleHUD) {
                Text("Normal").tag(false)
                Text("Simples").tag(true)
            }
            .pickerStyle(.segmented)
            .tint(MGHorizon.gold)
            Label("A renderização do HUD simples no motor ainda não está conectada; esta preferência é salva e será aplicada quando o motor a suporte.",
                  systemImage: "exclamationmark.triangle")
                .font(.caption)
                .foregroundStyle(MGHorizon.warn)
                .fixedSize(horizontal: false, vertical: true)
        }
        .padding(16)
        .mgCard()
    }

    private var controlsCard: some View {
        VStack(alignment: .leading, spacing: 14) {
            Text("Controles de toque")
                .font(.caption.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            // The real, working touch-control preferences.
            Text("Sprint por toggle")
                .font(.subheadline.weight(.semibold))
                .foregroundStyle(MGHorizon.text)
            Toggle("Ativar sprint por toggle", isOn: $store.settings.toggleSprint)
                .tint(MGHorizon.gold)
            Text("Altura da hotbar")
                .font(.subheadline.weight(.semibold))
                .foregroundStyle(MGHorizon.text)
            Slider(value: $store.settings.hotbarOffset, in: 0...60, step: 4) {
                Text("Altura da hotbar")
            }
            Text("+\(Int(store.settings.hotbarOffset)) pt")
                .font(.caption.weight(.semibold))
                .foregroundStyle(MGHorizon.gold)
            Text("Haptics")
                .font(.subheadline.weight(.semibold))
                .foregroundStyle(MGHorizon.text)
            Toggle("Haptics", isOn: $store.settings.hapticsEnabled)
                .tint(MGHorizon.gold)
            // Full touch-control editor, the same one the game's own settings use.
            Button { presentTouchEditor() } label: {
                Label("Editar disposição dos botões", systemImage: "hand.draw")
                    .font(.subheadline.weight(.semibold))
                    .foregroundStyle(MGHorizon.gold)
                    .frame(maxWidth: .infinity, minHeight: 44)
                    .mgGlass(radius: 12)
            }
            .buttonStyle(.plain)
        }
        .padding(16)
        .mgCard()
    }
}
