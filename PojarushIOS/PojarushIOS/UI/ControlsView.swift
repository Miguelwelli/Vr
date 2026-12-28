import SwiftUI
import UniformTypeIdentifiers

// Controls page: layout picker, the same sliders the Android app offers
// (opacity, size, camera sensitivity, long-press, tap-to-use, vibrate),
// a button list editor (text, position, visibility, actions count),
// import/export of .json layouts, and save/delete.
struct ControlsView: View {
    @EnvironmentObject var settingsStore: SettingsStore
    @State private var draft: ControlLayout = DefaultLayouts.pojarushPhone
    @State private var statusText: String?
    @State private var importing = false
    @State private var newName = ""
    @State private var creatingName = false

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                layoutCard
                slidersCard
                buttonsCard
                importCard
                if let statusText {
                    Text(statusText).font(.subheadline).foregroundStyle(.secondary).pojarushCard()
                }
            }
            .padding(16)
            .frame(maxWidth: 820, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .onAppear {
            if let active = settingsStore.activeLayout { draft = active }
        }
        .fileImporter(isPresented: $importing, allowedContentTypes: [.json]) { result in
            handleImport(result)
        }
        .alert("Novo layout", isPresented: $creatingName) {
            TextField("Nome", text: $newName)
            Button("Criar") {
                draft = DefaultLayouts.make(name: newName.isEmpty ? "Layout" : newName, author: "", description: "", tablet: false)
                settingsStore.saveLayout(draft)
                settingsStore.activeLayoutName = draft.name
                statusText = "Layout '\(draft.name)' criado."
            }
            Button("Cancelar", role: .cancel) {}
        }
    }

    private var layoutCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Layout").cardTitle("Layout")
            Picker("Layout", selection: Binding(
                get: { settingsStore.activeLayoutName },
                set: { name in
                    settingsStore.activeLayoutName = name
                    if let found = settingsStore.layouts.first(where: { $0.name == name }) { draft = found }
                }
            )) {
                ForEach(settingsStore.layouts) { layout in
                    Text(layout.name).tag(layout.name)
                }
            }
            .pickerStyle(.menu)

            if let info = draft.info {
                Text("\(info.author ?? "") · \(info.description ?? "")")
                    .font(.caption).foregroundStyle(.secondary)
            }

            HStack(spacing: 10) {
                Button("Novo") { newName = ""; creatingName = true }
                    .buttonStyle(.bordered)
                Button("Salvar") {
                    settingsStore.saveLayout(draft)
                    statusText = "Layout salvo: \(draft.name)"
                }
                .buttonStyle(.borderedProminent)
                Button("Apagar", role: .destructive) {
                    settingsStore.deleteLayout(named: draft.name)
                    if let first = settingsStore.layouts.first { draft = first }
                    statusText = "Layout apagado."
                }
                .buttonStyle(.bordered)
            }
            Text("Arquivos de layout são lidos de Pojarush_Test3/controls (mesmo formato .json do Android). Layouts de outros launchers Android chegam por Importar e são validados no núcleo Rust.")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private var slidersCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Ajustes dos botões").cardTitle("Ajustes dos botões")
            sliderRow("Opacidade dos botões", value: $settingsStore.settings.controlsOpacity, range: 0.2...1.0, format: "%.0f%%") { Double(Int($0 * 100)) }
            sliderRow("Tamanho dos botões", value: $settingsStore.settings.buttonScale, range: 0.6...1.8, format: "%.1fx") { $0 }
            sliderRow("Sensibilidade da câmera", value: $settingsStore.settings.cameraSensitivity, range: 0.3...2.5, format: "%.1fx") { $0 }
            sliderRow("Tempo segurando para quebrar blocos", value: $settingsStore.settings.longPressBreakSeconds, range: 0.05...0.8, format: "%.2fs") { $0 }
            Toggle("Toque rápido usa / coloca", isOn: $settingsStore.settings.tapToUse)
            Toggle("Vibrar ao tocar nos botões", isOn: $settingsStore.settings.vibrateOnTouch)
        }
        .pojarushCard()
    }

    private func sliderRow(_ title: String, value: Binding<Double>, range: ClosedRange<Double>, format: String, display: (Double) -> Double) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            HStack {
                Text(title).font(.subheadline.weight(.semibold))
                Spacer()
                Text(String(format: format, display(value.wrappedValue))).font(.subheadline.monospacedDigit()).foregroundStyle(.secondary)
            }
            Slider(value: value, in: range)
        }
    }

    private var buttonsCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("Botões (\(draft.buttons.count))").cardTitle("Botões")
                Spacer()
                Button("+ Botão") {
                    let next = draft.buttons.count + 1
                    draft.buttons.append(ControlButton(
                        id: "button\(next)", text: "★", layer: "play",
                        x: 0.45, y: 0.45, width: ControlDim(dp: 48, fraction: nil), height: ControlDim(dp: 48, fraction: nil),
                        visibility: "ALWAYS", press: [], tap: [], toggle: [], image: nil
                    ))
                }
                .buttonStyle(.bordered)
                .font(.caption.weight(.semibold))
            }

            ForEach(draft.buttons.indices, id: \.self) { index in
                if draft.buttons.indices.contains(index) {
                    let button = draft.buttons[index]
                    VStack(alignment: .leading, spacing: 6) {
                        HStack(spacing: 8) {
                            TextField("Texto", text: Binding(
                                get: { draft.buttons[index].text ?? "" },
                                set: { draft.buttons[index].text = $0 }
                            ))
                            .textFieldStyle(.roundedBorder)
                            .frame(width: 110)
                            Text(button.id).font(.caption.monospaced()).foregroundStyle(.secondary)
                            Spacer()
                            Menu {
                                Button("Sempre") { draft.buttons[index].visibility = "ALWAYS" }
                                Button("No jogo") { draft.buttons[index].visibility = "GAME" }
                                Button("Nos menus") { draft.buttons[index].visibility = "MENU" }
                                Button("Nunca") { draft.buttons[index].visibility = "NEVER" }
                            } label: {
                                Text(visibilityTitle(button.visibility)).font(.caption.weight(.semibold))
                            }
                            Button(role: .destructive) {
                                draft.buttons.remove(at: index)
                            } label: { Image(systemName: "trash") }
                        }
                        HStack(spacing: 10) {
                            Text("X").font(.caption).foregroundStyle(.secondary)
                            Slider(value: $draft.buttons[index].x, in: 0...0.95)
                            Text("Y").font(.caption).foregroundStyle(.secondary)
                            Slider(value: $draft.buttons[index].y, in: 0...0.92)
                        }
                        Text("Ações: \(button.tap?.count ?? 0) toque · \(button.press?.count ?? 0) segurar · \(button.toggle?.count ?? 0) alternar")
                            .font(.caption2).foregroundStyle(.secondary)
                    }
                    .padding(10)
                    .background(Color.white.opacity(0.05), in: RoundedRectangle(cornerRadius: 12, style: .continuous))
                }
            }
            Text("O editor visual completo (arrastar na tela do jogo) acompanha o overlay em Jogar; aqui você ajusta texto, posição e visibilidade de cada botão.")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private func visibilityTitle(_ value: String?) -> String {
        switch value {
        case "GAME": return "No jogo"
        case "MENU": return "Nos menus"
        case "NEVER": return "Nunca"
        default: return "Sempre"
        }
    }

    private var importCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Importar / exportar").cardTitle("Importar / exportar")
            HStack(spacing: 10) {
                Button("Importar controles") { importing = true }
                    .buttonStyle(.bordered)
                ShareLink(item: layoutExportURL()) {
                    Label("Exportar este layout", systemImage: "square.and.arrow.up")
                }
                .buttonStyle(.bordered)
            }
            Text("Layouts importados da Pojarush Mods, ZalithLauncher2, FCL, PojavLauncher e outros são validados antes de entrar.")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private func layoutExportURL() -> URL {
        settingsStore.saveLayout(draft)
        let safe = draft.name.components(separatedBy: CharacterSet.alphanumerics.inverted).joined(separator: "_")
        return Paths.controlsDir.appendingPathComponent("\(safe).json")
    }

    private func handleImport(_ result: Result<URL, Error>) {
        switch result {
        case .failure(let error):
            statusText = "Não foi possível importar: \(error.localizedDescription)"
        case .success(let url):
            guard let data = try? Data(contentsOf: url), let text = String(data: data, encoding: .utf8) else {
                statusText = "Não foi possível importar: arquivo ilegível."
                return
            }
            if let problem = CoreBridge.controlsError(json: text) {
                statusText = "Layout recusado pelo núcleo: \(problem)"
                return
            }
            guard let layout = try? JSONDecoder().decode(ControlLayout.self, from: data) else {
                statusText = "Não foi possível importar: formato não reconhecido."
                return
            }
            settingsStore.saveLayout(layout)
            draft = layout
            settingsStore.activeLayoutName = layout.name
            statusText = "Layout importado: \(layout.name)"
        }
    }
}
