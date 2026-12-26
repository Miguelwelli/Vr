# O que foi testado nesta versão

Esta é a versão com o layout "Azul Lume". **Nenhum APK foi compilado e nenhum aparelho ou
emulador rodou este código ainda**: o ambiente onde ele foi escrito não tinha JDK, nem Android SDK,
nem acesso a `dl.google.com`, nem `/dev/kvm`. Por isso o documento separa o que foi verificado de
fato, o que não foi, e o roteiro para fechar a conta na TV.

---

## 1. Verificado neste ambiente

| Verificação | Comando | Resultado |
| --- | --- | --- |
| Sintaxe de todos os arquivos Java (parser Java, não compilador) | `node tools/check/parse.mjs` | 22/22 arquivos sem erro (20 do app + 2 de teste) |
| Contrato entre classes e API mínima | `python3 tools/check/check.py` | 0 avisos |
| Geometria da tela inicial | `python3 tools/check/layout.py` | 32/32 checagens |
| Contraste dos textos | `node skills/apple-design/scripts/contrast.mjs` | ver tabela abaixo |
| Prévia HTML (JavaScript, tags e zonas de foco) | `python3 tools/check/preview.py` | 3/3 checagens |
| JSON/XSD do manifesto | conferência manual contra o `build-lume.sh` | serviço e permissões declarados |

### O que cada uma garante

- **Sintaxe.** O parser aceita os 22 arquivos, inclusive os três novos (`Icons.java`,
  `NowPlaying.java`, `MediaService.java`) e o `Launcher.java` reescrito. Isso **não** substitui o
  `javac`: erro de tipo só aparece na compilação.
- **Contrato.** Todo `v.algo` usado por `Store`, `ControlCenter`, `ControlGlass`, `ControlDeck`,
  `Music` e `HomeActivity` existe em `Launcher`, `Glass` ou `View`, e nenhuma chamada sem receptor
  em `Launcher.java` ficou órfã. Também garante que `getNetworkCapabilities`,
  `areAnimatorsEnabled`, `canRequestPackageInstalls` e `RECEIVER_EXPORTED` continuam isolados em
  `SdkCalls.java` com guarda de `SDK_INT`.
- **Prévia.** O JavaScript da página passa por `node --check`, as tags abrem e fecham na ordem
  certa e há 14 elementos navegáveis marcados. Não é renderização: isso só no navegador.
- **Geometria.** As constantes reais de `Launcher.java` e `NowControls.java` são lidas e
  conferidas: margens, distância entre pílulas, capa × texto, transporte × barra, terceiro card de
  "Continuar assistindo" fora da tela (1420 > 1280), simetria dos seis cards dentro do painel,
  altura do painel dentro da margem inferior.

### Contraste (regra `accessibility.md › Vision`: 4,5:1 até 17 pt)

| Combinação | Antes do véu | Depois do véu |
| --- | --- | --- |
| branco sobre `#0A4FE0` | 6,55:1 | 6,55:1 ou mais |
| branco sobre `#1557E6` | 5,94:1 | 5,94:1 ou mais |
| branco sobre `#2078F2` | 4,17:1 | **5,89:1** com 25% de véu |
| branco sobre `#2E9BFF` | **2,90:1 reprovava** | **5,17:1** com 35% de véu |
| `#E8F2FF` sobre `#2E9BFF` | 2,51:1 | **5,38:1** com 45% de véu |

O véu do rodapé (`skyBottom`, 0 → 50% de `#00183F` entre y=336 e y=720) existe por causa desta
tabela. Sem ele a barra de progresso e o rótulo dos favoritos ficariam ilegíveis na TV.

## 2. Não verificado (e por quê)

| Item | Motivo | O que fazer |
| --- | --- | --- |
| Compilação (`javac`/Gradle) | sem JDK e sem SDK no ambiente | `./gradlew :app:assembleDebug` |
| Instalação e execução | sem emulador (sem `dl.google.com`, sem KVM) | `tools/emulador-android7.sh` |
| Sessões de mídia reais | exige aparelho com apps tocando | roteiro abaixo, itens 4 e 5 |
| Desempenho na RK3229 | exige a box | roteiro abaixo, item 8 |
| Toque/gesto em tela sensível | exige aparelho | roteiro abaixo, item 7 |
| Renderização da prévia HTML | sem navegador no ambiente | abrir `preview/index.html` |

## 3. Roteiro na TV Box

1. **Instalar** o APK (ou a variante de teste, `build-lume.sh --teste`, que aparece como
   "Lume TV Teste" e não substitui a tela inicial).
2. **Abrir.** Conferir: gradiente azul sem banding, ondas discretas à direita, três pílulas no topo
   esquerdo, hora e data reais no topo direito, painel de vidro com seis apps no rodapé.
3. **Foco.** Setas percorrendo as cinco zonas; anel branco em cada item; o card do dock cresce ao
   receber foco; sair do dock e voltar mantém o card.
4. **Permissão.** Na primeira execução aparece o diálogo "Tocando agora". Tocar em "Abrir ajustes",
   marcar **Lume TV** em Acesso a notificações e voltar.
5. **Tocando agora.** Abrir YouTube/Spotify e dar play; voltar ao launcher (Home). A capa, o título,
   o app, o progresso e o tempo restante devem refletir a sessão. Testar Anterior, Pausar, Próxima
   e Ouvir. Pausar no app e conferir que o botão passa a mostrar ▶.
6. **Continuar assistindo.** Deixar um vídeo em 20% e sair do app. O card deve aparecer com a barra
   vermelha no ponto certo, o nome do app e o título em duas linhas. Fechar o app e remover a
   sessão: a seção deve **desaparecer** por inteiro, sem espaço vazio.
7. **Mouse.** Conectar um mouse (ou usar o ar): passar sobre pílulas, transporte, cards e dock deve
   mover o foco; clicar deve ativar o mesmo item que o OK.
8. **Estabilidade.** Usar por 15 minutos alternando mídia, dock, grade de apps, Store e Central.
   Nenhuma tela preta, atraso de foco ou reinício. Se algo falhar, fotografar a tela de erro
   (ela mostra o nome da exceção e a API).
9. **Funções preservadas.** Editar o dock (segurar OK num favorito), abrir a grade pela pílula
   **Apps**, buscar pelo teclado, trocar o papel de parede na Central (a opção "Azul Lume" volta ao
   gradiente), Store com download e instalação, perfis principal/visitas, descanso automático.
10. **Regressão do player.** Abrir Lume Música, tocar uma faixa, voltar: o áudio continua e o painel
    "Tocando agora" passa a mostrar o player interno com capa e progresso.

## 4. Limites e hipóteses (o que pode dar errado)

- **Sessão de mídia é opcional no Android.** Um app pode tocar áudio sem publicar sessão; nesse caso
  ele não aparece. Netflix, por exemplo, publica sessão na maioria das versões de TV, mas isso varia
  por firmware. A tela foi desenhada para o caso "sem dado": as seções somem sem quebrar o layout.
- **Acesso a notificações** é o único caminho para ler sessões sem ser app de sistema. Se o usuário
  negar, o launcher continua útil, só sem as duas seções de mídia.
- **Capa de sessão.** Só aparece se o app publicar `METADATA_KEY_ART`; sem capa o card usa o degradê
  do app. Bitmaps maiores que 512 px são reduzidos na thread de trabalho.
- **Custo de desenho.** O fundo é um gradiente + 9 círculos por quadro, os cards reutilizam bitmaps
  rasterizados uma vez e a sombra é uma textura pronta. Ainda assim, a fluidez na RK3229 não foi
  medida; o modo leve do launcher (`lite`) reduz a mola do foco e os brilhos.
- **Armazenamento** usa `StatFs` do diretório de dados (o que o processo pode ver), não o total
  físico quando há partições separadas.
- **Papel de parede + gradiente.** "Azul Lume" é o padrão; os quatro papéis antigos continuam
  disponíveis e aparecem por cima do gradiente com véu.

## 5. Histórico

Os testes da versão 2.4 (emuladores API 21 e API 25, player WebView, Store, Central) descreviam a
interface anterior. Das conclusões daquele documento nada foi invalidado no que diz respeito ao
player, à Store e à Central; o que mudou é a tela inicial.
