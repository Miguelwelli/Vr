# iPhone (ARMSX2 / Play! / Provenance)

Resumo honesto antes de qualquer coisa:

| Caminho | Funciona no iPhone? | Por quê |
|---|---|---|
| `safuel run` (PINE, este projeto) | **não, na prática** | o PINE até existe no ARMSX2, mas o iOS **suspende** o app de Python quando você troca para o emulador — e sem HUD não dá para jogar |
| Mod dentro da **ISO** (`main.scm`) | **sim** | o mod vira parte do jogo; nenhum app externo é necessário |
| `.pnach` (cheats) | sim, mas não é combustível | cheats escrevem valores fixos; não fazem consumo contínuo, posto e cobrança |

Ou seja: no iPhone, o caminho é a ISO. É o que este documento cobre.

## Por que o PINE não resolve no iPhone (e quase resolveu)

O ARMSX2 é fork do PCSX2 e herdou o PINE:

* `Settings ▸ Global ▸ Avançado ▸ Enable PINE` (versão **2.9.6+**);
* escuta **só em `127.0.0.1`**, slot 28011;
* atende **um cliente por vez**.

O problema não é o PINE — é o iOS. Assim que você muda para o ARMSX2, o app de
Python (a-Shell, Pythonista) é suspenso pelo sistema e o mod para de rodar. Sem
`tkinter` também não haveria HUD por cima do jogo. Então: mod externo no iPhone
= inviável, não por limitação do mod, mas do sistema.

## O caminho da ISO em 7 passos

Você precisa de: a **sua** ISO de GTA SA, o app **a-Shell** (grátis, App Store)
e **um acesso único a um computador Windows** (o único passo que o celular não
faz — detalhe abaixo).

### 1. Preparar o Python no iPhone

No a-Shell:

```sh
pickFolder            # ou use a pasta ~/Documents
unzip safuel-mod-0.1.0.zip
cd safuel-mod
python3 -m safuel --version
```

Nada de `pip install`: tudo é biblioteca padrão. No iPhone o HUD cai para
console automaticamente (não existe tkinter).

### 2. Conferir a ISO (e saber seu limite de tamanho)

```sh
python3 -m safuel iso check ~/Documents/gta-sa.iso
```

Saída típica:

```
gta-sa.iso: 'SLUS_20946' · 1.204 arquivos · 3.985,2 MB · 3.72 GB
  [ok] SYSTEM.CNF: BOOT2 = cdrom0:\SLUS_209.46;1
  [ok] executável: SLUS_209.46 (5.111.808 bytes) — NTSC-U (América)
  [ok] DATA/MAIN.SCM: 3.474.036 bytes em 1.697 setor(es) (LBA 388.410)
       → o seu main.scm modificado precisa ter <= 3.474.036 bytes
```

Anote o serial (`SLUS` = NTSC-U, `SLES` = PAL) e o **tamanho máximo** do
`main.scm`. Esse número é a regra do jogo: o executável valida tamanho.

### 3. Extrair o script para editar

```sh
python3 -m safuel iso extract ~/Documents/gta-sa.iso DATA/MAIN.SCM -o main.scm
```

### 4. Compilar no Sanny Builder (uma vez, no computador)

Este é o único passo fora do celular — o Sanny Builder é um programa Windows:

1. no PC: abra o `main.scm`, modo **"GTA SA PS2 v1.0"**;
2. **decompile** (o Sanny gera o código-fonte do jogo inteiro);
3. cole a thread do `safuel` (bloco `SAFUEL`) no fim do arquivo;
4. **compile** para um `main.scm` novo;
5. confira o tamanho: precisa ser **≤** o número do passo 2. Se passou, apague
   código morto do script original (o `main.scm` de SA tem ~5.000 linhas de
   debug que nunca rodam) ou desative features;
6. mande o `main.scm` novo de volta para o iPhone (AirDrop, Arquivos, iCloud).

> Não existe (hoje) forma de pular esse passo: compilar `main.scm` exige um
> compilador de SCM, e o `main.scm` do seu disco precisa ser **decompilado**
> primeiro. Escrever isso de zero, sem nunca ter visto o seu arquivo, é receita
> para brickar o jogo — então prefiro não te vender essa ilusão.

### 5. Aplicar no iPhone

```sh
python3 -m safuel iso replace ~/Documents/gta-sa.iso DATA/MAIN.SCM --file main_novo.scm
```

O `replace` grava **no mesmo LBA** (nenhum setor se move — é o que o PS2 gosta),
atualiza o tamanho no registro de diretório e **confere por hash** na hora:

```
original: 3.474.036 bytes · novo: 3.468.912 bytes (-5.124)
[ok] DATA/MAIN.SCM trocado no lugar (nenhum LBA movido) e conferido por hash
```

Se o arquivo novo for **maior**, o comando recusa (é proteção, não preguiça).

### 6. Jogar

Reimporte a ISO no ARMSX2 (a pasta/arquivo continua a mesma: o emulador lê do
disco na hora) e **comece um save novo** — script diferente = save antigo
incompatível.

### 7. Voltar atrás

Guarde uma cópia do `main.scm` original (passo 3) e:

```sh
python3 -m safuel iso replace ~/Documents/gta-sa.iso DATA/MAIN.SCM --file main.scm
```

## Limites e avisos

* **Espaço**: o patch é no lugar, então não precisa de outros 4 GB livres — mas
  um backup da ISO (se você quiser) precisa.
* **Save**: comece um novo. O script mudou.
* **Versão**: o `main.scm` compilado tem que ser do **seu** jogo (NTSC v1 ≠ v2 ≠
  PAL). Compilar para a versão errada = tela preta.
* **Tamanho**: crescer o `main.scm` é o erro clássico. O `iso check` te dá o
  teto; o `iso replace` te impede de passar.
* **Cheats/pnach** continuam funcionando normalmente por cima.

## O que falta deste lado

A thread `SAFUEL` em GTA3Script (consumo por velocidade/aceleração, pane seca,
postos por coordenada, cobrança no dinheiro, textos na tela) é o próximo item —
ela vai em `mods/fuel_ps2.txt`, pronta para colar no Sanny, com a lista de
opcodes usados e o que conferir em cada versão.

Enquanto isso, todo o resto já está pronto e testado: `iso check/list/extract/
replace` (10 testes), a física em `safuel/physics.py` (que serve de
especificação numérica para a thread) e o cadastro de postos
(`safuel station ...`), cujas coordenadas você pode reaproveitar no script.
