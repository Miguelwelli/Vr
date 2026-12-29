# Calibração dos endereços

O `safuel` não chuta endereços: ele **acha** os campos na sua cópia do jogo (o
layout muda entre revisões NTSC/PAL, e o heap pode andar entre partidas) e salva
tudo em `addresses.json`. É um processo de ~5 minutos, feito uma vez.

Você vai calibrar 5 campos:

| Campo | Para que serve | Obrigatório |
|---|---|---|
| `player_vehicle` | ponteiro do carro que o CJ está dirigindo | sim |
| `vehicle_speed` | velocidade (o consumo depende dela) | sim |
| `vehicle_health` | vida do carro (reparo e dano) | sim |
| `vehicle_pos` | posição X (reconhecer o posto) | sim |
| `player_money` | dinheiro do CJ (cobrar combustível/reparo) | recomendado |
| `engine_on` | estado do motor (pane seca mais bonita) | opcional |
| `vehicle_model` | ID do modelo (tanque por tipo de carro) | opcional |

Antes de começar: **entre num carro, fique no chão, com o jogo pausado o mínimo
possível**. Cada receita pede uma ação e espera um Enter, no ritmo de um Cheat
Engine:

```bash
safuel calibrate vehicle_ptr
```

---

## 1. `player_vehicle` — o ponteiro do carro

```bash
safuel calibrate vehicle_ptr
```

1. Entre num carro (CJ dirigindo).
2. O comando varre a RAM inteira procurando u32 que apontem para dentro da RAM.
3. **Saia do carro** (CJ a pé) → Enter. A célula certa vira `0`.
4. **Entre no carro** → Enter.
5. Saia e entre mais uma vez → Enter.
6. O comando mostra os candidatos com o valor **ao vivo**. O certo:
   * fica `0` quando você está a pé;
   * vira um valor tipo `0x0xxxxxxx` quando você entra em qualquer carro;
   * muda quando você troca de carro.

Digite o número do candidato certo. Pronto: `player_vehicle` salvo.

> Dica: se sobrarem muitos candidatos, repita o passo "saia/entre" mais duas
> vezes (`safuel scan --kind u32 --lo 0x100000 --hi 0x2000000 --narrow changed`).

---

## 2. `speed` — velocidade

```bash
safuel calibrate speed
```

1. Com o carro **parado**, rode o comando (ele procura floats entre -1 e 400).
2. Acelere e mantenha entre **30 e 70 km/h** → Enter.
3. **Freie até parar completamente** → Enter.
4. Acelere e pare em ~40 km/h → Enter.
5. Escolha o candidato que se comporta como velocidade: **0 quando parado**,
   sobe quando acelera, desce quando freia.

Atenção: existe um valor parecido que é a velocidade **angular** ou a do eixo
Z (queda) — o certo é o que vai a exatamente `0` com o carro parado no chão.

---

## 3. `health` — vida do carro

```bash
safuel calibrate health
```

1. Pegue um carro **intacto** (1000 de vida) e rode o comando — ele procura
   floats iguais a `1000.0`.
2. Bata o carro → Enter.
3. Bata mais → Enter.
4. O candidato certo **cai** quando você bate e valoriza perto de 1000 quando o
   carro é novo.

Se sobrarem muitos `1000.0` (é um número comum), limite a busca à janela de
memória do carro que você já calibrou:

```bash
safuel calibrate health --window player_vehicle --window-start 0 --window-end 0x800
```

Isso varre só os ~2 KB do struct do veículo — quase sempre sobra 1 candidato.

---

## 4. `position` — posição X

```bash
safuel calibrate position
```

1. Carro parado → roda.
2. Ande uns 200 m em linha reta e pare → Enter.
3. Ande mais e pare → Enter.
4. Fique parado 5 s → Enter.
5. Escolha o candidato que **muda quando você anda** e **fica parado quando você
   para**, com valores na faixa `-3000..3000` (limites do mapa).

Depois de achar o X, os vizinhos costumam ser Y (`+4` bytes) e Z (`+8` bytes).
Confirme lendo ao vivo:

```bash
safuel read 0xENDEREÇO_X --type f32        # X
safuel read 0xENDEREÇO_X+4 --type f32      # Y (troque o endereço na mão)
```

Se X e Y se comportarem bem, amarre tudo no ponteiro (assim o mod continua
funcionando quando você troca de carro):

```bash
safuel read 0x$(printf '%X' $((0xENDEREÇO_X - 8))) --type u32   # valor do ponteiro
```

O mais simples: edite o `addresses.json` e troque o endereço absoluto por
`base` + `offset`:

```json
"vehicle_pos": { "type": "f32", "base": "player_vehicle", "offset": 8 }
```

---

## 5. `money` — dinheiro

```bash
safuel calibrate money
```

1. Digite o valor exato que aparece na tela (ex.: `7777`).
2. Gaste um pouco (compra, táxi, aposta) → Enter.
3. Ganhe ou gaste mais → Enter.
4. O certo é o valor que casa **exatamente** com o HUD do jogo.

Sem esse campo o combustível é gratuito (o mod avisa uma vez).

---

## 6. Opcionais

### `engine_on` (pane seca "de verdade")

Com esse byte calibrado, quando o tanque zera o mod escreve `0` e o motor do
jogo morre. Sem ele, o mod amortece a velocidade aos poucos (efeito parecido,
menos limpo). Se você descobrir o byte, adicione na mão:

```json
"engine_on": { "type": "u8", "base": "player_vehicle", "offset": 1140 }
```

### `vehicle_model` (tanque por tipo de carro)

Um `u16` com o ID do modelo (mesmo ID dos arquivos `vehicles.ide`). Com ele o
`safuel` usa a tabela de perfis (moto, sedã, esportivo, caminhão…) em vez do
tanque padrão de 55 L:

```json
"vehicle_model": { "type": "u16", "base": "player_vehicle", "offset": 88 }
```

---

## Postos

Com a posição calibrada, marcar um posto é instantâneo: estacione no posto e

```bash
safuel station capture Posto_Grove --radius 16 --kind both
```

* `--kind fuel` → só combustível
* `--kind service` → só oficina (ex.: uma garagem)
* `--kind both` → os dois (padrão)

Ou cadastre coordenadas na mão (úteis as de mapas de SA):

```bash
safuel station add Posto_LS 2200 -1970 --radius 16
safuel station list
```

O mod reconhece o posto por **distância**, então o raio precisa cobrir a área do
pátio (12-20 m costuma ser bom). Para abastecer é preciso estar **quase parado**
(`station_speed_limit_kmh`, padrão 6 km/h).

---

## Quando recalibrar

* Trocou de revisão do jogo (NTSC v1 ↔ v2, PAL) ou de "rip";
* Carregou um savestate de outra sessão e o HUD mostra valores absurdos;
* O `safuel doctor` diz `player_vehicle = 0x00000000` mesmo dentro do carro.

Basta apagar o `addresses.json` e repetir as receitas. O arquivo é texto puro:
dá para editar na mão, versionar e compartilhar (ele não contém nada do jogo).
