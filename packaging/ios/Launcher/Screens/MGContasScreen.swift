import SwiftUI

/// The Contas screen: the saved accounts and the single place to add one. It reuses the
/// existing `AccountStore` (which owns sign-in, sign-out and selection) and the existing
/// `SignInSheet`, so the Microsoft device-code flow — code shown, copy and open
/// microsoft.com/link, never a password in the app — is unchanged. There is exactly one
/// "Adicionar Conta" entry point here, no duplication.
struct MGContasScreen: View {
    @EnvironmentObject private var accounts: AccountStore
    @State private var showAdd = false
    @State private var pendingSignOut: Account?

    var body: some View {
        ScrollView {
            VStack(alignment: .leading, spacing: 16) {
                if accounts.accounts.isEmpty {
                    empty
                } else {
                    accountList
                }
                addRow
            }
            .padding(.horizontal, 20)
            .padding(.bottom, 28)
        }
        .background(MGBackground().ignoresSafeArea())
        .sheet(isPresented: $showAdd, onDismiss: {
            if accounts.signIn != .idle { accounts.cancelSignIn() }
        }) {
            SignInSheet { showAdd = false }
        }
        .confirmationDialog(
            "Sair de \(pendingSignOut?.name ?? "")?",
            isPresented: Binding(get: { pendingSignOut != nil }, set: { if !$0 { pendingSignOut = nil } }),
            titleVisibility: .visible, presenting: pendingSignOut
        ) { account in
            Button("Sair", role: .destructive) { accounts.signOut(account) }
        } message: { _ in
            Text("A sessão dessa conta é removida deste iPhone. Seus mundos permanecem.")
        }
    }

    private var empty: some View {
        VStack(spacing: 12) {
            Image(systemName: "key.fill").font(.system(size: 36)).foregroundStyle(MGHorizon.gold.opacity(0.7))
            Text("Nenhuma conta")
                .font(.headline).foregroundStyle(MGHorizon.text)
            Text("Adicione uma conta Microsoft para jogar online. Single player e LAN funcionam sem conta.")
                .font(.subheadline).foregroundStyle(MGHorizon.textMuted)
                .multilineTextAlignment(.center)
        }
        .frame(maxWidth: .infinity)
        .padding(28)
        .mgCard()
    }

    private var accountList: some View {
        VStack(spacing: 10) {
            ForEach(accounts.accounts) { account in
                Button {
                    accounts.selectedID = account.id
                    Haptics.tap()
                } label: {
                    HStack(spacing: 12) {
                        PlayerHead(url: account.skinURL, size: 40)
                        VStack(alignment: .leading, spacing: 2) {
                            Text(account.name)
                                .font(.headline).foregroundStyle(MGHorizon.text)
                            Text(accounts.selected?.id == account.id ? "Selecionada" : "Conta Microsoft")
                                .font(.caption).foregroundStyle(MGHorizon.textMuted)
                        }
                        Spacer()
                        if accounts.selected?.id == account.id {
                            Image(systemName: "checkmark.circle.fill")
                                .foregroundStyle(MGHorizon.gold)
                        }
                    }
                    .padding(14)
                    .background(accounts.selected?.id == account.id ? MGHorizon.royal.opacity(0.16) : .clear,
                                in: RoundedRectangle(cornerRadius: 14, style: .continuous))
                    .overlay(RoundedRectangle(cornerRadius: 14, style: .continuous)
                        .strokeBorder(MGHorizon.border))
                    .contentShape(RoundedRectangle(cornerRadius: 14, style: .continuous))
                }
                .buttonStyle(.plain)

                Button {
                    pendingSignOut = account
                } label: {
                    Label("Sair da conta", systemImage: "arrow.right.arrow.left")
                        .font(.caption.weight(.semibold))
                        .foregroundStyle(MGHorizon.danger)
                        .frame(maxWidth: .infinity)
                        .padding(.vertical, 4)
                }
                .buttonStyle(.plain)
            }
        }
    }

    private var addRow: some View {
        Button {
            accounts.startSignIn()
            showAdd = true
        } label: {
            Label("Adicionar Conta", systemImage: "plus")
                .font(.headline)
                .foregroundStyle(MGHorizon.gold)
                .frame(maxWidth: .infinity, minHeight: 52)
                .background(MGHorizon.goldGlow, in: RoundedRectangle(cornerRadius: 14, style: .continuous))
                .overlay(RoundedRectangle(cornerRadius: 14, style: .continuous)
                    .strokeBorder(MGHorizon.gold.opacity(0.4)))
        }
        .buttonStyle(.plain)
    }
}
