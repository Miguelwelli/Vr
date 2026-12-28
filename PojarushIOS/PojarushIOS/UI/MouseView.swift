import PhotosUI
import SwiftUI
import UIKit

// Mouse page: virtual mouse in menus, cursor speed/size, a custom cursor
// image (PNG/JPG/WebP/GIF — stored as picked) and a small test pad.
struct MouseView: View {
    @EnvironmentObject var settingsStore: SettingsStore
    @State private var cursorImage: UIImage?
    @State private var pickerItem: PhotosPickerItem?
    @State private var padPoint: CGPoint = CGPoint(x: 160, y: 90)
    @State private var lastPadTranslation: CGSize = .zero

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                settingsCard
                cursorCard
                testPadCard
            }
            .padding(16)
            .frame(maxWidth: 820, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .onAppear(perform: loadCursor)
        .onChange(of: pickerItem) { _, item in
            Task { await loadPicked(item) }
        }
    }

    private var settingsCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Mouse virtual nos menus").cardTitle("Mouse virtual nos menus")
            Toggle("Mouse virtual nos menus", isOn: $settingsStore.settings.virtualMouse)
            Text("Adicione um cursor virtual, toque para clicar, toque com dois dedos na tela e arraste para cima ou para baixo para rolar facilmente.")
                .font(.caption).foregroundStyle(.secondary)
            sliderRow("Velocidade do cursor", value: $settingsStore.settings.mouseSpeed, range: 0.4...2.5)
            sliderRow("Tamanho do cursor", value: $settingsStore.settings.mouseSize, range: 0.6...2.0)
        }
        .pojarushCard()
    }

    private func sliderRow(_ title: String, value: Binding<Double>, range: ClosedRange<Double>) -> some View {
        VStack(alignment: .leading, spacing: 4) {
            HStack {
                Text(title).font(.subheadline.weight(.semibold))
                Spacer()
                Text(String(format: "%.1fx", value.wrappedValue)).foregroundStyle(.secondary)
            }
            Slider(value: value, in: range)
        }
    }

    private var cursorCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Cursor personalizado").cardTitle("Cursor personalizado")
            HStack(spacing: 14) {
                ZStack {
                    RoundedRectangle(cornerRadius: 12, style: .continuous)
                        .fill(Color.white.opacity(0.06))
                        .frame(width: 72, height: 72)
                    if let cursorImage {
                        Image(uiImage: cursorImage)
                            .resizable()
                            .scaledToFit()
                            .frame(width: 48, height: 48)
                    } else {
                        Image(systemName: "cursorarrow.rays")
                            .font(.system(size: 30))
                            .foregroundStyle(.secondary)
                    }
                }
                VStack(alignment: .leading, spacing: 8) {
                    Text(cursorImage == nil ? "Usando a seta padrão. Funciona com PNG, JPG, WebP e GIF animado." : "Cursor personalizado salvo. A ponta é o centro da imagem.")
                        .font(.caption).foregroundStyle(.secondary)
                    HStack(spacing: 10) {
                        PhotosPicker(selection: $pickerItem, matching: .images) {
                            Text("Escolher imagem ou GIF").font(.subheadline.weight(.semibold))
                        }
                        .buttonStyle(.bordered)
                        if cursorImage != nil {
                            Button("Usar cursor padrão") {
                                cursorImage = nil
                                try? FileManager.default.removeItem(at: cursorFile)
                            }
                            .buttonStyle(.bordered)
                        }
                    }
                }
            }
        }
        .pojarushCard()
    }

    private var testPadCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Teste o cursor").cardTitle("Teste o cursor")
            GeometryReader { geometry in
                ZStack {
                    RoundedRectangle(cornerRadius: 14, style: .continuous)
                        .fill(Color.white.opacity(0.05))
                    Image(systemName: "cursorarrow")
                        .scaleEffect(settingsStore.settings.mouseSize)
                        .position(clamped(padPoint, in: geometry.size))
                        .foregroundStyle(.white)
                }
                .gesture(
                    DragGesture(minimumDistance: 0)
                        .onChanged { value in
                            padPoint = CGPoint(
                                x: padPoint.x + value.translation.width * settingsStore.settings.mouseSpeed / 4,
                                y: padPoint.y + value.translation.height * settingsStore.settings.mouseSpeed / 4
                            )
                        }
                )
            }
            .frame(height: 190)
            Text("Arraste aqui: o mesmo cursor aparece sobre os menus do jogo quando o mouse virtual está ligado.")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private func clamped(_ point: CGPoint, in size: CGSize) -> CGPoint {
        CGPoint(
            x: min(max(point.x, 12), max(size.width - 12, 12)),
            y: min(max(point.y, 12), max(size.height - 12, 12))
        )
    }

    private var cursorFile: URL {
        Paths.ensure(Paths.controlsDir).appendingPathComponent("cursor.png")
    }

    private func loadCursor() {
        if let data = try? Data(contentsOf: cursorFile), let image = UIImage(data: data) {
            cursorImage = image
        }
        if padPoint == CGPoint(x: 160, y: 90) {
            padPoint = CGPoint(x: 180, y: 95)
        }
    }

    @MainActor
    private func loadPicked(_ item: PhotosPickerItem?) async {
        guard let item, let data = try? await item.loadTransferable(type: Data.self),
              let image = UIImage(data: data) else { return }
        cursorImage = image
        try? data.write(to: cursorFile, options: [.atomic])
    }
}
