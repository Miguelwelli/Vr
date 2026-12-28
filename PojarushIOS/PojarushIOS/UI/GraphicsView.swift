import SwiftUI
import UIKit

// Graphics page: resolution (percent or fixed), rendering API, V-Sync,
// fast cores and the Java RAM limit — the same knobs as the Android app,
// with iOS realities noted (Metal is the native API; Vulkan goes through
// MoltenVK in the engine port; the system caps per-app memory).
struct GraphicsView: View {
    @EnvironmentObject var settingsStore: SettingsStore
    @State private var fixedMode = false
    @State private var fixedWidth: Double = 1920
    @State private var fixedHeight: Double = 1080

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                resolutionCard
                apiCard
                memoryCard
            }
            .padding(16)
            .frame(maxWidth: 820, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
    }

    private var resolutionCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Resolução").cardTitle("Resolução")
            Picker("Modo", selection: $fixedMode) {
                Text("Porcentagem").tag(false)
                Text("Resolução fixa").tag(true)
            }
            .pickerStyle(.segmented)

            if fixedMode {
                sliderRow("Largura", value: $fixedWidth, range: 480...2560, step: 10, format: "%.0f px")
                sliderRow("Altura", value: $fixedHeight, range: 320...1920, step: 10, format: "%.0f px")
                Text("Se a proporção não for a da tela, o jogo estica para encaixar. Resoluções mais quadradas esticam os lados (ex.: 1920×1280 em tela Full HD).")
                    .font(.caption).foregroundStyle(.secondary)
            } else {
                HStack {
                    Text("Porcentagem").font(.subheadline.weight(.semibold))
                    Spacer()
                    Text("\(Int(settingsStore.settings.resolutionPercent))%").monospacedDigit().foregroundStyle(.secondary)
                }
                Slider(value: $settingsStore.settings.resolutionPercent, in: 50...200, step: 5)
                Text("Tela: \(Int(UIScreen.main.bounds.width)) × \(Int(UIScreen.main.bounds.height)) pt · o jogo renderiza em \(renderedWidth) × \(renderedHeight)")
                    .font(.caption).foregroundStyle(.secondary)
            }
        }
        .pojarushCard()
    }

    private var renderedWidth: Int { Int(UIScreen.main.bounds.width * settingsStore.settings.resolutionPercent / 100) }
    private var renderedHeight: Int { Int(UIScreen.main.bounds.height * settingsStore.settings.resolutionPercent / 100) }

    private var apiCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Renderização").cardTitle("Renderização")
            Picker("API gráfica", selection: $settingsStore.settings.graphicsAPI) {
                Text("Metal").tag("Metal")
                Text("Vulkan (MoltenVK)").tag("Vulkan")
                Text("OpenGL ES").tag("OpenGL ES")
            }
            .pickerStyle(.segmented)
            Text(apiNote)
                .font(.caption).foregroundStyle(.secondary)
            Toggle("V-Sync", isOn: $settingsStore.settings.vsync)
            Toggle("Usar os núcleos rápidos", isOn: $settingsStore.settings.fastCores)
            Text("No iOS, vários núcleos rápidos ajudam o mundo a carregar; o sistema pode limitar threads em segundo plano.")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private var apiNote: String {
        switch settingsStore.settings.graphicsAPI {
        case "Vulkan":
            return "Vulkan no iOS roda traduzido pelo MoltenVK dentro do motor do jogo (o Horizon já usa wgpu com backend Metal/Vulkan). Drivers externos estilo Turnip são um conceito Android e não se aplicam aqui."
        case "OpenGL ES":
            return "OpenGL ES está depreciado no iOS e limitado; fica para provedores/bridges que ainda o usam."
        default:
            return "Metal é a API nativa do iOS e o caminho padrão do motor Horizon (wgpu/Metal)."
        }
    }

    private var memoryCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Memória RAM (Java)").cardTitle("Memória RAM (Java)")
            Text("O Horizon em Rust é código nativo: não tem heap Java. Este limite vale para a JVM da área Java quando ela estiver embutida.")
                .font(.caption).foregroundStyle(.secondary)
            Text("RAM do aparelho: \(Format.megabytes(Int64(ProcessInfo.processInfo.physicalMemory)))")
                .font(.subheadline)
            Picker("Limite", selection: Binding(
                get: { settingsStore.settings.ramMB },
                set: { settingsStore.settings.ramMB = $0 }
            )) {
                Text("Automático").tag(0)
                Text("1024 MB").tag(1024)
                Text("2048 MB").tag(2048)
                Text("3072 MB").tag(3072)
                Text("4096 MB").tag(4096)
            }
            .pickerStyle(.segmented)
            if settingsStore.settings.ramMB == 0 {
                Text("Automático: limites do próprio jogo conforme a etapa. No iOS o sistema mata apps que passam do orçamento de memória — valores altos podem gerar encerramentos.")
                    .font(.caption).foregroundStyle(.secondary)
            }
        }
        .pojarushCard()
    }

    private func sliderRow(_ title: String, value: Binding<Double>, range: ClosedRange<Double>, step: Double, format: String) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            HStack {
                Text(title).font(.subheadline.weight(.semibold))
                Spacer()
                Text(String(format: format, value.wrappedValue)).monospacedDigit().foregroundStyle(.secondary)
            }
            Slider(value: value, in: range, step: step)
        }
    }
}
