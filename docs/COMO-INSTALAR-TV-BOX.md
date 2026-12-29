# 📺 Como instalar a Arena TV na sua TV Box — passo a passo

A Arena TV tem **2 partes**:

| Parte | O que é | Onde roda |
|---|---|---|
| **Servidor** | guarda o progresso do agente e manda pra TV em tempo real | seu **PC ou notebook** (fica ligado enquanto você usa) |
| **App (APK)** | o painel bonito que aparece na TV | sua **TV Box** |

As duas precisam estar na **mesma rede Wi-Fi**.

```
[Você conversa comigo] ──► [Servidor no PC] ──tempo real──► [TV Box] 📺
```

---

## Parte 1 — Ligar o servidor no PC (1 minuto)

1. Instale o **Node.js** (versão 18 ou mais nova) em https://nodejs.org — é só avançar na instalação.
2. Abra a pasta deste projeto (`Vr`) no terminal / Prompt de Comando.
3. Rode:

   ```bash
   npm start
   ```

   Vai aparecer algo como `Arena TV rodando em http://localhost:8080`.

4. Descubra o **IP do PC** na sua rede:
   - **Windows:** abra o Prompt de Comando e digite `ipconfig` → anote o "Endereço IPv4" (ex.: `192.168.0.10`).
   - **Linux/Mac:** `ip addr` ou `ifconfig` → geralmente `192.168.x.x`.

> Teste rápido: no navegador do celular (mesmo Wi-Fi), abra `http://192.168.0.10:8080`.
> Se aparecer o painel, está tudo certo! 🎉

Quer ver ele se mexendo sozinho pra testar? Rode `npm run simulate` em vez de `npm start`
(o servidor finge que eu estou trabalhando, atualizando a TV a cada poucos segundos).

---

## Parte 2 — Baixar e instalar o APK na TV Box

O APK é gerado automaticamente pelo **GitHub Actions** (não precisa de Android Studio):

1. No GitHub, abra o repositório → aba **Actions** → workflow **Build APK da Arena TV**.
2. Abra a execução mais recente (verde ✅).
3. Em **Artifacts**, baixe **`ArenaTV-APK-debug`** (vem um `.zip` com o `app-debug.apk` dentro).

Depois, leve o APK pra TV Box de um destes jeitos:

- **Pendrive:** copie o `.apk` pra um pendrive, espete na TV Box e abra com um explorador de arquivos.
- **Celular → TV:** app **Send files to TV** (instale nos dois).
- **Sem fio (avançado):** `adb install app-debug.apk` com a depuração de rede ligada na TV Box.

### Liberar a instalação (primeira vez)

Se aparecer "instalação bloqueada", vá em **Configurações → Segurança**
(e em algumas boxes: **Configurações → Apps → Acesso especial → Instalar apps desconhecidos**)
e libere o aplicativo que você usou pra abrir o APK. Depois volte e instale.

---

## Parte 3 — Abrir e apontar pro servidor

1. Na tela inicial da TV, abra **Arena TV** (ícone de TV com play ▶).
2. Se ele já abrir o painel — perfeito! (o endereço padrão é `http://192.168.0.10:8080/`)
3. Se aparecer a tela **"Não consegui abrir o painel"**, é porque o IP do PC é outro:
   - Aperte o botão **MENU** no controle da TV Box (alguns controles: botão de 3 linhas, ou segure o botão voltar/home configurado) — ou use o botão **"Configurar endereço do servidor"** na própria tela de erro;
   - Digite o IP do seu PC, ex.: `http://192.168.0.10:8080/` e aperte **Salvar**.
   - Na maioria das TV Boxes, o teclado aparece na tela quando você foca no campo. Se não aparecer, conecte um teclado USB ou use o mouse da box.

Pronto! A partir daí o painel atualiza **em tempo real** (sem você apertar nada).

---

## 🎮 Usando o painel com o controle

| Botão | O que faz |
|---|---|
| **Setas ↑ ↓ ← →** | navegar entre os cartões |
| **Enter / OK** | abrir o item focado (ex.: configurações ⚙) |
| **Tecla S** (se o controle tiver teclado) | protetor de tela — relógio grande |
| **Tecla C** | configurações do servidor |
| **Tecla R** | atualizar agora |
| **MENU** (no app) | trocar o endereço do servidor |
| **Ficar 3 min sem tocar** | protetor de tela automático (aperte qualquer tecla pra voltar) |

No painel você vê:

- 🟢 **O que estou fazendo agora** — tarefa atual, passo atual e barra de progresso;
- **Estatísticas** — tempo de sessão, tarefas concluídas, arquivos alterados, linhas de código, chamadas de ferramenta, projetos;
- 📺 **Feed ao vivo** — cada ação que faço, com horário;
- 🗂️ **Projetos** — cada projeto com seu próprio progresso, **mesmo se você fechar a conversa comigo** (o progresso fica salvo no servidor).

---

## ❓ Deu algum problema?

| Sintoma | Causa provável | Solução |
|---|---|---|
| Tela "Não consegui abrir o painel" | servidor desligado ou IP errado | rode `npm start` no PC; confira o IP com `ipconfig`; confira se a TV está no mesmo Wi-Fi |
| Tenho 2 redes Wi-Fi em casa (2,4 GHz e 5 GHz) | PC e TV em redes diferentes | coloque os dois na mesma rede (mesmo nome/SSID conta como mesma, mas se tiver nós separados, prefira o mesmo) |
| "Servidor offline" no topo do painel | o PC dormiu ou o servidor fechou | acorde o PC e rode `npm start` de novo — o app reconecta sozinho |
| Não consigo instalar o APK | instalação de fontes desconhecidas bloqueada | libere nas Configurações → Segurança (ver Parte 2) |
| APK não aparece na tela inicial | a box esconde apps não-TV da home | procure em **Apps → Ver todos os apps**; o Arena TV aparece lá normalmente porque tem banner de TV |
| Painel abre mas não atualiza | outro PC/servidor antigo respondendo | confira o endereço no botão ⚙ (tecla C / MENU) |

---

## 🔐 Segurança (opcional, recomendado se abrir pra internet)

Por padrão o servidor aceita atualizações de qualquer dispositivo da rede — ótimo pra
começar, ruim se você expuser pra internet. Para proteger:

```bash
# no PC, antes de ligar o servidor:
set AGENT_TOKEN=sua-senha     # Windows (Prompt)
export AGENT_TOKEN=sua-senha  # Linux/Mac
npm start
```

E quem for atualizar (scripts/meu agente) manda o token:

```bash
AGENT_TOKEN=sua-senha node scripts/agent-status.js --status working --task "..." --progress 50
```

Nunca exponha a porta 8080 direto pra internet sem esse token (e, idealmente, atrás de uma VPN).

---

## E como o progresso chega na TV de verdade?

Quando eu (Arena) trabalho num projeto seu, eu posso ir chamando:

```bash
node scripts/agent-status.js --status working --task "Criando tela inicial" --step "Editando MainActivity.kt" --progress 60 --project "Meu App"
node scripts/agent-status.js --log "Arquivo criado: MainActivity.kt" --type file --files 1 --lines-add 84 --tools 1
node scripts/agent-status.js --done --task "Tela inicial pronta 🎉"
```

Se você fechar a conversa no meio, o **último estado continua visível na TV**
(status, progresso, estatísticas e feed ficam salvos no servidor em `data/state.json`).
Na próxima conversa eu leio esse estado e continuo de onde paramos. ✨
