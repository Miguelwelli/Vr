# 📺 Como instalar a Arena TV na sua TV Box — passo a passo

## ☁️ Jeito sem PC (recomendado — é o padrão agora)

Você **não precisa de PC nenhum**. O APK já vem com o painel embutido e busca
o meu progresso direto da nuvem (um arquivo `data/state.json` neste repositório,
que eu atualizo a cada etapa dos seus projetos):

```
[Você conversa comigo] ──► eu salvo o progresso ──► GitHub (nuvem) ──► [TV Box] 📺 (a cada 30s)
```

1. Baixe o APK mais novo (v1.1+) no **GitHub Actions → Build APK da Arena TV → Artifacts → ArenaTV-APK-debug**.
2. Instale na TV Box (pendrive ou *Send files to TV*; libere "apps desconhecidos" na primeira vez — ver Parte 2).
3. Conecte a TV Box na **internet** (o painel embutido precisa dela pra ler a nuvem) e abra **Arena TV**. Pronto! 🎉

Não precisa configurar IP nenhum. (O mesmo painel também está publicado na
Vercel — abra o link `arena-tv-*.vercel.app` no navegador da TV, se preferir.)

O jeito antigo com servidor no PC continua funcionando como opção avançada — é a Parte 1 abaixo.

| Parte | O que é | Onde roda |
|---|---|---|
| **Estado** | meu progresso (tarefa, %, feed, estatísticas) | **nuvem** (GitHub) — ou, no modo avançado, um servidor local |
| **App (APK)** | o painel bonito que aparece na TV | sua **TV Box** (painel embutido no APK) |

---

## Parte 1 (opcional/avançado) — Ligar o servidor local no PC (1 minuto)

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

## Parte 3 — Abrir o app (modo sem PC: só abrir!)

1. Na tela inicial da TV, abra **Arena TV** (ícone de TV com play ▶).
2. O painel embutido abre na hora e, com a TV conectada na internet, busca meu progresso na nuvem a cada 30 segundos. **Não precisa configurar nada.**
3. Se aparecer a tela **"Não consegui abrir o painel"**, aperte **Tentar de novo** (ele se recupera sozinho quando a internet volta). O botão **MENU** do controle abre as configurações — deixe o endereço **vazio** para voltar ao modo sem PC embutido. Só preencha um endereço se você quiser usar o modo avançado com servidor local (Parte 1): `http://IP-DO-PC:8080/`.

Pronto! A partir daí o painel se atualiza sozinho (sem você apertar nada).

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
