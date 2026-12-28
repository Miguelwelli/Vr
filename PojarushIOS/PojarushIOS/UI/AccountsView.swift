import AuthenticationServices
import SwiftUI

// Accounts page: list of profiles (Microsoft / Ely.by / offline), add new
// ones, pick the active one, remove. Microsoft uses the device-code flow
// (open microsoft.com/link, type the code) — the correct variant on iOS.
struct AccountsView: View {
    @EnvironmentObject var accounts: AccountStore
    @State private var kind: AccountKind = .microsoft
    @State private var offlineName = ""
    @State private var elyUser = ""
    @State private var elyPassword = ""
    @State private var errorText: String?
    @State private var deviceCode: AccountStore.DeviceCodeResponse?
    @State private var polling = false
    @Environment(\.dismiss) private var dismiss

    enum AccountKind: String, CaseIterable {
        case microsoft = "Microsoft"
        case ely = "Ely.by"
        case offline = "Offline"
    }

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                profilesCard
                addCard
                if let errorText {
                    Text(errorText)
                        .foregroundStyle(.red)
                        .font(.subheadline)
                        .pojarushCard()
                }
                if let busy = accounts.busyMessage {
                    HStack(spacing: 10) {
                        ProgressView()
                        Text(busy).font(.subheadline)
                    }
                    .pojarushCard()
                }
            }
            .padding(16)
        }
        .navigationTitle("Contas")
        .toolbar {
            ToolbarItem(placement: .confirmationAction) {
                Button("Pronto") { dismiss() }
            }
        }
        .background(Theme.background.ignoresSafeArea())
    }

    private var profilesCard: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Contas").cardTitle("Contas")
            if accounts.profiles.isEmpty {
                Text("Escolha um nome de jogador ou entre com Microsoft para jogar.")
                    .foregroundStyle(.secondary)
                    .font(.subheadline)
            } else {
                ForEach(accounts.profiles) { profile in
                    HStack(spacing: 12) {
                        SkinAvatar(name: profile.name, size: 40)
                        VStack(alignment: .leading, spacing: 2) {
                            Text(profile.name).font(.headline)
                            Text(profile.kindTitle).font(.caption).foregroundStyle(.secondary)
                        }
                        Spacer()
                        if accounts.active?.key == profile.key {
                            Image(systemName: "checkmark.circle.fill")
                                .foregroundStyle(Color.accentColor)
                        }
                        Button("Usar") { accounts.select(profile) }
                            .buttonStyle(.bordered)
                            .disabled(accounts.active?.key == profile.key)
                        Button(role: .destructive) {
                            accounts.remove(profile)
                        } label: {
                            Image(systemName: "trash")
                        }
                        .buttonStyle(.borderless)
                    }
                }
            }
        }
        .pojarushCard()
    }

    private var addCard: some View {
        VStack(alignment: .leading, spacing: 12) {
            Text("Adicionar conta").cardTitle("Adicionar conta")

            Picker("Tipo", selection: $kind) {
                ForEach(AccountKind.allCases, id: \.self) { item in
                    Text(item.rawValue).tag(item)
                }
            }
            .pickerStyle(.segmented)

            switch kind {
            case .microsoft: microsoftForm
            case .ely: elyForm
            case .offline: offlineForm
            }
        }
        .pojarushCard()
    }

    private var microsoftForm: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("Você vai receber um código para digitar em microsoft.com/link.")
                .font(.subheadline).foregroundStyle(.secondary)

            if let deviceCode {
                VStack(alignment: .leading, spacing: 8) {
                    Text("Código:")
                        .font(.caption).foregroundStyle(.secondary)
                    Text(deviceCode.userCode)
                        .font(.system(size: 28, weight: .black, design: .rounded))
                        .textSelection(.enabled)
                    Link("Abrir \(deviceCode.verificationUri.replacingOccurrences(of: "https://", with: ""))",
                         destination: URL(string: deviceCode.verificationUri) ?? URL(string: "https://www.microsoft.com/link")!)
                        .font(.subheadline.weight(.semibold))
                    Text(polling ? "Aguardando você entrar no navegador…" : "Toque para gerar um código.")
                        .font(.caption).foregroundStyle(.secondary)
                }
            }

            Button(deviceCode == nil ? "Entrar com Microsoft" : polling ? "Aguardando…" : "Gerar código") {
                Task { await startMicrosoft() }
            }
            .buttonStyle(.borderedProminent)
            .disabled(polling)
        }
    }

    private var elyForm: some View {
        VStack(alignment: .leading, spacing: 10) {
            TextField("Usuário Ely.by", text: $elyUser)
                .textFieldStyle(.roundedBorder)
                .autocorrectionDisabled()
                .textInputAutocapitalization(.never)
            SecureField("Senha", text: $elyPassword)
                .textFieldStyle(.roundedBorder)
            Button("Entrar com Ely.by") {
                Task { await startEly() }
            }
            .buttonStyle(.borderedProminent)
            .disabled(elyUser.isEmpty || elyPassword.isEmpty)
        }
    }

    private var offlineForm: some View {
        VStack(alignment: .leading, spacing: 10) {
            TextField("Nome do jogador (offline)", text: $offlineName)
                .textFieldStyle(.roundedBorder)
                .autocorrectionDisabled()
                .textInputAutocapitalization(.never)
            Text("3 a 16 letras, números ou _. Sem skin oficial; servidores offline aceitam.")
                .font(.caption).foregroundStyle(.secondary)
            Button("Adicionar") {
                do {
                    let profile = try accounts.offlineProfile(name: offlineName)
                    accounts.save(profile)
                    offlineName = ""
                    errorText = nil
                } catch {
                    errorText = error.localizedDescription
                }
            }
            .buttonStyle(.borderedProminent)
            .disabled(offlineName.isEmpty)
        }
    }

    @MainActor
    private func startMicrosoft() async {
        errorText = nil
        do {
            let code = try await accounts.microsoftDeviceCode()
            deviceCode = code
            polling = true
            let profile = try await accounts.microsoftPoll(code) { }
            accounts.save(profile)
            polling = false
            deviceCode = nil
        } catch {
            polling = false
            errorText = error.localizedDescription
        }
    }

    @MainActor
    private func startEly() async {
        errorText = nil
        do {
            let profile = try await accounts.elyLogin(username: elyUser, password: elyPassword)
            accounts.save(profile)
            elyPassword = ""
        } catch {
            errorText = error.localizedDescription
        }
    }
}
