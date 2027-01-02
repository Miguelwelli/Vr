import SwiftUI

/// The Ajustes screen: the launcher's settings hub. It links to the Gráficos,
/// Controles e HUDs and Desenvolvedor e Logs screens, and shows the device permissions
/// (camera + gyroscope, already working) and storage summary. Every control here is
/// wired to the existing `LauncherStore`, `DevicePermissions` and storage state.
struct MGAjustesScreen: View {
    @EnvironmentObject private var store: LauncherStore
    @EnvironmentObject private var addons: AddonStore
    @EnvironmentObject private var accounts: AccountStore
    @ObservedObject private var permissions = DevicePermissions.shared

    @State private var showGraphics = false
    @State private var showControls = false
    @State private var showDeveloper = false

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Ajustes")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("Ajustes do launcher e do jogo.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                .padding(.top, 4)

                group("Jogo") {
                    navRow("Gráficos", "display.2.fill", show: $showGraphics)
                    navRow("Controles e HUDs", "hand.draw.fill", show: $showControls)
                }

                group("Dispositivo") {
                    permissionRow(.camera, status: permissions.camera)
                    permissionRow(.motion, status: permissions.motion)
                    Button { permissions.openSystemSettings() } label: {
                        Label("Abrir Ajustes do sistema", systemImage: "gearshape")
                            .font(.subheadline.weight(.semibold))
                            .foregroundStyle(MGHorizon.textMuted)
                            .frame(maxWidth: .infinity)
                    }
                    .buttonStyle(.plain)
                    .padding(.top, 4)
                }

                group("Lançador") {
                    resolutionRow
                    storageRow
                }

                group("Desenvolvedor") {
                    navRow("Desenvolvedor e logs", "terminal", show: $showDeveloper)
                }
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
        .sheet(isPresented: $showGraphics) { MGGraficosScreen() }
        .sheet(isPresented: $showControls) { MGControlesScreen() }
        .sheet(isPresented: $showDeveloper) { MGDesenvolvedorScreen() }
        .onAppear { permissions.refresh() }
    }

    private func group(_ title: String, @ViewBuilder content: () -> some View) -> some View {
        VStack(alignment: .leading, spacing: 10) {
            Text(title)
                .font(.caption.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            content()
        }
        .padding(16)
        .mgCard()
    }

    private func navRow(_ title: String, _ icon: String, show: Binding<Bool>) -> some View {
        Button { Haptics.tap(); show.wrappedValue = true } label: {
            HStack(spacing: 12) {
                Image(systemName: icon)
                    .font(.title3)
                    .foregroundStyle(MGHorizon.gold)
                Text(title).font(.subheadline.weight(.semibold)).foregroundStyle(MGHorizon.text)
                Spacer()
                Image(systemName: "chevron.right")
                    .font(.caption.weight(.semibold))
                    .foregroundStyle(MGHorizon.textFaint)
            }
            .padding(.vertical, 4)
        }
        .buttonStyle(.plain)
    }

    private func permissionRow(_ kind: DevicePermissions.Kind, status: DevicePermissions.Status) -> some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack {
                Image(systemName: kind == .camera ? "video.fill" : "gauge.with.dots.needle.33percent")
                    .font(.title3)
                    .foregroundStyle(status == .authorized ? MGHorizon.ready : MGHorizon.textMuted)
                Text(kind == .camera ? "Câmera" : "Giroscópio")
                    .font(.subheadline.weight(.semibold))
                    .foregroundStyle(MGHorizon.text)
                Spacer()
                Text(status.label)
                    .font(.caption.weight(.semibold))
                    .foregroundStyle(status == .authorized ? MGHorizon.ready : (status == .notDetermined ? MGHorizon.textMuted : MGHorizon.warn))
            }
            Button { Task { await permissions.request(kind) } } label: {
                Label("Permitir", systemImage: "lock.open")
                    .font(.caption.weight(.semibold))
                    .foregroundStyle(MGHorizon.gold)
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 6)
            }
            .buttonStyle(.plain)
            .disabled(status == .authorized)
        }
    }

    private var resolutionRow: some View {
        VStack(alignment: .leading, spacing: 8) {
            LabeledContent("Resolução") {
                Text(store.settings.resolutionScale, format: .percent.precision(.fractionLength(0)))
                    .monospacedDigit()
                    .foregroundStyle(MGHorizon.gold)
            }
            Slider(value: $store.settings.resolutionScale, in: 0.5...1, step: 0.05) {
                Text("Resolução")
            } minimumValueLabel: { Image(systemName: "tortoise") }
            maximumValueLabel: { Image(systemName: "sparkles") }
            LabeledContent("Taxa de quadros") {
                Text("\(store.settings.frameRate) fps")
                    .monospacedDigit()
                    .foregroundStyle(MGHorizon.gold)
            }
            Picker("Quadros", selection: $store.settings.frameRate) {
                Text("30 fps").tag(30)
                Text("60 fps").tag(60)
                Text("120 fps").tag(120)
            }
            .pickerStyle(.segmented)
        }
    }

    private var storageRow: some View {
        VStack(alignment: .leading, spacing: 8) {
            LabeledContent("Jogo") {
                Text(store.game?.installed == true ? (store.game?.downloadSize ?? 0).byteString : "Não baixado")
                    .foregroundStyle(MGHorizon.textMuted)
            }
            LabeledContent("Adicionais") {
                Text("\(addons.installed.count)")
                    .foregroundStyle(MGHorizon.textMuted)
            }
        }
    }
}
