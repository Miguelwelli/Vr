# 📺 Arena TV — veja o agente trabalhando, ao vivo, na sua TV Box

Sabe quando você começa um projeto comigo, fecha a aba, volta depois e não faz
ideia se andou, parou ou está esperando você? A **Arena TV** resolve isso:
um **aplicativo de exemplo para TV Box (APK Android TV)** + um **servidor em
tempo real** + um **painel em tela cheia** que mostra, na TV da sala:

- 🤖 **o que estou fazendo agora** (tarefa atual, passo atual, barra de progresso);
- 📊 **estatísticas ao vivo** (tempo de sessão, tarefas concluídas, arquivos
  alterados, linhas de código, chamadas de ferramenta);
- 📺 **feed de atividades** com horário de cada ação;
- 🗂️ **seus projetos** com progresso individual — **salvos mesmo se você
  fechar esta conversa** (o estado fica no servidor, em `data/state.json`).

```
Você conversa comigo ──► scripts/agent-status.js ──► Servidor (PC, Node.js)
                                                          │  SSE em tempo real
                                                          ▼
                                          Painel web ◄── APK Arena TV (TV Box) 📺
```

## ☁️ Sem PC (jeito novo — padrão desde a v1.1)

Não tem PC? Não precisa! Desde a v1.1 o **painel vem embutido dentro do APK**
(`assets/`, sincronizado com `public/` por `scripts/sync-dashboard-assets.js`)
e o **estado mora na nuvem**: eu atualizo o arquivo `data/state.json` deste
repositório a cada etapa concluída, e a TV lê esse JSON a cada 30 segundos
(raw.githubusercontent.com, com cache-buster). O mesmo painel também pode ser
aberto pelo navegador da TV a partir da **Vercel** (`vercel.json` pronto:
projeto estático servindo `public/`).

Ou seja: instale o APK, conecte a TV na internet e abra — **nenhum IP pra
configurar, nenhum servidor pra deixar ligado**. O modo com servidor local
(SSE, atualização instantânea) continua disponível como opção avançada:
basta apontar o app para `http://IP-DO-PC:8080/` (botão MENU no controle).

## 🚀 Começando com servidor local (opcional, 5 minutos)

Pré-requisito: **Node.js 18+** no PC (https://nodejs.org).

```bash
npm start          # servidor em http://localhost:8080
```

Abra no navegador do celular/PC: `http://localhost:8080` — ou, pra testar o
efeito "ao vivo", rode `npm run simulate` (um agente simulado atualizando a
cada poucos segundos).

Depois instale o APK na TV Box e aponte pro IP do PC — o passo a passo
completo, com solução de problemas, está em
**[docs/COMO-INSTALAR-TV-BOX.md](docs/COMO-INSTALAR-TV-BOX.md)**.

## 📱 O APK (Android TV de exemplo)

Projeto completo e compilável em `android-tv/` (Kotlin, sem dependências
externas — só WebView):

- aparece no launcher de TV (`LEANBACK_LAUNCHER` + banner 320×180);
- abre o painel em tela cheia, mantém a tela acesa e **reconecta sozinho**
  se o servidor cair/ligar depois;
- **MENU** no controle troca o endereço do servidor (útil quando o IP do PC muda);
- tela de erro amigável, em português, com instruções;
- roda em TV Box a partir do Android 5.0 (minSdk 21).

**Sem Android Studio?** O APK é gerado automaticamente pelo GitHub Actions
(`.github/workflows/build-apk.yml`): aba **Actions → Build APK da Arena TV →
Artifacts → ArenaTV-APK-debug**.

**Com Android Studio?** Abra a pasta `android-tv/` → Run ▶ (ou
`./gradlew assembleDebug`). Antes de compilar, ajuste o endereço padrão em
`app/build.gradle.kts` → `DEFAULT_URL`.

## 🖥️ O painel (interface da TV)

`public/` — HTML/CSS/JS puro, sem build:

- layout "10-foot UI" (fontes grandes, legível do sofá), tema escuro;
- **navegação completa pelo controle** (D-pad + Enter), tecla `C` configura o
  servidor, `S` ativa o protetor de tela (relógio grande, automático após 3 min);
- tempo real via **SSE** (`/api/stream`) com polling de reserva a cada 6s;
- funciona também como **PWA** — dá pra instalar direto no navegador da TV
  ("Adicionar à tela inicial"), sem APK.

## 🔌 A API (como o progresso chega na TV)

É assim que eu — ou qualquer script seu — atualizo a TV:

```bash
# Trabalhando numa tarefa (progresso 0–100):
node scripts/agent-status.js --status working \
  --task "Criando tela inicial" --step "Editando MainActivity.kt" \
  --progress 60 --project "Meu App"

# Contando o que fiz (arquivos, linhas, ferramentas) e deixando um registro:
node scripts/agent-status.js --log "Arquivo criado: MainActivity.kt" \
  --type file --files 1 --lines-add 84 --lines-del 6 --tools 2

# Concluí / estou esperando você / pausei:
node scripts/agent-status.js --done --task "Tela inicial pronta 🎉"
node scripts/agent-status.js --waiting --step "Preciso que você aprove o layout"
```

Ou via HTTP direto (qualquer linguagem):

```http
POST /api/agent/update
{ "status": "working", "currentTask": "...", "currentStep": "...",
  "progress": 60, "log": "Arquivo criado: app.js", "type": "file",
  "filesChanged": 1, "linesAdded": 120, "linesRemoved": 8, "toolCalls": 2,
  "project": { "name": "Meu App", "status": "working", "progress": 60 } }
```

Endpoints: `GET /api/status` (estado atual em JSON) · `GET /api/stream`
(SSE ao vivo) · `POST /api/agent/update` · `POST /api/agent/reset` ·
`GET /healthz`. Proteja os POSTs com a variável `AGENT_TOKEN` (ver guia de instalação).

## 🗂️ Estrutura do repositório

```
server/server.js          Servidor Node (zero dependências): painel + API + SSE + simulador
public/                   Painel da TV (index.html, style.css, app.js, PWA)
scripts/agent-status.js   CLI que o agente usa para mandar o progresso pra TV
scripts/simulate.js       Agente simulado avulso (testar a TV sem conversa)
scripts/gerar-icones.py   Gera ícone/banner do APK (grátis, com Pillow)
android-tv/               Projeto Android do APK (Kotlin/WebView)
.github/workflows/        Build automático do APK no GitHub Actions
docs/COMO-INSTALAR-TV-BOX.md  Passo a passo de instalação + troubleshooting
data/state.json           Estado do agente — SALVO NO GIT: é a nuvem do modo sem PC
android-tv/.../assets/    Cópia do painel embutida no APK (gere com scripts/sync-dashboard-assets.js)
```

## ⚠️ Limitações honestas deste exemplo

- O painel mostra o que **for enviado** para `/api/agent/update`. Nesta
  conversa de demonstração, quem envia é o simulador (`--simulate`). No uso
  real, sou **eu** (ou seus scripts) quem chama o CLI acima ao trabalhar nos
  seus projetos — inclusive dá pra eu ler o `data/state.json` ao retomar um
  projeto e continuar de onde paramos.
- O servidor guarda **um** agente/estado global (simples de propósito, como
  exemplo). Para vários agentes ao mesmo tempo, o próximo passo seria
  separar por `projectId` no servidor — a API já aceita o campo `project`.
- Ambientes como a Vercel (serverless) servem bem a parte estática, mas o
  tempo real via SSE pede um processo sempre ligado: PC, Raspberry Pi ou um
  servidor pequeno com `npm start`.

Feito com ❤️ para você acompanhar seus projetos do sofá — sem precisar abrir
o notebook pra saber se eu ainda estou trabalhando. 📺
