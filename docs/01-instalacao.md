# Instalação

## 1. Python

Precisa de **Python 3.9 ou mais novo**.

```bash
python -m venv .venv
# Linux/macOS
.venv/bin/pip install -e .
# Windows
.venv\Scripts\pip install -e .
```

Sem `pip install`, também funciona direto: `python -m safuel demo`.

## 2. tkinter (só Linux)

O HUD usa tkinter. No Windows e no macOS ele já vem com o Python.

```bash
# Debian/Ubuntu
sudo apt install python3-tk
# Fedora
sudo dnf install python3-tkinter
# Arch
sudo pacman -S tk
```

Sem tkinter o mod **não quebra**: ele detecta a ausência e usa o HUD de console
(uma linha reescrita no terminal). Para forçar: `safuel run --hud console`.

## 3. PCSX2 com PINE ligado

1. Abra o PCSX2 (versão **1.7 ou mais nova**, Qt).
2. **Configurações → Avançado** → marque **Enable PINE Server**.
3. Reinicie o PCSX2 (o socket só sobe quando o emulador abre).
4. Inicie o GTA: San Andreas normalmente (ISO, ISO+OPL, o que você usa).

Onde o PINE escuta:

| Sistema | Endereço |
|---|---|
| Windows | TCP `127.0.0.1:28011` (slot = porta) |
| Linux / macOS | socket unix `$XDG_RUNTIME_DIR/pcsx2.sock` ou `/tmp/pcsx2.sock` |
| Slot diferente de 28011 | `pcsx2.sock.<slot>` (unix) / porta `<slot>` (TCP) |

O `safuel` acha tudo sozinho. Se quiser apontar na mão:

```bash
safuel doctor --socket /run/user/1000/pcsx2.sock
safuel doctor --host 127.0.0.1 --port 28011
```

## 4. Conferindo

Com o jogo rodando e dentro de um carro:

```bash
safuel doctor
```

Saída esperada (resumida):

```
safuel 0.1.0  ·  Python 3.12.1
endpoint PINE: /run/user/1000/pcsx2.sock
  [ok] conectado ao PINE
  PCSX2 versão: 2.2.0
  jogo: Grand Theft Auto: San Andreas  (SLUS-209.46)
  estado: rodando

addresses.json (addresses.json):
  player_vehicle   0x00201000             u32  ponteiro do veículo
  ...
  [x] faltam campos obrigatórios: vehicle_speed, vehicle_health, vehicle_pos
```

Os campos faltando são o próximo passo: [02-calibracao.md](02-calibracao.md).

## Problemas comuns

**"não consegui conectar no socket PINE"**
O PINE está desligado, ou o PCSX2 foi aberto antes de você marcar a opção
(reinicie o emulador). No Windows, firewall pode bloquear o loopback — libere o
PCSX2 ou rode o `safuel` como usuário normal.

**"o PINE respondeu falha (0xFF)"**
O emulador está aberto, mas o jogo não está rodando (tela de BIOS) ou está
pausado. O PINE só responde com a VM ativa.
