# Design "Azul Lume"

Documento de referência do layout novo da tela inicial. Todos os números aqui são os mesmos
usados em `app/src/main/java/br/lume/tv/Launcher.java` e em `preview/index.html`; há um script
que compara os dois com a geometria esperada (`tools/check/layout.py`).

A revisão de design usou a skill **apple-design** (vendorizada em `skills/apple-design/`). As
páginas da HIG citadas abaixo foram lidas dessa cópia. As seções específicas de tvOS não estão
nessa cópia, então o que depende de TV fica marcado como julgamento meu.

---

## 1. O que a tela faz

Uma TV Box liga na TV e precisa responder a três perguntas, nesta ordem:

1. **o que está tocando agora** (e como pausar, avançar ou abrir o app);
2. **onde eu parei** (continuar assistindo);
3. **abrir um app** (os seis favoritos, e todos os outros atrás de um botão).

Tudo o mais — Store, Central de controle, busca, papéis de parede, store de apps — continua
existindo, mas sai da primeira camada.

## 2. Tokens

### Cor

| Token | Valor | Papel |
| --- | --- | --- |
| `SKY_TOP` | `#0A4FE0` | início do gradiente (topo/esquerda) |
| `SKY_BOTTOM` | `#2E9BFF` | fim do gradiente (canto inferior direito) |
| `INK` | `#FFFFFF` | texto principal, ícones |
| `INK_SOFT` | `#E8F2FF` | texto secundário com 18 px ou mais |
| `INK_LABEL` | `#F2F8FF` | rótulos de seção com 12–14 px |
| `INK_DARK` | `#0D2A63` | tinta sobre pílula branca |
| `RED` | `#FF3B30` | progresso de vídeo em "Continuar assistindo" |
| vidro | branco 13% + borda branca 38% | pílulas e botões redondos |
| painel | branco 8% a 24% + borda branca 46% | painel dos favoritos |
| véu do topo | `#001A52` 40% → 0 | contraste do relógio e das pílulas |
| véu do rodapé | `#00183F` 0 → 50% | contraste de texto sobre o azul claro |

Os dois véus existem por um motivo medido, não estético: **branco sobre `#2E9BFF` puro dá 2,90:1**
e reprovaria em qualquer texto. Depois do véu a pior combinação da tela fica em 5,1:1.

### Contraste medido

Números calculados com `node skills/apple-design/scripts/contrast.mjs --fg … --bg …` e com a
mistura do véu sobre o gradiente. A regra citada é `accessibility.md › Vision`: "Up to 17 pts:
4.5:1"; 18 pt ou negrito: 3:1.

| Combinação | Contraste | Situação |
| --- | --- | --- |
| branco sobre `#0A4FE0` (topo, com véu) | 6,55:1 e sobe com o véu | passa |
| branco sobre `#1557E6` (meio) | 5,94:1 | passa |
| branco sobre `#2078F2` + véu 25% | 5,89:1 | passa |
| branco sobre `#2E9BFF` + véu 35% | 5,17:1 | passa (era 2,90:1 sem véu) |
| `#E8F2FF` sobre `#2E9BFF` + véu 45% | 5,38:1 | passa |
| `#0D2A63` sobre pílula branca | 13,74:1 | passa com folga |
| vermelho `#FF3B30` como barra sobre card | não é texto | informa junto com a posição do card |

O vermelho nunca é o único sinal de progresso: a barra também tem comprimento, e o card tem o
título — o que atende "convey information with more than color alone"
(`accessibility.md › Vision`).

### Tipografia

| Uso | Tamanho / peso |
| --- | --- |
| Título do que está tocando | 38 / negrito |
| Artista · álbum | 19 / regular |
| Rótulo de seção ("TOCANDO AGORA", "CONTINUAR ASSISTINDO") | 14 / medium, caixa alta |
| Nome nas pílulas do topo | 19 / medium |
| Hora | 27 / negrito · data 13 / regular |
| Título de card de vídeo | 15 / medium, no máximo 2 linhas |
| Nome do app no card | 12 / medium |
| Tempos da barra | 14 / regular |

Fonte: família do sistema (`sans-serif`, `sans-serif-medium`, `sans-serif-bold`), como o resto do
launcher. Não há fonte embutida além da que o player de música já carrega — o que também evita
peso no APK.

### Forma, espaço e movimento

| Item | Valor |
| --- | --- |
| margem segura | 64 px nas laterais, 34 px no topo, 36 px no rodapé |
| raio das pílulas | 23 px (altura 46 → pílula pura) |
| raio do card de favorito | 18 px |
| raio do card de vídeo | 14 px |
| raio do painel do rodapé | 36 px |
| raio do anel de foco | acompanha o elemento, 3 px de espessura |
| alvo mínimo de toque | 32 px de raio nos controles; 44 px de altura nas pílulas |
| escala do card em foco | 1,055× (favoritos), 1,045× (grade), 1,035× (vídeo) |
| animação de foco | mola de ~0,34 s (mesma curva do launcher 2.4) |
| rolagem de "Continuar" | 0,26 s, com o terceiro card cortado na borda |

A margem de 64 px é maior que a margem de 40 px do projeto anterior: TVs baratas costumam cortar
2% a 5% de cada lado (`layout.md › Guides and safe areas`, que trata de *safe area* — aplicar o
conceito a overscan de TV é julgamento meu).

### Vidro

O painel do rodapé e as pílulas usam a mesma receita: preenchimento branco translúcido, gradiente
de borda claro em cima e um brilho difuso nas pontas. `materials.md › Liquid Glass` pede que o
vidro fique "for controls and navigation", não no conteúdo — por isso os cards de app **não** são
vidro: eles têm cor própria, derivada do ícone do app. Sobre fundo claro e vivo, a mesma página
recomenda um véu escuro de 35% para manter legibilidade; é o que o véu do rodapé faz (0 a 50%).

## 3. Mapa da tela (1280 × 720)

```
(0,0)                                                              (1280,0)
┌────────────────────────────────────────────────────────────────────────┐
│ [Store][Apps][Configurações]                    13:46  (o) (▤)         │  y 34..80
│                                                 Sábado, 26 de dez.     │
│                                                                        │
│  ┌──────┐  TOCANDO AGORA · LUME MÚSICA        CONTINUAR ASSISTINDO     │  y 206..320
│  │ capa │  Na Laje                             ┌────┐┌────┐┌────┐ …    │  y 244..377
│  │ 152  │  Nilo · Busca        ┌──┐┌──┐┌──┐ [Ouvir]                    │  y 342..394
│  └──────┘                     │◀ ││▶ ││ ▶│                              │
│  0:16 ─────────────────────────────────────────────────────── −6:02    │  y 462..492
│                                                                        │
│  APLICATIVOS FAVORITOS                                                 │  y 500..512
│  ╭──────────────────────────────────────────────────────────────────╮  │
│  │  ▢    ▢    ▢    ▢    ▢    ▢                                      │  │  y 520..684
│  ╰──────────────────────────────────────────────────────────────────╯  │
└────────────────────────────────────────────────────────────────────────┘
```

Coordenadas exatas (todas em `Launcher.java`):

| Bloco | x | y |
| --- | --- | --- |
| pílulas | 64 / 200 / 326 (larguras 122 / 114 / 208) | 34, altura 46 |
| hora e data | alinhadas à direita em 1116 | 48 / 71 |
| discos Wi-Fi e armazenamento | centros 1150 e 1198 | centro 54, raio 18 |
| capa | 64, 152 × 152 | 206 |
| texto do "Tocando agora" | 244, limite 624 | 230 / 284 / 316 |
| transporte | centros 262 / 316 / 370, raios 21 / 26 / 21 | 368 |
| pílula "Ouvir" | 406, largura 132, altura 44 | centro 368 |
| barra de progresso | 64, largura 1088 | 462, altura 6 |
| "Continuar assistindo" | 680 | rótulo 226, cards 244, 236 × 133, passo 252 |
| painel dos favoritos | 64, 1152 × 164, raio 36 | 520 |
| seis cards | 77 + 190·i, 176 × 136 | 534 |
| grade de apps | 64 + 192·i, 176 × 99 | 172 + 124·linha |

O terceiro card de "Continuar assistindo" termina em 1420 px, ou seja **fora da tela**: é o sinal
de que a faixa rola. Este número é conferido pelo script de layout.

## 4. Foco e navegação

Cinco zonas: `Z_PILLS`, `Z_STATE`, `Z_NOW`, `Z_WATCH`, `Z_DOCK`. O foco é sempre
`(zone, index)`, e o `index` do dock é lembrado quando o foco sai dele.

| De | ← | → | ↑ | ↓ |
| --- | --- | --- | --- | --- |
| pílulas (0..2) | pílula anterior | próxima pílula, depois relógio | — | "Tocando agora", senão "Continuar", senão favoritos |
| relógio/estado (0..2) | anterior, depois última pílula | próximo estado | — | "Continuar", senão "Tocando", senão favoritos |
| transporte (0..3) | Anterior | play/pause → Próxima → Ouvir → "Continuar" | pílulas | favoritos |
| "Continuar" (0..n) | "Ouvir", se existir | próximo card (rola) | estado | favoritos, no card mais próximo do eixo |
| favoritos (0..5) | card anterior (e Store no primeiro) | próximo card | "Continuar" se o card está à direita dele; senão "Tocando"; senão pílulas | — |

Regras que vêm da HIG e foram aplicadas:

- **todo elemento alcançável pelo D-pad** — `focus-and-selection.md › Best practices` diz que em
  plataformas com foco direcional "you need to make sure that people can bring focus to every
  element". Por isso o relógio, o Wi-Fi e o armazenamento também recebem foco, mesmo sendo só
  informativos: eles têm ação (abrir ajustes de rede, ver armazenamento).
- **o foco nunca se move sozinho** — a mesma seção pede para não mudar o foco sem interação.
  Quando a seção "Continuar assistindo" some (nenhuma sessão), o foco volta para o dock em vez de
  desaparecer.
- **anel de foco de 3 px + halo** em todos os elementos, e o card em foco cresce. A HIG sugere
  anel para campos e destaque para listas; aqui os dois aparecem juntos porque a distância de
  sofá pede o anel (julgamento meu, a cópia da HIG usada não tem a seção de tvOS).
- **descrição falada** (`setContentDescription`) atualizada a cada mudança de foco, para quem usa
  leitor de tela ou para quem só ouve a TV.

## 5. Dados reais

| Seção | Fonte | Quando não há dado |
| --- | --- | --- |
| hora e data | `SimpleDateFormat("HH:mm")` e `"EEEE, d 'de' MMMM"`, locale pt-BR, fuso do aparelho | nunca: sempre há hora |
| Wi-Fi | `ConnectivityManager` via `SdkCalls.network()` | ícone com corte diagonal quando "Sem conexão" |
| armazenamento | `StatFs` em `Environment.getDataDirectory()` | ícone sem barra de ocupação |
| Tocando agora | `MediaSessionManager.getActiveSessions()` (título, artista, álbum, capa, duração, posição, estado) e, como segunda fonte, o player interno do Lume | estado vazio explícito: "Nada tocando agora" |
| Continuar assistindo | as mesmas sessões, filtradas por duração ≥ 60 s e progresso entre 2% e 98,5% | **a seção inteira desaparece** |
| favoritos | apps instalados, na ordem fixada pelo usuário (`Catalog.dock`) | seis espaços preenchidos com os atalhos embutidos |

Nada de conteúdo inventado: sem sessão de mídia não há card, e o card nunca mostra um título que
o app de origem não publicou. A capa só aparece se o app publicar `METADATA_KEY_ART`; sem capa, o
card fica com o degradê do app e o nome dele.

## 6. O que mudou em relação ao 2.4

| Antes | Agora |
| --- | --- |
| fundo fotográfico + "hero" do app em foco no centro | gradiente azul vivo com ondas, fixo |
| dock de seis tiles 16:9 na base, herói grande no meio | faixa "Tocando agora" + "Continuar assistindo" + painel de seis cards grandes |
| pílula Store e pílula de hora no topo | três pílulas (Store, Apps, Configurações) + hora, data, Wi-Fi e armazenamento |
| grade de apps com todos os apps na própria tela inicial | grade atrás da pílula "Apps", com os mesmos atalhos embutidos |
| foco por linha/coluna do dock + linha 0 | cinco zonas com foco lembrado por zona |

Funções preservadas: abrir apps, fixar/editar o dock, recentes, busca por teclado, Central de
controle (volume, redes, perfis, descanso), Lume Store (catálogo, download, instalação),
Lume Música com WebView e capa, papéis de parede (agora com a opção "Azul Lume" como padrão),
perfis principal/visitas, descanso com paisagens, pílula de volume, tela de erro fotografável.
