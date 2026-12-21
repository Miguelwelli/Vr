# VR Menu — Plugin GoldHEN para GTA V PS4 1.00

Plugin `.prx` para **GoldHEN** (PS4 desbloqueado, ex.: firmware 13.52 com
GoldHEN) que adiciona um **menu de mods dentro do GTA V** na versão **1.00**
(CUSA00411 EU / CUSA00419 US). A partir da v1.1.0 o plugin também **localiza
a tabela de natives automaticamente** (varredura + validação por hashes),
o que cobre builds vizinhas como a **1.05 EU** que usam o mesmo formato
clássico e os mesmos hashes — se os hashes da sua build forem diferentes,
o plugin avisa em vez de travar.

> ⚠️ **Somente Modo História, offline.** GTA V 1.00 nem tem GTA Online no
> PS4, e este plugin não tem função de rede. Não use menues/modificações em
> contas online em outras versões — risco de banimento. Faça backup do seu
> save antes de usar mods que alteram estado do jogo (dinheiro, procurado,
> veículos spawnados).

## Instalação

1. Nas configurações do GoldHEN, ative **Plugin Loader**
   (Settings → GoldHEN → Plugin Settings → Enable Plugin Loader).
2. Copie `vr_menu.prx` para o PS4, em `/data/GoldHEN/plugins/`
   (via FTP do GoldHEN, porta 2121, ou Itemzflow/PS4-Xplorer).
3. Edite `/data/GoldHEN/plugins.ini` — adicione o seu título ao arquivo
   existente ou use o [`plugins.ini.example`](plugins.ini.example):

   ```ini
   [CUSA00411]
   /data/GoldHEN/plugins/vr_menu.prx=true

   [CUSA00419]
   /data/GoldHEN/plugins/vr_menu.prx=true
   ```

4. Abra o **GTA V versão 1.00** (a versão do jogo *sem* atualizações —
   confira em Informação do jogo: APP versão 01.00) e entre no Modo História.
5. Quando o plugin carregar, aparece a notificação
   *"VR Menu carregado!"*. Aperte **Direita + Quadrado** para abrir o menu.

O `.prx` pronto vem na pasta [`dist/`](dist/) deste repositório
(e também nas GitHub Releases criadas a partir de tags `v*`).

## Controles

| Ação | Botão |
|---|---|
| Abrir / fechar o menu | **D-Pad Direita + Quadrado** (pressionados juntos) |
| Navegar nas opções | D-Pad Cima / Baixo |
| Ligar/desligar, trocar valor | D-Pad Esquerda / Direita ou **X** |
| Confirmar | **X (Cross)** |
| Voltar / fechar | **O (Circle)** |

## O que tem no menu

- **Jogador** — God Mode (invencível), curar vida + colete máximo,
  invisibilidade, nunca procurado, limpar procurado na hora, super pulo,
  corrida/natação rápidas, sem ragdoll, murros explosivos e status de vida.
- **Armas** — todas as armas da base do jogo, arma individual por nome,
  munição infinita no pente, munição explosiva/incendiada e dano x10 (one-hit).
- **Veículos** — spawn de veículos da versão 1.00 (Adder, Zentorno, Rhino,
  Buzzard, Lazer,…) com opção de entrar no criado e de apagar o anterior;
  reparar/lavar, upgrades máximos, veículo invencível, pintura arco-íris e
  excluir o veículo atual.
- **Teleporte** — para o marcador do mapa (com procura do chão), +5 m, +25 m
  e +100 m para a direção que o personagem está virado.
- **Mundo e tempo** — presets de horário (manhã, meio-dia, entardecer,
  meia-noite), congelar relógio, clima (EXTRASUNNY, CLEAR, FOGGY, RAIN, THUNDER…), gravidade (Normal/Baixa/Lua/Zero) e escala de tempo.
- **Configurações** — sons do menu, desativar todos os mods de uma vez,
  informações e **descarregar o plugin** (remove o hook sem fechar o jogo).

Os toggles persistentes são reaplicados a cada frame, então continuam
valendo depois de respawn/morte e podem ser desligados limpamente.

## Compilar do código-fonte

Requer Linux/macOS com `clang`, `lld` e `llvm` instalados:

```bash
sudo apt install clang lld llvm make git wget tar   # Debian/Ubuntu
./scripts/setup.sh        # baixa OpenOrbis Toolchain + GoldHEN_Plugins_SDK
export OO_PS4_TOOLCHAIN="$PWD/OpenOrbis/PS4Toolchain"   # ajuste p/ pasta impressa
make                      # gera build/vr_menu.prx
```

O repositório também tem o workflow
[`.github/workflows/build.yml`](.github/workflows/build.yml): cada push
compila o `.prx` no GitHub Actions, publica o artifact e atualiza
`dist/vr_menu.prx`; tags `v*` geram uma Release com o plugin pronto.

## Problemas comuns

- **O menu não abre** — confirme: Plugin Loader ativado; linha do
  `plugins.ini` na seção certa do seu CUSA; jogo na versão 1.00; você está
  no Modo História (o menu desenha a partir de scripts do jogo). Aperte
  Direita + Quadrado **ao mesmo tempo**.
- **Notificação "tabela de natives não encontrada"** — o plugin procurou a
  tabela de natives do GTA V 1.00 e não achou: quase sempre é porque o jogo
  está atualizado (1.27+) ou é outra região/edição. Este build é só para
  1.00 (EU/US). O plugin avisa e não instala o hook (não deve crashar).
- **Jogo fecha ao abrir o menu** — apague saves editados ou outras versões
  do menu para o mesmo jogo, reinicie o console e teste com save limpo.
  Não carregue dois plugins de menu para o mesmo CUSA ao mesmo tempo.
- **GoldHEN em firmware diferente** — o `.prx` não depende da firmware do
  PS4 (13.52 ou outra): ele usa só a API do plugin loader do GoldHEN (2.3+).
  O que muda por versão é o **jogo**: aqui, GTA V 1.00 exato.

## Como funciona (resumo técnico)

- O GoldHEN carrega o `.prx` dentro do processo do GTA V
  (`plugin_load`); o plugin confirma o Title ID (CUSA00411/00419) e o
  endereço-base do `eboot.bin` via `sys_sdk_proc_info`.
- A tabela de registro de natives do GTA V 1.00 fica no RVA `0x3244A28`
  do eboot (formato clássico, sem ofuscação XOR das versões posteriores).
  Os hashes usados são os hashes da versão 1.00, válidos para EU e US.
- Para rodar na thread de script do jogo (onde `DRAW_RECT`/texto funcionam),
  o plugin faz detour na função de um native chamado o tempo todo pelos
  scripts — o `IS_PLAYER_ONLINE` — e roda o menu uma vez por frame.
  Se o detour não puder ser aplicado, cai para troca do ponteiro na tabela.
  A opção *"Descarregar plugin"* restaura o comportamento original.
- Nenhum arquivo do jogo é modificado em disco; tudo é em memória,
  somente no processo do GTA V.

## Limitações conhecidas

- Builds 1.27+ têm tabela/hashes diferentes ("salting"/ofuscação) e
  exigiriam outro perfil de offsets. 1.00 é o alvo principal; 1.05 entra
  pela localização automática da tabela, desde que os hashes sejam os
  mesmos da era 1.00.
- Sem NPCs spawnados, sem editor de roupas/skins e sem Lua/scripts
  externos por enquanto — o foco é o menu de mods clássico (jogador,
  armas, veículos, teleporte, mundo).
- Modelos de veículos/armas de DLCs posteriores não existem no CD do 1.00;
  o spawn avisa quando um modelo não está no build.

## Créditos

- [GoldHEN_Plugins_SDK](https://github.com/GoldHEN/GoldHEN_Plugins_SDK) e
  [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
- Referência histórica do formato da tabela de natives e dos IDs de
  controle PS4 do GTA V 1.00: projeto público de menu para 1.00 do
  2much4u (PS4-GTA-V-Menu-Base / Native Caller). Este código é uma
  implementação nova no formato de plugin GoldHEN.

Licença MIT — veja [LICENSE](LICENSE).
