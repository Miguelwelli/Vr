import SwiftUI

/// The Servidores screen: the saved multiplayer servers and a direct connection, in the
/// MG Horizon shell. It reuses the existing `GameLink` bridge (list, ping, join, add,
/// remove) owned by `RealLauncherService`. There is deliberately no Library/worlds
/// screen: worlds live inside Minecraft, per the design.
struct MGServidoresScreen: View {
    private var link: GameLink { RealLauncherService.shared.link }

    @State private var adding = false
    @State private var direct = ""
    @State private var removing: Server?
    @State private var notice: String?

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("Servidores")
                        .font(.system(size: 28, weight: .bold, design: .rounded))
                        .foregroundStyle(MGHorizon.text)
                    Text("Conecte-se a servidores multijogador. Mundos ficam dentro do Minecraft.")
                        .font(.subheadline)
                        .foregroundStyle(MGHorizon.textMuted)
                }
                .padding(.top, 4)

                directCard
                savedCard
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .navigationBarHidden(true)
        .sheet(isPresented: $adding) {
            AddServerSheet { name, address in
                adding = false
                Task {
                    await link.addServer(name: name, address: address)
                    await link.reloadServers()
                }
            }
        }
        .alert("Servidores", isPresented: Binding(get: { notice != nil }, set: { if !$0 { notice = nil } })) {
            Button("OK", role: .cancel) {}
        } message: {
            Text(notice ?? "")
        }
        .confirmationDialog(
            "Remover \(removing?.name ?? "este servidor")?",
            isPresented: Binding(get: { removing != nil }, set: { if !$0 { removing = nil } }),
            titleVisibility: .visible, presenting: removing
        ) { server in
            Button("Remover", role: .destructive) {
                Task {
                    await link.removeServer(server)
                    await link.reloadServers()
                }
            }
        } message: { _ in
            Text("O servidor é removido da lista salva.")
        }
        .task {
            await link.reloadServers()
        }
    }

    private var directCard: some View {
        VStack(spacing: 10) {
            Text("CONEXÃO DIRETA")
                .font(.caption.weight(.bold))
                .foregroundStyle(MGHorizon.textMuted)
            TextField("play.example.com ou 192.168.1.20:25565", text: $direct)
                .textInputAutocapitalization(.never)
                .autocorrectionDisabled()
                .foregroundStyle(MGHorizon.text)
                .padding(10)
                .mgCard(radius: 12)
            Button {
                Haptics.tap()
                Task { await link.join(direct) }
            } label: {
                Label("Entrar no servidor", systemImage: "arrow.right")
                    .font(.headline.weight(.semibold))
                    .foregroundStyle(MGHorizon.void)
                    .frame(maxWidth: .infinity, minHeight: 48)
                    .background(MGHorizon.gold, in: Capsule())
            }
            .buttonStyle(.plain)
            .disabled(direct.trimmingCharacters(in: .whitespaces).isEmpty || link.launching != nil)
        }
        .padding(16)
        .mgCard()
    }

    private var savedCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("Servidores salvos")
                    .font(.subheadline.weight(.bold))
                    .foregroundStyle(MGHorizon.textMuted)
                Spacer()
                Button { Haptics.tap(); adding = true } label: {
                    Label("Adicionar", systemImage: "plus")
                        .font(.caption.weight(.semibold))
                        .foregroundStyle(MGHorizon.gold)
                }
                .buttonStyle(.plain)
                .disabled(link.launching != nil)
            }

            if link.servers.isEmpty {
                EmptyNote(icon: "globe", text: "Nenhum servidor ainda. Adicione um para mantê-lo aqui.")
            } else {
                VStack(spacing: 0) {
                    ForEach(link.servers) { server in
                        ServerRow(server: server, status: link.statuses[server.address]) {
                            Task { await link.join(server.address) }
                        }
                        .disabled(link.launching != nil)
                        .contextMenu {
                            Button { Task { await link.join(server.address) } } label: {
                                Label("Entrar", systemImage: "play.fill")
                            }
                            Button { UIPasteboard.general.string = server.address } label: {
                                Label("Copiar endereço", systemImage: "doc.on.doc")
                            }
                            Button(role: .destructive) { removing = server } label: {
                                Label("Remover", systemImage: "trash")
                            }
                        }
                        .task(id: "\(server.id) \(link.serverRound)") { await link.ping(server) }
                        Divider().overlay(MGHorizon.border).padding(.leading, 60)
                    }
                }
                .mgCard(radius: 12)
            }
        }
    }
}
