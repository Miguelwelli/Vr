# PS2 de verdade, ISO e outros caminhos

## Aviso rápido

Nada neste repositório precisa de ISO, e **nenhuma imagem de jogo foi baixada
para construí-lo** — além de ser material protegido por direitos autorais, o mod
não precisa dela: o PCSX2 carrega o *seu* jogo e o `safuel` se conecta ao
emulador por um socket.

## Por que o mod é "ao lado do jogo" e não um patch de ISO

O PINE é um recurso **do emulador**. Num PS2 real não existe esse canal: não há
como um programa de fora ler/escrever a RAM do console. Para rodar em hardware
de verdade é preciso que a lógica esteja **dentro** do jogo, e no San Andreas de
PS2 isso significa script:

* `main.scm` — o script global do jogo (missões, trânsito, HUD, cheats);
* `script.img` — scripts externos chamados pelo `main.scm`.

Não existe CLEO no PS2 (CLEO é um plugin de PC que injeta `.cs` em tempo de
execução). Oficialmente, a única porta é **recompilar o `main.scm`**.

O que já se sabe sobre esse caminho (levantado na pesquisa):

* O formato binário do SCM do PS2 é **o mesmo** do PC; o que muda são opcodes
  extras de plataforma e o conjunto de variáveis.
* O **Sanny Builder 3.8.4+** tem um modo de edição **"GTA SA PS2 v1.0"**
  (feito em conjunto com o projeto PS2-CLEO do DanielSant0s).
* Existe o **PS2-CLEO** (`DanielSant0s/PS2-CLEO`): um `SLUS_209.46` já
  patchado, que reescreve `CRunningScript::Process` e habilita vários opcodes de
  CLEO no PS2. Sem ele, você escreve com os opcodes originais do jogo.
* Depois de compilar, é preciso **reconstruir a ISO** (IMG Tool / Apache /
  similares) e rodar por OPL/HDLoader ou gravar DVD.
* Regra de ouro do PS2: **o arquivo novo não pode ser maior que o original** —
  o executável do jogo checa tamanhos (vale para `main.scm`, `script.img` e
  vários `data/*.dat`). Se crescer, o jogo trava ou ignora.
* Saves antigos **deixam de funcionar** quando o script muda.

## O que dá para reaproveitar deste projeto

Bastante coisa, e esta é a parte boa de ter separado a física da memória:

1. **`safuel/physics.py` inteiro** — perfis de tanque, consumo com aceleração,
   desgaste, preços, planos de abastecimento/reparo. É Python puro; serve de
   especificação numérica para reescrever a mesma lógica em SCM.
2. **A tabela de perfis** (litros, L/km, marcha lenta) — os números são o
   "balanceamento" do mod; em SCM você reimplementa as fórmulas com os mesmos
   valores.
3. **`stations.py` + `stations.json`** — as coordenadas dos postos que você
   capturar servem para gerar `pickups`/`markers` em SCM (coordenadas do mapa são
   as mesmas no PC e no PS2).
4. **A lista de campos necessários** (`addresses.py`) vira a lista de variáveis
   globais do SCM: ponteiro/handle do veículo, velocidade, vida, posição,
   dinheiro.

## Roteiro de uma versão `main.scm`

Esboço do que a thread faria (Sanny Builder, modo GTA SA PS2):

```text
:SAFUEL
0001: wait 0 ms
00D6: if
0256:   player $PLAYER_CHAR defined
004D: jump_if_false @SAFUEL

; está num veículo?
00D6: if
00DF:   actor $PLAYER_ACTOR driving
004D: jump_if_false @SAFUEL_ONFOOT

03C0: $car = actor $PLAYER_ACTOR car
02E3: $speed = car $car speed                     ; velocidade (m/s ou km/h)
00A0: store_coords_to $x $y $z from_car $car      ; posição
0227: $health = car $car health
; consumo: $fuel = $fuel - ($idle + $speed * $fator) * $dt ...
; pane seca: 0363? / set_car_engine_broken, 04B9?, ou 020A: explode... (escolher)
; posto: 00EC/00ED (distância 2D) contra a tabela de coordenadas -> 0109 (load_and_launch_mission)?
;        melhor: comparar $x/$y com as coordenadas do posto e checar $speed < 3
; cobrar: 0109/010A dinheiro? (usar 0109 store_player_money / 010A add)
0002: jump @SAFUEL
```

Esses opcodes precisam ser conferidos no `SASCM.ini` do modo PS2 (os números
variam entre PC/PS2 e o Sanny mostra o nome correto). Depois:

1. decompile o `main.scm` **do seu jogo** com Sanny no modo "GTA SA PS2 v1.0";
2. cole a thread acima e ajuste as variáveis globais (usar `$` novas pode
   conflitar — o Sanny Builder avisa);
3. compile, confira que o arquivo **não ficou maior** que o original;
4. substitua no `DATA/` (IMG/DAT) e reconstrua a ISO;
5. teste no PCSX2 antes de gravar.

## Alternativas ao main.scm

| Caminho | Prós | Contras |
|---|---|---|
| `main.scm` (Sanny PS2) | roda em PS2 real e emulador; HUD do próprio jogo | muda o jogo todo, invalida saves, limite de tamanho |
| PS2-CLEO (`DanielSant0s`) | opcodes de CLEO no PS2, mais fácil de escrever | precisa do executável patchado (5 patches) |
| PINE (este projeto) | nada é gravado, tudo reversível, testável | só no PCSX2 |
| Save edit / cheat device | sem mexer na ISO | não dá para fazer sistema contínuo como combustível |

## Cheat device (curiosidade)

O "CheatDevice" de PS2 (Edison Carter) e os `.pnach` do PCSX2 conseguem
**escrever** valores na memória, mas não rodam lógica por quadro. Dá para fazer
truque pontual ("enche o tanque"), não um sistema de consumo — por isso este
projeto usa PINE e um processo Python.
