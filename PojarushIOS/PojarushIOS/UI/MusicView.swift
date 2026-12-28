import AVFoundation
import SwiftUI
import UniformTypeIdentifiers

// Tiny AVPlayer engine for the launcher's own music folder.
final class MusicPlayer: ObservableObject {
    @Published var items: [URL] = []
    @Published var currentIndex: Int = -1
    @Published var isPlaying = false
    @Published var shuffle = false
    @Published var repeatOne = false
    @Published var muted = false // "som abafado" during gameplay, like the Android app
    @Published var favorites: Set<String> = [] {
        didSet { UserDefaults.standard.set(Array(favorites), forKey: "pojarush.music.favs") }
    }

    private let player = AVPlayer()
    private var endedObserver: NSObjectProtocol?

    init() {
        favorites = Set(UserDefaults.standard.stringArray(forKey: "pojarush.music.favs") ?? [])
        reload()
        endedObserver = NotificationCenter.default.addObserver(
            forName: AVPlayerItem.didPlayToEndTimeNotification, object: nil, queue: .main
        ) { [weak self] _ in
            guard let self else { return }
            if self.repeatOne {
                self.player.seek(to: .zero)
                self.player.play()
            } else {
                self.next()
            }
        }
    }

    func reload() {
        let files = (try? FileManager.default.contentsOfDirectory(at: Paths.musicDir, includingPropertiesForKeys: nil)) ?? []
        items = files.filter { ["mp3", "m4a", "aac", "wav", "flac", "ogg"].contains($0.pathExtension.lowercased()) }
            .sorted { $0.lastPathComponent < $1.lastPathComponent }
        if currentIndex >= items.count { currentIndex = items.count - 1 }
    }

    var currentURL: URL? {
        guard items.indices.contains(currentIndex) else { return nil }
        return items[currentIndex]
    }

    func play(index: Int) {
        guard items.indices.contains(index) else { return }
        currentIndex = index
        player.replaceCurrentItem(with: AVPlayerItem(url: items[index]))
        applyVolume()
        player.play()
        isPlaying = true
    }

    func togglePlayPause() {
        if isPlaying {
            player.pause()
            isPlaying = false
        } else if currentURL != nil {
            player.play()
            isPlaying = true
        } else {
            play(index: 0)
        }
    }

    func next() {
        guard !items.isEmpty else { return }
        if shuffle {
            play(index: Int.random(in: 0..<items.count))
        } else {
            play(index: ((currentIndex + 1) % items.count + items.count) % items.count)
        }
    }

    func previous() {
        guard !items.isEmpty else { return }
        play(index: ((currentIndex - 1) % items.count + items.count) % items.count)
    }

    func setMuted(_ value: Bool) {
        muted = value
        applyVolume()
    }

    private func applyVolume() {
        player.volume = muted ? 0.25 : 1.0
    }

    func toggleFavorite(_ url: URL) {
        let key = url.lastPathComponent
        if favorites.contains(key) { favorites.remove(key) } else { favorites.insert(key) }
    }
}

// Music page: import songs into Pojarush_Test3/music, play in the launcher,
// favorites, shuffle/repeat and the muffled gameplay sound toggle.
struct MusicView: View {
    @EnvironmentObject var settingsStore: SettingsStore
    // Owned by RootView so playback survives section switches.
    @EnvironmentObject var music: MusicPlayer
    @State private var importing = false
    @State private var statusText: String?

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                libraryCard
                playerCard
                if let statusText {
                    Text(statusText).font(.subheadline).foregroundStyle(.secondary).pojarushCard()
                }
            }
            .padding(16)
            .frame(maxWidth: 820, alignment: .leading)
            .frame(maxWidth: .infinity, alignment: .center)
        }
        .onAppear { music.reload() }
        .fileImporter(isPresented: $importing, allowedContentTypes: [.audio, .mp3]) { result in
            handleImport(result)
        }
    }

    private var libraryCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("Suas músicas").cardTitle("Suas músicas")
                Spacer()
                Button("Importar") { importing = true }
                    .buttonStyle(.bordered)
                    .font(.caption.weight(.semibold))
            }
            if music.items.isEmpty {
                Text("Nenhuma música ainda. Importe MP3/AAC/WAV/FLAC — eles ficam em Pojarush_Test3/music e tocam no launcher e no menu do jogo.")
                    .font(.subheadline).foregroundStyle(.secondary)
            } else {
                ForEach(Array(music.items.enumerated()), id: \.offset) { index, url in
                    trackRow(index: index, url: url)
                }
            }
        }
        .pojarushCard()
    }

    private func trackRow(index: Int, url: URL) -> some View {
        HStack(spacing: 12) {
            Button {
                music.play(index: index)
            } label: {
                Image(systemName: music.currentIndex == index && music.isPlaying ? "pause.circle.fill" : "play.circle.fill")
                    .font(.system(size: 30))
            }
            .buttonStyle(.plain)

            VStack(alignment: .leading, spacing: 1) {
                Text(url.deletingPathExtension().lastPathComponent)
                    .font(.subheadline.weight(.semibold))
                    .lineLimit(1)
                Text(Format.megabytes(Paths.folderSize(url)))
                    .font(.caption2).foregroundStyle(.secondary)
            }
            Spacer()
            Button {
                music.toggleFavorite(url)
            } label: {
                Image(systemName: music.favorites.contains(url.lastPathComponent) ? "star.fill" : "star")
                    .foregroundStyle(music.favorites.contains(url.lastPathComponent) ? Color.yellow : Color.secondary)
            }
            .buttonStyle(.plain)
            Button(role: .destructive) {
                try? FileManager.default.removeItem(at: url)
                music.reload()
            } label: { Image(systemName: "trash") }
        }
        .padding(.vertical, 2)
    }

    private var playerCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Tocando agora").cardTitle("Tocando agora")
            Text(music.currentURL?.deletingPathExtension().lastPathComponent ?? "Nada tocando")
                .font(.headline)
                .lineLimit(1)
            HStack(spacing: 18) {
                Button { music.previous() } label: { Image(systemName: "backward.fill") }
                Button { music.togglePlayPause() } label: {
                    Image(systemName: music.isPlaying ? "pause.fill" : "play.fill")
                        .font(.system(size: 26))
                }
                Button { music.next() } label: { Image(systemName: "forward.fill") }
                Spacer()
                Button {
                    music.shuffle.toggle()
                } label: {
                    Image(systemName: "shuffle")
                        .foregroundStyle(music.shuffle ? Color.accentColor : Color.secondary)
                }
                Button {
                    music.repeatOne.toggle()
                } label: {
                    Image(systemName: "repeat.1")
                        .foregroundStyle(music.repeatOne ? Color.accentColor : Color.secondary)
                }
            }
            .font(.system(size: 20))
            Toggle("Som abafado no jogo", isOn: Binding(
                get: { music.muted },
                set: { music.setMuted($0) }
            ))
            Text("Com som abafado, a música baixa enquanto você joga (no Android há também reforço de graves).")
                .font(.caption).foregroundStyle(.secondary)
        }
        .pojarushCard()
    }

    private func handleImport(_ result: Result<URL, Error>) {
        switch result {
        case .failure(let error):
            statusText = "Não foi possível importar: \(error.localizedDescription)"
        case .success(let url):
            guard url.startAccessingSecurityScopedResource() else { return }
            defer { url.stopAccessingSecurityScopedResource() }
            if let copied = settingsStore.importMusic(from: url) {
                statusText = "Música importada: \(copied.lastPathComponent)"
                music.reload()
            } else {
                statusText = "Não foi possível copiar a música."
            }
        }
    }
}
