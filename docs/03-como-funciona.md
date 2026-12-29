# Como funciona por dentro

## Arquitetura em uma tela

```
            PCSX2 (jogo rodando)                Python (safuel)
   ┌──────────────────────────────┐      ┌──────────────────────────────┐
   │  EE RAM (32 MB)              │      │  FuelMod.step()  20x/s       │
   │  0x00100000 .. 0x01FFFFFF    │◄────►│   1. poll()   lê memória     │
   │                              │ PINE │   2. física   tanque/desgaste│
   │  CVehicle  ◄── ponteiro ─────────────│   3. posto    abastece/cobra │
   │  money, pos, health...       │      │   4. efeitos  pane/reparo    │
   └──────────────────────────────┘      │   5. HUD      janela/TTY     │
                                          └──────────────────────────────┘
```

Camadas, de baixo para cima:

| Módulo | Responsabilidade | Testado por |
|---|---|---|
| `pine.py` | protocolo binário, batching | `test_pine_protocol.py` |
| `memory.py` | tipos (u8..f64), vetores, blocos | idem |
| `addresses.py` | resolver `base+offset` (ponteiro) | `test_addresses.py` |
| `scan.py` | varredura/narrowing | `test_scan_and_calibrate.py` |
| `physics.py` | tanque, consumo, economia | `test_physics.py` |
| `mod.py` | orquestração | `test_mod.py` (integração real via socket) |
| `hud.py` | desenho | `test_hud_stub.py` (tkinter falso) |
| `cli.py` | comandos | `test_cli.py` |
| `mock_server.py` | PINE falso + jogo sintético | usado por quase todos |

A regra de ouro: **`physics.py` não conhece memória**. Toda a "graça" do mod
(consumo, preço, desgaste) é aritmética pura e testável; só `mod.py` toca
memória.

---

## O protocolo PINE

Tudo little-endian, um socket local. Formato (de `pcsx2/PINE.cpp`):

```
requisição:  u32 tamanho | comando(u8) endereço(u32) [argumento] ...
resposta:    u32 tamanho | status(u8) valores...
```

* `tamanho` **inclui** os 4 bytes do próprio campo;
* `status`: `0x00` ok, `0xFF` falha (normalmente VM inválida = jogo não rodando);
* um pacote pode levar **vários comandos** — o servidor roda um laço sobre o
  buffer. É isso que torna a varredura viável: em vez de um round-trip por
  valor, empacotamos milhares de `Read64` por mensagem.

Comandos usados: `Read8/16/32/64` (0–3), `Write8/16/32/64` (4–7), `Version` (8),
`Title` (0xB), `ID` (0xC), `Status` (0xF).

Limites do servidor: requisição ≤ 650.000 bytes, resposta ≤ 450.000. O
`read_block` respeita os dois. Ler os 32 MB da RAM leva ~5 s no servidor de
mentira (Python puro) — com o PCSX2 em C é mais rápido.

### Varredura

`Narrower.search()` lê a região em blocos de 64 KB, desempacota com `struct` e
guarda os endereços que casam com o filtro (`equal`, `lo`, `hi`). Depois cada
`filter()` relê só os candidatos (em lote) e aplica `changed/increased/
decreased/equal`. É o mesmo algoritmo de um cheat table, só que em Python.

---

## Física do combustível

Consumo instantâneo (L/s):

```
rate = idle_lps + (velocidade_kmh * l_por_km) / 3600
rate *= carga_de_aceleracao
rate *= 1 + wear_penalty * desgaste
usado = rate * dt
```

* **`carga_de_aceleracao`**: se a velocidade está subindo, o "pé" está no fundo.
  O mod não tem acesso ao analógico do controle, mas a derivada da velocidade
  funciona muito bem como acelerador:

  ```
  carga = 1 + accel_factor * min(aceleração_kmh_s / 12, 1.5)     # acelerando
  carga = 0.85                                                    # freio motor
  carga = 1.0                                                     # cruzeiro
  ```

* **`desgaste`** = `km_desde_a_revisao / service_interval_km` (0..1) → até +30%
  de consumo com o motor "no fim".
* **Reserva**: abaixo de `reserve_fraction` (6%) o motor fica instável; em 0 L
  `stalled = True` e o mod aplica a pane.

Perfis em escala San Andreas (porque o mapa tem 5×5 km):

| perfil | tanque | L/km | marcha lenta |
|---|---|---|---|
| moto | 16 L | 1.2 | 6 L/h |
| compacto | 45 L | 2.0 | 12 L/h |
| sedã | 60 L | 2.4 | 14 L/h |
| SUV/picape | 75 L | 3.0 | 16 L/h |
| esportivo | 55 L | 3.4 | 18 L/h |
| muscle | 65 L | 3.6 | 22 L/h |
| caminhão | 150 L | 7.0 | 30 L/h |
| ônibus | 200 L | 9.0 | 34 L/h |

Um sedã cheio: `60 / 2.4 = 25 km` de jogo — uns 25-30 min dirigindo normal.
Pisando fundo, bem menos. Parado com o motor ligado, ~4 h de jogo (14 L/h).

---

## Economia

* **Abastecer**: `litros = min(espaço_no_tanque, dinheiro / preço)`. Se não der
  para encher, entra o que o dinheiro permite (e o HUD avisa). O dinheiro é
  escrito direto na memória do jogo (`player_money`).
* **Reparar**: `ganho = min(1000 - vida, dinheiro / preço_por_ponto)`. O reparo
  também **zera o km desde a última revisão** (é a "manutenção").
* **Sem `player_money` calibrado**: tudo é grátis (com aviso no log).

---

## Efeitos na memória

* **Pane seca** (`engine_on` calibrado): escreve `0` no byte do motor.
  Sem esse campo: multiplica a velocidade por `0.90` a cada quadro
  (`stall_damping`), o que dá a sensação de motor morrendo — sem alterar o dano
  do carro.
* **Reparo**: escreve a vida nova no float de vida.
* `--dry-run` desliga **todas** as escritas: o mod simula, mostra no HUD e não
  toca na memória. Ótimo para testar endereços com segurança.

---

## Por que guardar estado por veículo

`VehicleState` é indexado pelo **ponteiro** do veículo (o valor de
`player_vehicle`). Assim cada carro tem seu tanque e seu km de revisão: entra no
carro abandonado, ele está como você deixou. Veículos sem uso por 15 min são
esquecidos (`forget_after_s`) — e o primeiro contato com um carro novo começa com
o tanque cheio (é o carro "da rua").

Limite conhecido: ponteiros são reciclados pelo pool do jogo. Se um carro novo
cair no mesmo endereço de um antigo, ele herda o tanque. Na prática é raro e
inofensivo.

---

## HUD

`TkHud` é uma janela `overrideredirect` + `topmost` + `alpha`: fica por cima do
emulador (inclusive em fullscreen borderless), arrasta com o mouse, fecha com
ESC ou duplo clique. Ela nunca escreve na memória — só desenha o que
`FuelMod.view` diz.

Sem tkinter/ambiente gráfico → `ConsoleHud`, que reescreve uma linha por vez
(4 Hz por padrão, para não inundar o terminal).
