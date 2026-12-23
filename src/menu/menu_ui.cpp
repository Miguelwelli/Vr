#include "menu/menu_ui.hpp"

#include <cstdio>

#include "menu/features.hpp"
#include "natives/natives.hpp"
#include "ps4/platform.hpp"
#include "config.hpp"

namespace MenuUI {

namespace {

// IDs de controle no PS4 (grupo 0), mapeamento auditado em console:
//  * Direcoes do D-Pad POR VERSAO (provado no log de console 01.05):
//    01.05 -> script-pad 232-235 (la os frontend 187-190 derivam dos
//    eixos do analogico: 187+203+244 acendem juntos ao empurrar pra
//    baixo); 01.38+ -> frontend 187-190 (padrao dos menus verificados);
//  * NOTA 01.05: empurrar o analogico pra baixo tambem acende o
//    touchpad (244) no jogo - navegar com os BOTOES do D-Pad;
//  * X201 O202 Quadrado203 L1 205 R1 206 e Touchpad244: IDs de acao
//    lidos no grupo 0 (X/Touchpad/L1+Direita provados em console);
//  * fallback fisico: Quadrado=22 (JUMP).
// Leituras por estado (nao so JUST_PRESSED, que o jogo pode consumir
// antes do nosso tick em builds antigos) com bordas detectadas por nos
// + debounce. O ID 79 NAO e lido como "voltar": e INPUT_VEH_LOOK_BEHIND
// (clique do analogico direito), que disparava cancelamentos fantasmas.
constexpr int kCtrlDown   = 187;
constexpr int kCtrlUp     = 188;
constexpr int kCtrlLeft   = 189;
constexpr int kCtrlRight  = 190;
constexpr int kCtrlAccept = 201; // X (Cross)
constexpr int kCtrlCancel = 202; // O (Circle)
constexpr int kCtrlSquare = 203; // Quadrado
constexpr int kCtrlL1     = 205;
constexpr int kCtrlR1     = 206;

constexpr int kCtrlPadUp    = 232;
constexpr int kCtrlPadDown  = 233;
constexpr int kCtrlPadLeft  = 234;
constexpr int kCtrlPadRight = 235;
constexpr int kCtrlTouchpad = 244; // botao fisico touchpad do DualShock 4

// Eixos analogicos (para navegacao intencional com histerese).
constexpr int kAxisFrontendX = 195;
constexpr int kAxisFrontendY = 196;
constexpr int kAxisLeftX     = 218;
constexpr int kAxisLeftY     = 219;
constexpr int kAxisRightX    = 220;
constexpr int kAxisRightY    = 221;

constexpr int kCtrlCrossGameplay  = 18; // fallback do X (SKIP_CUTSCENE e ligado ao Cross no PS4)
constexpr int kCtrlSquareGameplay = 22; // Quadrado (JUMP) no PS4

constexpr float kMenuX      = 0.82f;
constexpr float kMenuWidth  = 0.24f;
constexpr float kHeaderY    = 0.14f;
constexpr float kHeaderH    = 0.075f;
constexpr float kSubBarH    = 0.032f;
constexpr float kRowH       = 0.034f;

struct Theme {
    const char* name;
    Color       accent;
    Color       header_text;
    Color       background;
    Color       highlight;
    Color       text;
};

constexpr Theme kThemes[] = {
    { "GoldHEN Dourado", {218, 165,  32, 235}, { 15,  15,  15, 255}, { 14,  14,  18, 205}, {218, 165,  32, 220}, {245, 245, 245, 255} },
    { "Neon Ciano",      {  0, 195, 235, 235}, { 10,  15,  20, 255}, { 10,  14,  22, 205}, {  0, 195, 235, 210}, {240, 250, 255, 255} },
    { "Vermelho",        {205,  35,  45, 235}, {255, 255, 255, 255}, { 16,  12,  14, 205}, {205,  35,  45, 215}, {245, 245, 245, 255} },
    { "Esmeralda",       { 35, 190, 105, 235}, { 12,  15,  12, 255}, { 12,  18,  14, 205}, { 35, 190, 105, 215}, {245, 255, 245, 255} },
};

State       g_state;
const char* g_title    = nullptr;
const char* g_subtitle = nullptr;
const char* g_desc     = nullptr;

bool g_pressed_select = false;
bool g_pressed_left   = false;
bool g_pressed_right  = false;

const Theme& ActiveTheme() {
    int idx = g_state.theme_index;
    const int count = static_cast<int>(sizeof(kThemes) / sizeof(kThemes[0]));
    if (idx < 0 || idx >= count) idx = 0;
    return kThemes[idx];
}

void DrawRect(float x, float y, float w, float h, Color c) {
    GRAPHICS::DRAW_RECT(x, y, w, h, c.r, c.g, c.b, c.a);
}

void PlaySound(const char* name) {
    if (!Features::GetSettings().menu_sound) return;
    AUDIO::PLAY_SOUND_FRONTEND(-1, name, "HUD_FRONTEND_DEFAULT_SOUNDSET", true);
}

// Estado fisico (pressed) de um controle, GRUPO 0 apenas. No PS4 a
// variante que enxerga os botoes durante o gameplay e a "disabled"
// (o jogo desabilita os controles frontend nesse momento), entao
// lemos as duas variantes no grupo 0. NAO ler o grupo 2: nele os
// controles frontend sao derivados dos eixos do analogico (testado
// em console: empurrar o analogico disparava abrir/fechar e navegacao
// invertida). As bordas de subida sao detectadas por nos mesmos
// (frame anterior x atual), sem depender so de
// IS_CONTROL_JUST_PRESSED, que em builds antigos o jogo pode consumir
// antes do nosso tick.
bool PressedCtl(int ctrl) {
    return PAD::IS_CONTROL_PRESSED(0, ctrl) || PAD::IS_DISABLED_CONTROL_PRESSED(0, ctrl);
}
bool JustPressedCtl(int ctrl) {
    return PAD::IS_DISABLED_CONTROL_JUST_PRESSED(0, ctrl);
}
bool AnyPressed2(int a, int b) { return PressedCtl(a) || PressedCtl(b); }

struct Buttons {
    bool up = false, down = false, left = false, right = false;
    bool accept = false, cancel = false, square = false;
    bool l1 = false, r1 = false, touchpad = false;
};

// Fonte das direcoes conforme a versao detectada (setado por frame).
bool g_use_script = true;
bool g_use_front  = true;

Buttons ReadButtons() {
    Buttons b;
    // Direcoes conforme g_use_script/g_use_front (setado por versao
    // em HandleInput) - ver a nota de mapeamento no topo do arquivo.
    b.up       = (g_use_script && PressedCtl(kCtrlPadUp)) || (g_use_front && PressedCtl(kCtrlUp));
    b.down     = (g_use_script && PressedCtl(kCtrlPadDown)) || (g_use_front && PressedCtl(kCtrlDown));
    b.left     = (g_use_script && PressedCtl(kCtrlPadLeft)) || (g_use_front && PressedCtl(kCtrlLeft));
    b.right    = (g_use_script && PressedCtl(kCtrlPadRight)) || (g_use_front && PressedCtl(kCtrlRight));
    b.accept   = AnyPressed2(kCtrlAccept, kCtrlCrossGameplay);
    b.cancel   = PressedCtl(kCtrlCancel); // so o O (202); ver nota sobre o ID 79
    b.square   = AnyPressed2(kCtrlSquare, kCtrlSquareGameplay);
    b.l1       = PressedCtl(kCtrlL1);
    b.r1       = PressedCtl(kCtrlR1);
    b.touchpad = PressedCtl(kCtrlTouchpad);
    return b;
}

Buttons g_prev_buttons;

bool RisingEdge(bool now, bool prev) { return now && !prev; }

// Borda de um botao: subida detectada pelo estado OU just-pressed
// (variante disabled) de qualquer um dos seus IDs.
bool ButtonEdge(bool now, bool prev, int a, int b) {
    return (now && !prev) || (a >= 0 && JustPressedCtl(a)) || (b >= 0 && JustPressedCtl(b));
}

float AbsF(float v) { return v < 0.0f ? -v : v; }

// ---- Eixos do analogico (195/196 frontend, 218/219 script left) ----
// GET_CONTROL_VALUE devolve o eixo assinado (-1..1, centro 0) e eixo
// morto/sem handler devolve 0.0 = neutro (falha segura). NAO usar
// GET_CONTROL_NORMAL_VALUE aqui: nela eixo morto vale 0.0 e a
// conversao x2-1 vira "totalmente pra cima" travado (bug da v1.05.5:
// menu rolando sozinho sem parar). A navegacao por analogico e'
// intencional e com histerese (engage >0.55, libera <0.25), para nao
// vazar para o toggle nem piscar na zona morta.
struct Axes {
    float fx = 0, fy = 0, lx = 0, ly = 0;
};

float AxisValue(int ctrl) {
    const float v = PAD::GET_CONTROL_VALUE(0, ctrl);
    // Clamp de sanidade: NaN ou valor absurdo (leitura inesperada)
    // vira neutro - nunca defensor fantasma travado.
    return (v >= -1.5f && v <= 1.5f) ? v : 0.0f;
}

Axes ReadAxes() {
    Axes a;
    a.fx = AxisValue(kAxisFrontendX);
    a.fy = AxisValue(kAxisFrontendY);
    a.lx = AxisValue(kAxisLeftX);
    a.ly = AxisValue(kAxisLeftY);
    return a;
}

int g_stick_v = 0; // -1 cima, 0 neutro, 1 baixo
int g_stick_h = 0; // -1 esquerda, 0 neutro, 1 direita

struct StickEdges {
    bool up = false, down = false, left = false, right = false;
};

StickEdges UpdateStickEdges(const Axes& a) {
    StickEdges e;
    const float vy = AbsF(a.fy) >= AbsF(a.ly) ? a.fy : a.ly;
    const float vx = AbsF(a.fx) >= AbsF(a.lx) ? a.fx : a.lx;
    if (g_stick_v == 0) {
        if (vy < -0.55f)     { g_stick_v = -1; e.up = true; }
        else if (vy > 0.55f) { g_stick_v = 1;  e.down = true; }
    } else if (AbsF(vy) < 0.25f) {
        g_stick_v = 0;
    }
    if (g_stick_h == 0) {
        if (vx < -0.55f)     { g_stick_h = -1; e.left = true; }
        else if (vx > 0.55f) { g_stick_h = 1;  e.right = true; }
    } else if (AbsF(vx) < 0.25f) {
        g_stick_h = 0;
    }
    return e;
}

// ---- Sonda de diagnostico de entrada ----
// Registra transicoes dos IDs candidatos (grupos 0 e 2 x normal/
// disabled) e amostras dos eixos no log do plugin. Objetivo: mapear
// em console qual ID cada botao/analogico dispara nesta build, para
// fixar o mapeamento com dados (nao no chute). A leitura nao tem
// efeito colateral; throttle de ~150ms por celula limita o log.
struct ProbeCell { bool prev = false; uint32_t last_frame = 0; };
constexpr int kProbeIds[] = { 187, 188, 189, 190, 201, 202, 203, 205, 206, 232, 233, 234, 235, 244 };
constexpr int kProbeIdCount = static_cast<int>(sizeof(kProbeIds) / sizeof(kProbeIds[0]));
ProbeCell g_probe[kProbeIdCount][4]; // [id][grupo 0/2 x normal/disabled]
uint32_t g_probe_lines = 0;
uint32_t g_probe_ax_frame = 0;
// Espelho das ultimas transicoes para o diagnostico NA TELA (o usuario
// le os numeros direto da tela, sem precisar extrair o arquivo de log).
char g_probe_ring[12][72]{};
int  g_probe_ring_next = 0;
Axes g_last_axes{};


// Abertura v1.06.4: o menu abre sozinho no primeiro frame (uma vez
// por sessao) e o botao de abrir nunca fecha - ver HandleInput.
bool g_auto_opened = false;
int  g_touchpad_hold = 0;

bool ProbePressed(int grp, int var, int id) {
    return var ? PAD::IS_DISABLED_CONTROL_PRESSED(grp, id)
               : PAD::IS_CONTROL_PRESSED(grp, id);
}

void ProbeSample(const Axes& a) {
    if (g_probe_lines > 6000) return;
    const uint32_t f = g_state.frame_counter;
    const int open = g_state.IsOpen() ? 1 : 0;
    for (int i = 0; i < kProbeIdCount; ++i) {
        const int id = kProbeIds[i];
        for (int cell = 0; cell < 4; ++cell) {
            const int grp = (cell & 2) ? 2 : 0;
            const int var = (cell & 1) ? 1 : 0;
            const bool now = ProbePressed(grp, var, id);
            ProbeCell& c = g_probe[i][cell];
            if (now != c.prev) {
                if (f - c.last_frame >= 9) {
                    Platform::Log("probe f=%llu id=%d g=%d %s->%d open=%d fx=%.2f fy=%.2f",
                                  (unsigned long long)f, id, grp, var ? "dis" : "nor",
                                  now ? 1 : 0, open, (double)a.fx, (double)a.fy);
                    c.last_frame = f;
                    ++g_probe_lines;
                    // Tela: so presses e so a celula g0/dis (as 4
                    // celulas espelham o mesmo estado; releases e
                    // duplicatas so poluem a leitura da foto).
                    if (now && grp == 0 && var == 1) {
                        std::snprintf(g_probe_ring[g_probe_ring_next],
                                      sizeof(g_probe_ring[g_probe_ring_next]),
                                      "f%u id%d g0 dis->1 %s", f, id,
                                      open ? "OPEN" : "closed");
                        g_probe_ring_next = (g_probe_ring_next + 1) % 12;
                    }
                }
                c.prev = now;
            }
        }
    }
    const bool ax_hot = AbsF(a.fx) > 0.4f || AbsF(a.fy) > 0.4f ||
                        AbsF(a.lx) > 0.4f || AbsF(a.ly) > 0.4f;
    if ((ax_hot && f - g_probe_ax_frame >= 15) || f - g_probe_ax_frame >= 120) {
        Platform::Log("probe-ax f=%llu fx=%.2f fy=%.2f lx=%.2f ly=%.2f open=%d",
                      (unsigned long long)f, (double)a.fx, (double)a.fy,
                      (double)a.lx, (double)a.ly, open);
        g_probe_ax_frame = f;
        ++g_probe_lines;
    }
}

void DisableGameControls() {
    // IMPORTANTE (audit v1.05.8): NAO desabilitamos os botoes que
    // lemos (232-235, 201, 202, 203, 18): nesta build, desabilitar um
    // controle pode envenenar a leitura do estado na tick seguinte
    // (sintoma em console: o menu abre mas nenhum botao responde).
    // Desabilitamos so o que nao lemos: direcionais frontend 187-190
    // (o jogo tambem os desabilita no gameplay) e o touchpad (suprime
    // o menu de interacao). O jogo pode reagir a X/D-Pad atras do
    // menu - aceitavel; o menu le o estado normalmente.
    const int nav[] = { kCtrlDown, kCtrlUp, kCtrlLeft, kCtrlRight, kCtrlTouchpad };
    for (int ctrl : nav) {
        PAD::DISABLE_CONTROL_ACTION(0, ctrl, true);
    }
    const int exclusive[] = { kCtrlDown, kCtrlUp, kCtrlLeft, kCtrlRight };
    for (int ctrl : exclusive) {
        PAD::SET_INPUT_EXCLUSIVE(0, ctrl);
    }
    // Acoes de gameplay: o personagem nao anda/luta atras do menu.
    // 220/221 sao os eixos de camera (direito): congela a camera para
    // o analogico nao disputar input com o menu.
    const int blocked[] = { 19, 21, 22, 27, 37, 48, 85, 172, 173, 174, 175, 176, 177,
                            kAxisRightX, kAxisRightY };
    for (int ctrl : blocked) {
        PAD::DISABLE_CONTROL_ACTION(0, ctrl, true);
    }
}

void HandleInput() {
    ++g_state.frame_counter;
    g_pressed_select = false;
    g_pressed_left   = false;
    g_pressed_right  = false;

    // O touchpad e sempre uma das teclas de abertura: impede o menu
    // de interacao do jogo de abrir junto ao apertar o touchpad.
    if (!g_state.IsOpen()) {
        PAD::DISABLE_CONTROL_ACTION(0, kCtrlTouchpad, true);
    }

    // Ordem do frame: amostra botoes+eixos UMA vez (snapshot unico),
    // sonda de diagnostico e bordas; abrir/fechar e' decidido sobre
    // esse snapshot, e a navegacao por analogico so e' consumida com
    // o menu aberto (nada vaza para o toggle).
    // Fonte das direcoes por versao: 01.05 -> script-pad (o frontend
    // la' e' eixo de analogico); 01.38 -> frontend (padrao verificado);
    // desconhecida/137 -> os dois (diagnostico).
    const int ver = Natives::Invoker::DetectedVersion();
    g_use_script = (ver == 105 || ver == 0);
    g_use_front  = (ver == 138 || ver == 0);

    const Buttons now = ReadButtons();
    const Axes axes = ReadAxes();
    ProbeSample(axes);
    g_last_axes = axes;
    const StickEdges stick = UpdateStickEdges(axes);
    const Buttons edge = {
        ButtonEdge(now.up, g_prev_buttons.up, kCtrlPadUp, kCtrlUp),
        ButtonEdge(now.down, g_prev_buttons.down, kCtrlPadDown, kCtrlDown),
        ButtonEdge(now.left, g_prev_buttons.left, kCtrlPadLeft, kCtrlLeft),
        ButtonEdge(now.right, g_prev_buttons.right, kCtrlPadRight, kCtrlRight),
        ButtonEdge(now.accept, g_prev_buttons.accept, kCtrlAccept, kCtrlCrossGameplay),
        ButtonEdge(now.cancel, g_prev_buttons.cancel, kCtrlCancel, -1),
        ButtonEdge(now.square, g_prev_buttons.square, kCtrlSquare, kCtrlSquareGameplay),
        ButtonEdge(now.l1, g_prev_buttons.l1, kCtrlL1, -1),
        ButtonEdge(now.r1, g_prev_buttons.r1, kCtrlR1, -1),
        RisingEdge(now.touchpad, g_prev_buttons.touchpad), // caminho validado em console
    };
    g_prev_buttons = now;

    // Abertura (v1.06.4): o menu ABRE SOZINHO no primeiro frame do
    // hook e o botao de abrir NUNCA fecha:
    //  - Touchpad OU L1+Direita apenas ABREM (se estiver fechado);
    //  - fechar: O (Circle) na raiz, ou segurar o Touchpad por
    //    ~0.75s (45 frames) de proposito;
    //  - o toque do touchpad so conta com o analogico em zona neutra
    //    (na 01.05 empurrar o stick pra baixo tambem acende o 244:
    //    sem essa trava, o stick abria/fechava o menu sozinho);
    //  - sem exigencia de frames segurando nem cooldown de abertura
    //    (a regra antiga de 3 frames + 25 de cooldown fazia toques
    //    rapidos serem perdidos - "o botao as vezes nao funciona");
    //  - L1+Direita aceita as duas ordens (L1->Direita ou
    //    Direita->L1). Definicoes escolhe um atalho extra (2/3),
    //    tambem so' de abrir.
    if (!g_auto_opened) {
        g_auto_opened = true;
        g_state.OpenRoot();
    }

    const bool stick_neutral =
        AbsF(axes.lx) < 0.35f && AbsF(axes.ly) < 0.35f &&
        AbsF(axes.fx) < 0.50f && AbsF(axes.fy) < 0.50f;
    g_touchpad_hold = (now.touchpad && stick_neutral) ? g_touchpad_hold + 1 : 0;
    const bool touchpad_tap =
        (edge.touchpad || JustPressedCtl(kCtrlTouchpad)) && stick_neutral;
    const bool touchpad_long_close = (g_touchpad_hold >= 45);

    bool open_combo = touchpad_tap || (now.l1 && edge.right) || (now.right && edge.l1);
    switch (g_state.keybind_index) {
        case 2:  open_combo = open_combo || (now.right && edge.square); // segurar Direita + Quadrado
                 break;
        case 3:  open_combo = open_combo || (now.r1 && edge.square);    // R1 + Quadrado
                 break;
        default: break;
    }

    if (!g_state.IsOpen() && open_combo) {
        g_state.OpenRoot();
        PlaySound("YES");
        g_state.last_nav_frame = g_state.frame_counter;
        g_touchpad_hold = 0;
        return;
    }
    if (g_state.IsOpen() && touchpad_long_close) {
        g_state.Close();
        PlaySound("BACK");
        g_touchpad_hold = 0;
        return;
    }

    if (!g_state.IsOpen()) return;

    DisableGameControls();

    const bool can_repeat = (g_state.frame_counter - g_state.last_nav_frame) > 8;
    // Debounce: borda repetida muito perto da ultima acao e ignorada
    // (protege contra flicker de eixo do analogico e bordas fantasmas,
    // que faziam opcoes ligarem/desligarem sozinhas).
    const bool nav_gate_open = (g_state.frame_counter - g_state.last_nav_frame) >= 10;

    const bool held_up   = now.up || g_stick_v < 0;
    const bool held_down = now.down || g_stick_v > 0;

    if ((nav_gate_open && (edge.up || stick.up)) || (can_repeat && held_up)) {
        g_state.MoveUp(g_state.option_count); // contagem do frame anterior
        g_state.last_nav_frame = g_state.frame_counter;
        PlaySound("NAV_UP_DOWN");
    } else if ((nav_gate_open && (edge.down || stick.down)) || (can_repeat && held_down)) {
        g_state.MoveDown(g_state.option_count);
        g_state.last_nav_frame = g_state.frame_counter;
        PlaySound("NAV_UP_DOWN");
    }

    g_pressed_left   = nav_gate_open && (edge.left || stick.left);
    g_pressed_right  = nav_gate_open && (edge.right || stick.right);
    g_pressed_select = nav_gate_open && edge.accept;

    if (g_pressed_left || g_pressed_right) {
        g_state.last_nav_frame = g_state.frame_counter;
        PlaySound("NAV_UP_DOWN");
    }
    if (g_pressed_select) {
        g_state.last_nav_frame = g_state.frame_counter;
        PlaySound("SELECT");
    }

    // Voltar NAO passa pelo debounce: O precisa responder na hora,
    // logo apos abrir o menu ou confirmar uma opcao.
    if (edge.cancel) {
        g_state.last_nav_frame = g_state.frame_counter;
        PlaySound("BACK");
        g_state.GoBack();
    }
}

bool IsRowVisible(int row_idx, int& slot_out) {
    const int total   = g_state.option_count;
    const int max_vis = g_state.max_visible;
    int start = 0;
    if (total > max_vis && g_state.option_index >= max_vis) {
        start = g_state.option_index - max_vis + 1;
    }
    if (row_idx < start || row_idx >= start + max_vis) return false;
    slot_out = row_idx - start;
    return true;
}

float RowCenterY(int slot) {
    const float first_row_top = kHeaderY + (kHeaderH * 0.5f) + kSubBarH;
    return first_row_top + (static_cast<float>(slot) + 0.5f) * kRowH;
}

// Desenha uma linha; retorna true se ela e a selecionada.
bool DrawRow(const char* label, const char* right_text, Color right_color, const char* desc) {
    const int row_idx  = g_state.option_count++;
    const bool selected = (row_idx == g_state.option_index);
    if (selected && desc) g_desc = desc;

    int slot = 0;
    if (IsRowVisible(row_idx, slot)) {
        const Theme& t = ActiveTheme();
        const float y  = RowCenterY(slot);
        DrawRect(kMenuX, y, kMenuWidth, kRowH, selected ? t.highlight : t.background);

        const Color label_col = selected ? Color{15, 15, 15, 255} : t.text;
        DrawText(label, kMenuX - (kMenuWidth * 0.47f), y - 0.013f, 0.34f, label_col, 0, false, false);

        if (right_text && *right_text) {
            const Color badge_col = selected ? Color{15, 15, 15, 255} : right_color;
            DrawText(right_text, kMenuX + (kMenuWidth * 0.47f), y - 0.013f, 0.33f, badge_col, 0, false, true);
        }
    }
    return selected;
}

} // namespace

State& GetState() { return g_state; }

void OpenSubmenu(SubmenuId id) { g_state.OpenSubmenu(id); }
void GoBack() { g_state.GoBack(); }

void DrawText(const char* text, float x, float y, float scale, Color color, int font, bool center, bool right_align) {
    if (!text || !*text) return;
    HUD::SET_TEXT_FONT(font);
    HUD::SET_TEXT_SCALE(scale, scale);
    HUD::SET_TEXT_COLOUR(color.r, color.g, color.b, color.a);
    HUD::SET_TEXT_CENTRE(center);
    HUD::SET_TEXT_RIGHT_JUSTIFY(right_align);
    HUD::SET_TEXT_WRAP(0.0f, right_align ? x : 1.0f);
    HUD::SET_TEXT_DROP_SHADOW();
    HUD::BEGIN_TEXT_COMMAND_DISPLAY_TEXT("STRING");
    HUD::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(text);
    HUD::END_TEXT_COMMAND_DISPLAY_TEXT(x, y);
}

void Toast(const char* msg) {
    if (!msg || !*msg) return;
    HUD::BEGIN_TEXT_COMMAND_THEFEED_POST("STRING");
    HUD::ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME(msg);
    HUD::END_TEXT_COMMAND_THEFEED_POST_TICKER(false, false);
}

void BeginFrame(const char* title, const char* subtitle) {
    g_title    = title;
    g_subtitle = subtitle;
    g_desc     = nullptr;
    g_state.option_count = 0;
}

void EndFrame(const char* active_desc) {
    g_state.ClampToCount(g_state.option_count);

    const Theme& t = ActiveTheme();

    DrawRect(kMenuX, kHeaderY, kMenuWidth, kHeaderH, t.accent);
    DrawText(g_title ? g_title : "GTAV MENU 1.05",
             kMenuX, kHeaderY - 0.022f, 0.70f, t.header_text, 1, true, false);

    const float sub_y = kHeaderY + (kHeaderH * 0.5f) + (kSubBarH * 0.5f);
    DrawRect(kMenuX, sub_y, kMenuWidth, kSubBarH, Color{10, 10, 12, 235});
    DrawText(g_subtitle ? g_subtitle : "",
             kMenuX - (kMenuWidth * 0.47f), sub_y - 0.012f, 0.30f, t.accent, 0, false, false);

    char counter[32]{};
    std::snprintf(counter, sizeof(counter), "%d / %d",
                  g_state.option_count > 0 ? g_state.option_index + 1 : 0,
                  g_state.option_count);
    DrawText(counter, kMenuX + (kMenuWidth * 0.47f), sub_y - 0.012f, 0.30f, t.text, 0, false, true);

    const int visible_rows = (g_state.option_count < g_state.max_visible)
                                 ? g_state.option_count : g_state.max_visible;
    const float footer_y = kHeaderY + (kHeaderH * 0.5f) + kSubBarH +
                           (static_cast<float>(visible_rows) * kRowH) + (kSubBarH * 0.5f);
    const char* desc_text = active_desc ? active_desc
                            : (g_desc ? g_desc : "Cima/Baixo: navegar | X: confirmar | O: voltar");
    DrawRect(kMenuX, footer_y, kMenuWidth, kSubBarH, Color{10, 10, 12, 235});
    DrawText(desc_text, kMenuX - (kMenuWidth * 0.47f), footer_y - 0.012f, 0.27f, Color{205, 205, 205, 255}, 0, false, false);
}

bool Option(const char* label, const char* desc) {
    const bool selected = DrawRow(label, nullptr, Color{255, 255, 255, 255}, desc);
    return selected && g_pressed_select;
}

bool Toggle(const char* label, bool& value, const char* desc) {
    const Color col = value ? Color{70, 225, 120, 255} : Color{230, 80, 80, 255};
    const bool selected = DrawRow(label, value ? "[ON]" : "[OFF]", col, desc);
    if (selected && (g_pressed_select || g_pressed_left || g_pressed_right)) {
        value = !value;
        return true; // mudou: quem chama restaura o jogo se desligou
    }
    return false;
}

bool ListOption(const char* label, const char* const* items, int count, int& index, const char* desc) {
    if (count <= 0 || !items) return false;
    if (index < 0 || index >= count) index = 0;

    char buf[96]{};
    std::snprintf(buf, sizeof(buf), "< %s >", items[index]);
    const bool selected = DrawRow(label, buf, ActiveTheme().accent, desc);
    if (!selected) return false;

    if (g_pressed_left) {
        index = (index - 1 + count) % count;
        return true;
    }
    if (g_pressed_right || g_pressed_select) {
        index = (index + 1) % count;
        return true;
    }
    return false;
}

bool SubmenuLink(const char* label, SubmenuId target, const char* desc) {
    const bool selected = DrawRow(label, ">>", ActiveTheme().accent, desc);
    if (selected && g_pressed_select) {
        g_state.OpenSubmenu(target);
        return true;
    }
    return false;
}

// Diagnostico de entrada NA TELA (canto superior esquerdo): ultimas
// transicoes sondadas + eixos atuais + tag da build. Serve para o
// usuario conferir com os proprios olhos qual ID cada botao dispara
// (sem precisar extrair arquivo) e para provar que o .prx carregado
// e' o atual. Desligavel em Definicoes.
void DrawProbeOverlay() {
    if (!Features::GetSettings().probe_overlay) return;
    const float x = 0.015f;
    const float w = 0.34f;
    const float line_h = 0.018f;
    const int lines = 12;
    const float y0 = 0.02f;
    const float h = line_h * (lines + 2);
    DrawRect(x + w * 0.5f, y0 + h * 0.5f, w, h, Color{8, 8, 10, 200});

    char hdr[64]{};
    std::snprintf(hdr, sizeof(hdr), "DIAG v%s [%s] - aperte os botoes",
                  Config::kPluginVersionStr, Config::kBuildTag);
    DrawText(hdr, x + 0.006f, y0 + 0.003f, 0.30f, Color{255, 210, 80, 255}, 0, false, false);

    float y = y0 + line_h;
    for (int i = 0; i < lines; ++i) {
        const char* s = g_probe_ring[(g_probe_ring_next + i) % lines];
        if (*s) {
            DrawText(s, x + 0.006f, y, 0.26f, Color{220, 220, 220, 255}, 0, false, false);
        }
        y += line_h;
    }

    char ax[96]{};
    std::snprintf(ax, sizeof(ax), "fx=%+.2f fy=%+.2f lx=%+.2f ly=%+.2f%s",
                  (double)g_last_axes.fx, (double)g_last_axes.fy,
                  (double)g_last_axes.lx, (double)g_last_axes.ly,
                  g_state.IsOpen() ? " OPEN" : "");
    DrawText(ax, x + 0.006f, y, 0.26f, Color{140, 220, 255, 255}, 0, false, false);
}

void Tick() {
    HandleInput();
    if (g_state.IsOpen()) {
        Features::RenderMenu();
    }
    DrawProbeOverlay();
}

} // namespace MenuUI
