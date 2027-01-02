import SwiftUI

/// The Gráficos screen: render distance, quality, shadows, clouds, particles and FPS.
/// It drives the game's own options through the existing `GameOptions` (which reads
/// `options-get` and writes `options-set`), so every change applies at once and is
/// saved by the engine — a real control, not a local-only toggle.
struct MGGraficosScreen: View {
    @StateObject private var options = GameOptions()
    @State private var error: String?

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Gráficos")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("Distância, qualidade, sombras, nuvens, partículas e FPS do jogo.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                .padding(.top, 4)

                if options.loading {
                    ProgressView("Carregando opções…").padding(20)
                } else if let issue = options.issue {
                    EmptyNote(icon: "exclamationmark.triangle", text: issue)
                    Button { Task { await options.load() } } label: {
                        Label("Tentar novamente", systemImage: "arrow.clockwise")
                            .foregroundStyle(MGHorizon.gold)
                    }
                    .buttonStyle(.plain)
                } else {
                    let video = options.options.filter { isVideoKey($0.key) }
                    ForEach(Array(video.keys), id: \.self) { key in
                        if let option = options.options[key] {
                            OptionRow(key: key, option: option) { value in
                                Task {
                                    if let err = await options.set(key, value) {
                                        error = err
                                    }
                                }
                            }
                        }
                    }
                }
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
        .alert("Gráficos", isPresented: Binding(get: { error != nil }, set: { if !$0 { error = nil } })) {
            Button("OK", role: .cancel) {}
        } message: { Text(error ?? "") }
        .task { await options.load() }
    }

    /// The option keys the Gráficos screen shows (the game's Video group, minus the
    /// ones the design leaves to other screens).
    private func isVideoKey(_ key: String) -> Bool {
        ["graphicsPreset", "renderDistance", "simulationDistance", "maxFps",
         "particles", "renderClouds", "entityShadows"].contains(key)
    }
}

/// One video option, rendered as the right control for its type: a slider for numbers,
/// a toggle for booleans, a picker for named choices. The parent owns the `GameOptions`
/// and the set call; this row only renders the current value and calls `onSet`.
private struct OptionRow: View {
    let key: String
    let option: GameOption
    let onSet: (String) -> Void
    @State private var number: Double

    init(key: String, option: GameOption, onSet: @escaping (String) -> Void) {
        self.key = key
        self.option = option
        self.onSet = onSet
        self._number = State(initialValue: option.number)
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            Text(title).font(.subheadline.weight(.semibold)).foregroundStyle(MGHorizon.text)
            control
        }
        .padding(14)
        .mgCard(radius: 14)
        .onChange(of: option.number) { newValue in
            // The engine's value changed elsewhere; keep the local slider in step.
            number = newValue
        }
    }

    private var title: String {
        switch key {
        case "graphicsPreset": return "Qualidade"
        case "renderDistance": return "Distância de renderização"
        case "simulationDistance": return "Distância de simulação"
        case "maxFps": return "FPS máximo"
        case "particles": return "Partículas"
        case "renderClouds": return "Nuvens"
        case "entityShadows": return "Sombras"
        default: return key
        }
    }

    @ViewBuilder private var control: some View {
        if option.choices.isEmpty, let min = option.min, let max = option.max {
            Slider(value: $number, in: min...max, step: option.step ?? 1) {
                Text(title)
            }
            .tint(MGHorizon.gold)
            .onChange(of: number) { newValue in
                // Write the chosen value through the engine, formatted per key.
                onSet(String(Int(newValue)))
            }
            Text(format(number))
                .font(.caption.weight(.semibold))
                .foregroundStyle(MGHorizon.gold)
        } else if let choices = option.choices, !choices.isEmpty {
            Picker(title, selection: Binding(
                get: { option.text },
                set: { onSet($0) }
            )) {
                ForEach(choices, id: \.self) { Text($0).tag($0) }
            }
            .pickerStyle(.segmented)
            .tint(MGHorizon.gold)
        } else {
            Toggle(title, isOn: Binding(
                get: { option.flag },
                set: { onSet($0 ? "true" : "false") }
            ))
            .tint(MGHorizon.gold)
        }
    }

    private func format(_ value: Double) -> String {
        switch key {
        case "renderDistance": return "\(Int(value)) chunks"
        case "simulationDistance": return "\(Int(value)) chunks"
        case "maxFps": return value >= 260 ? "Sem limite" : "\(Int(value)) fps"
        default: return "\(Int(value))"
        }
    }
}
