# safuel — Combustível & Manutenção para GTA: San Andreas (PS2)

Mod de **tanque de gasolina + oficina** para o GTA San Andreas do PlayStation 2,
rodando no **PCSX2**. O carro consome combustível conforme a velocidade e o
quanto você pisa, o tanque esvazia de verdade, o motor morre na pane seca e
você precisa passar num **posto** para abastecer e numa **oficina** para
reparar — o que dá um motivo real para não sair destruindo qualquer carro da rua.

```
  [############............]  51%  30.5/60L  55.0km/h  vida 812  $4.870  [Posto Grove]
```

Status: **motor, física, economia, HUD, CLI e testes prontos**. Falta só a
calibração dos endereços na *sua* cópia do jogo (é um passo guiado de 5 minutos —
veja [por que](#por-que-preciso-calibrar-endereços)).

---

## Começando em 4 comandos

```bash
# 1. instalar (precisa de Python 3.9+)
python -m venv .venv && .venv/bin/pip install -e .      # Windows: .venv\Scripts\pip install -e .

# 2. ver o mod funcionando AGORA, sem jogo, sem ISO (jogo simulado)
safuel demo

# 3. ligar o PINE no PCSX2: Configurações > Avançado > "Enable PINE Server"
safuel doctor

# 4. calibrar os endereços (com o jogo rodando num carro) e usar
safuel calibrate vehicle_ptr
safuel calibrate speed
safuel calibrate health
safuel calibrate money
safuel calibrate position
safuel run
```

`safuel demo` abre uma janelinha flutuante com o medidor e um carro simulado
andando num circuito com um posto: dá para ver o tanque baixando, o aviso de
reserva, a pane seca e o abastecimento sem precisar de nada do jogo.

---

## O que o mod faz

| Mecânica | Como funciona |
|---|---|
| **Consumo** | Custo fixo com o motor ligado + consumo por km + **peso da aceleração** (a derivada da velocidade é o "quanto você pisou", sem precisar ler o analógico do controle) |
| **Tanque** | Cada carro tem seu tanque e o estado é guardado por veículo: o carro que você largou meio vazio continua meio vazio |
| **Reserva** | Aviso aos ~18% do tanque |
| **Pane seca** | Em 0 L o motor é cortado na memória do jogo (o carro para de responder) |
| **Posto** | Pare o carro dentro do raio do posto: abastece automático e **debita o dinheiro** do CJ |
| **Oficina** | No mesmo posto, recupera a vida do carro e faz a **revisão** (zera o km desde a última revisão) |
| **Desgaste** | Quanto mais km desde a revisão, mais o carro bebe (até +30%) |
| **HUD** | Janela flutuante por cima do emulador (barra, litros, km/h, vida, dinheiro, avisos) ou modo console |

Perfis de consumo por tipo de veículo (moto, sedã, esportivo, picape, caminhão,
ônibus) — tabela em [`safuel/physics.py`](safuel/physics.py). O tanque é
calibrado **em escala San Andreas**: um sedã cheio roda ~25 km de jogo (~25-30
min de direção), porque a cidade tem 5×5 km e um tanque realista nunca acabaria.

---

## Por que não é um "patch de ISO"

No PS2 não existe CLEO. Mods de script do San Andreas de PS2 normalmente são
feitos **recompilando o `main.scm`** com o Sanny Builder (que tem o modo
"GTA SA PS2 v1.0") e regravando a ISO. Isso funciona, mas:

* exige Sanny Builder (Windows, GUI) e refazer a ISO a cada teste;
* muda o `main.scm` inteiro: **saves antigos deixam de funcionar** e qualquer
  erro de compilação pode travar o jogo;
* endereços/estruturas variam por revisão (NTSC v1/v2, PAL, rips) e você
  depende de achar a sua versão exata.

O PCSX2 tem o **PINE** (Protocol for Instrumentation of Emulators): um socket
local onde um programa externo lê e escreve a memória do Emotion Engine em tempo
real (é o mesmo canal usado pelo Cheat Engine / cheat tables do PCSX2). Usando
PINE:

* **nada é gravado na sua ISO** — o mod é um programa Python que roda ao lado;
* dá para ligar/desligar, ajustar preços e ver o combustível na hora;
* a mesma ideia funciona em qualquer revisão do jogo (só recalibra os endereços);
* o código fica testável: a física é Python puro, com 74 testes automatizados.

Trade-off honesto: PINE **só existe no emulador**. Para rodar num PS2 de verdade
(OPL/HDLoader) o caminho é outro — está descrito em
[docs/04-ps2-real.md](docs/04-ps2-real.md), incluindo o que dá para reaproveitar.

### Por que preciso calibrar endereços?

O mod não vem com "endereço mágico" pronto porque eles **não são fixos**: mudam
entre revisões do jogo (e o heap pode mudar de lugar entre partidas). Em vez de
chutar valores que quebrariam na sua cópia, o `safuel` traz um scanner estilo
Cheat Engine (`safuel scan`) e receitas guiadas (`safuel calibrate`) que acham os
campos na sua partida e salvam em `addresses.json`. Nada de endereço chumbado no
código — e se o jogo mudar de layout, é só recalibrar.

---

## Comandos

```
safuel doctor                  # diagnóstico: PINE, jogo, endereços, postos
safuel calibrate <receita>     # vehicle_ptr | speed | health | money | position
safuel scan                    # varredura manual (--equal, --lo/--hi, --narrow, --watch)
safuel read/write ENDEREÇO     # ler/gravar um valor (--type f32, i32, u8...)
safuel station capture NOME    # marca um posto onde o carro está agora
safuel station add NOME X Y    # cadastro manual de posto/oficina
safuel station list | remove   # gerenciar postos
safuel run                     # liga o mod (--dry-run, --hud console, --price 6)
safuel demo                    # jogo simulado, sem ISO nem PCSX2
safuel iso check|list|extract|replace   # mexe em arquivos dentro da ISO (sem deps)
```

Exemplos:

```bash
safuel run --dry-run                 # testa sem escrever nada na memória
safuel run --hud console --rate 10   # terminal, 10 quadros/s (mais leve)
safuel run --price 8 --verbose       # litro a $8
safuel station add Posto_Grove 2200 -1970 --radius 16 --kind both
safuel station capture Oficina_LS --kind service
```

---

## iPhone / console (mod dentro da ISO)

No celular não existe "mod ao lado do jogo": o iOS suspende o app de Python
quando você abre o emulador, e o ARMSX2 — mesmo tendo PINE — atende um cliente
por vez. Lá o mod precisa estar **dentro da ISO**. O `safuel iso` faz a parte
que dá para fazer no próprio iPhone (a-Shell), sem IMG Tool:

```sh
python3 -m safuel iso check  gta-sa.iso                       # serial, região, teto do main.scm
python3 -m safuel iso extract gta-sa.iso DATA/MAIN.SCM -o main.scm
#   (compilar com Sanny Builder no modo "GTA SA PS2" — 1x, num computador)
python3 -m safuel iso replace gta-sa.iso DATA/MAIN.SCM --file main_novo.scm
```

O `replace` escreve **no mesmo LBA** (nenhum setor se move), atualiza o tamanho
no registro de diretório, confere por hash e **recusa** arquivo maior — que é o
que trava o boot do PS2. Passo a passo completo: [docs/05-iphone.md](docs/05-iphone.md).

## Configuração

`config.json` (opcional, na pasta onde você roda o comando):

```json
{
  "fuel": {
    "price_per_liter": 6.0,
    "repair_price_per_health": 2.0,
    "service_interval_km": 900,
    "low_fuel_warn": 0.18,
    "reserve_fraction": 0.06,
    "station_speed_limit_kmh": 6.0,
    "wear_penalty": 0.30,
    "panic_engine_cut": true,
    "time_scale": 1.0
  },
  "mod": {
    "rate_hz": 20,
    "dry_run": false,
    "auto_refuel": true,
    "auto_repair": true,
    "verbose": false
  }
}
```

Arquivos gerados:

* `addresses.json` — endereços calibrados (o `safuel calibrate` escreve aqui);
* `stations.json` — postos/oficinas que você cadastrou.

> Não existe ISO, save ou arquivo do jogo neste repositório — de propósito.
> O mod não precisa da ISO: o PCSX2 carrega o seu jogo e o `safuel` se conecta
> ao emulador.

---

## Como funciona por dentro

```
safuel/pine.py       protocolo PINE (socket) — leituras em lote, 32 MB em ~5 s
safuel/memory.py     acesso tipado: u8..f64, vetores, blocos
safuel/scan.py       scanner/narrowing (busca por valor, mudou/diminuiu/parado)
safuel/addresses.py  livro de endereços (endereço direto ou ponteiro+offset)
safuel/physics.py    tanque, consumo, desgaste, economia  ← 100% testável
safuel/stations.py   postos/oficinas por distância
safuel/mod.py        loop: memória → física → efeitos (pane, reparo, cobrança)
safuel/hud.py        janela flutuante (Tk) ou console
safuel/mock_server.py servidor PINE falso + jogo sintético (testes e demo)
```

Detalhes de protocolo, fórmulas e decisões: [docs/03-como-funciona.md](docs/03-como-funciona.md).

---

## Requisitos

* Python 3.9+ (tkinter vem junto no Windows/macOS; no Linux instale `python3-tk`
  — sem ele o HUD cai automaticamente para o modo console)
* PCSX2 1.7+ (Qt) com **PINE habilitado**
  * Windows: TCP `127.0.0.1:28011`
  * Linux/macOS: socket unix `$XDG_RUNTIME_DIR/pcsx2.sock` (ou `/tmp`)
* O jogo rodando (o PINE só responde com a VM ativa)

## Testes

```bash
pip install -e .
pytest        # 74 testes: protocolo, scanner, física, economia, mod, HUD, CLI
```

---

## Limites conhecidos (leia antes de reclamar 🙂)

* **Não foi validado num jogo real ainda.** Todo o encanamento (PINE, física,
  economia, HUD, CLI) é testado contra um servidor PINE de mentira e um "jogo"
  sintético. O que **só** o jogo real pode confirmar é o resultado da calibração
  dos seus endereços — por isso o fluxo é guiado e reversível (`--dry-run`).
* A pane seca precisa de um campo de "motor ligado" calibrado; sem ele o mod
  freia o carro aos poucos (funciona, mas é menos bonito).
* Sem `player_money` calibrado o combustível é de graça (o mod avisa).
* O estado do tanque é guardado por **ponteiro** de veículo: se o jogo reciclar a
  memória de um carro que você largou, ele pode "herdar" o tanque do outro.
* Trocar de resolução/savestate no PCSX2 pode deslocar o heap: recalibre.

## Próximos passos

1. Roteiro de testes em jogo e ajuste fino dos perfis de consumo.
2. `vehicle_model` calibrado → tanque certo por modelo (a tabela já existe em
   `safuel/models.py`).
3. Bips do sistema via HUD + som (`winsound`) quando a reserva acender.
4. Versão `main.scm` para PS2 real (Sanny Builder, modo "GTA SA PS2") com a
   mesma física — ver [docs/04-ps2-real.md](docs/04-ps2-real.md).

## Licença

MIT — veja [LICENSE](LICENSE). Projeto de fã, sem afiliação com a Rockstar
Games ou com o time do PCSX2.
