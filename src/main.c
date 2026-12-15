/*
 * GLITCH BOY OS - BittBoy Native Edition (C + SDL 1.2)
 * Resolucion nativa: 320x240 @ 60 FPS (RGB565)
 * Cartuchos incluidos en v1.0:
 *   #01 VIPER.SYS // KERNEL PANIC
 *   #02 PING.EXE  // FISICA ROTA
 */

#include <SDL.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SCREEN_W 320
#define SCREEN_H 240
#define GAME_H   222
#define OLED_Y   222
#define OLED_H   18

/* =========================================================================
 * 1. UTILIDADES DE COLOR RGB565 Y DIBUJO RAPIDO
 * ========================================================================= */
static SDL_Surface *screen = NULL;
static SDL_Joystick *joystick = NULL;
static uint16_t fb[SCREEN_W * SCREEN_H];

static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

static inline void put_px(int x, int y, uint16_t c) {
    if ((unsigned)x < SCREEN_W && (unsigned)y < SCREEN_H) {
        fb[y * SCREEN_W + x] = c;
    }
}

static void fill_rect(int x, int y, int w, int h, uint16_t c) {
    if (w <= 0 || h <= 0) return;
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    for (int py = y0; py < y1; py++) {
        uint16_t *row = &fb[py * SCREEN_W + x0];
        for (int px = x0; px < x1; px++) *row++ = c;
    }
}

static void draw_rect(int x, int y, int w, int h, uint16_t c) {
    fill_rect(x, y, w, 1, c);
    fill_rect(x, y + h - 1, w, 1, c);
    fill_rect(x, y, 1, h, c);
    fill_rect(x + w - 1, y, 1, h, c);
}

static void fill_circle(int cx, int cy, int r, uint16_t c) {
    for (int dy = -r; dy <= r; dy++) {
        for (int dx = -r; dx <= r; dx++) {
            if (dx * dx + dy * dy <= r * r) put_px(cx + dx, cy + dy, c);
        }
    }
}

/* =========================================================================
 * 2. FUENTE BITMAP 5x7 INTEGRADA (SIN DEPENDENCIAS TTF)
 * ========================================================================= */
static const uint8_t FONT5X7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, /* space */
    {0x00,0x00,0x5F,0x00,0x00}, /* ! */
    {0x00,0x07,0x00,0x07,0x00}, /* dquote */
    {0x14,0x7F,0x14,0x7F,0x14}, /* # */
    {0x24,0x2A,0x7F,0x2A,0x12}, /* $ */
    {0x23,0x13,0x08,0x64,0x62}, /* % */
    {0x36,0x49,0x55,0x22,0x50}, /* & */
    {0x00,0x05,0x03,0x00,0x00}, /* squote */
    {0x00,0x1C,0x22,0x41,0x00}, /* ( */
    {0x00,0x41,0x22,0x1C,0x00}, /* ) */
    {0x14,0x08,0x3E,0x08,0x14}, /* * */
    {0x08,0x08,0x3E,0x08,0x08}, /* + */
    {0x00,0x50,0x30,0x00,0x00}, /* , */
    {0x08,0x08,0x08,0x08,0x08}, /* - */
    {0x00,0x60,0x60,0x00,0x00}, /* . */
    {0x20,0x10,0x08,0x04,0x02}, /* / */
    {0x3E,0x51,0x49,0x45,0x3E}, /* 0 */
    {0x00,0x42,0x7F,0x40,0x00}, /* 1 */
    {0x42,0x61,0x51,0x49,0x46}, /* 2 */
    {0x21,0x41,0x45,0x4B,0x31}, /* 3 */
    {0x18,0x14,0x12,0x7F,0x10}, /* 4 */
    {0x27,0x45,0x45,0x45,0x39}, /* 5 */
    {0x3C,0x4A,0x49,0x49,0x30}, /* 6 */
    {0x01,0x71,0x09,0x05,0x03}, /* 7 */
    {0x36,0x49,0x49,0x49,0x36}, /* 8 */
    {0x06,0x49,0x49,0x29,0x1E}, /* 9 */
    {0x00,0x36,0x36,0x00,0x00}, /* : */
    {0x00,0x56,0x36,0x00,0x00}, /* ; */
    {0x08,0x14,0x22,0x41,0x00}, /* < */
    {0x14,0x14,0x14,0x14,0x14}, /* = */
    {0x00,0x41,0x22,0x14,0x08}, /* > */
    {0x02,0x01,0x51,0x09,0x06}, /* ? */
    {0x32,0x49,0x79,0x41,0x3E}, /* @ */
    {0x7E,0x11,0x11,0x11,0x7E}, /* A */
    {0x7F,0x49,0x49,0x49,0x36}, /* B */
    {0x3E,0x41,0x41,0x41,0x22}, /* C */
    {0x7F,0x41,0x41,0x22,0x1C}, /* D */
    {0x7F,0x49,0x49,0x49,0x41}, /* E */
    {0x7F,0x09,0x09,0x09,0x01}, /* F */
    {0x3E,0x41,0x49,0x49,0x7A}, /* G */
    {0x7F,0x08,0x08,0x08,0x7F}, /* H */
    {0x00,0x41,0x7F,0x41,0x00}, /* I */
    {0x20,0x40,0x41,0x3F,0x01}, /* J */
    {0x7F,0x08,0x14,0x22,0x41}, /* K */
    {0x7F,0x40,0x40,0x40,0x40}, /* L */
    {0x7F,0x02,0x0C,0x02,0x7F}, /* M */
    {0x7F,0x04,0x08,0x10,0x7F}, /* N */
    {0x3E,0x41,0x41,0x41,0x3E}, /* O */
    {0x7F,0x09,0x09,0x09,0x06}, /* P */
    {0x3E,0x41,0x51,0x21,0x5E}, /* Q */
    {0x7F,0x09,0x19,0x29,0x46}, /* R */
    {0x46,0x49,0x49,0x49,0x31}, /* S */
    {0x01,0x01,0x7F,0x01,0x01}, /* T */
    {0x3F,0x40,0x40,0x40,0x3F}, /* U */
    {0x1F,0x20,0x40,0x20,0x1F}, /* V */
    {0x3F,0x40,0x38,0x40,0x3F}, /* W */
    {0x63,0x14,0x08,0x14,0x63}, /* X */
    {0x07,0x08,0x70,0x08,0x07}, /* Y */
    {0x61,0x51,0x49,0x45,0x43}, /* Z */
    {0x00,0x7F,0x41,0x41,0x00}, /* [ */
    {0x02,0x04,0x08,0x10,0x20}, /* bslash */
    {0x00,0x41,0x41,0x7F,0x00}, /* ] */
    {0x04,0x02,0x01,0x02,0x04}, /* ^ */
    {0x40,0x40,0x40,0x40,0x40}, /* _ */
};

static void draw_char(int x, int y, char ch, uint16_t col, int scale) {
    if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
    if (ch < 32 || ch > 95) ch = '?';
    const uint8_t *glyph = FONT5X7[ch - 32];
    for (int cx = 0; cx < 5; cx++) {
        uint8_t bits = glyph[cx];
        for (int cy = 0; cy < 7; cy++) {
            if (bits & (1 << cy)) {
                fill_rect(x + cx * scale, y + cy * scale, scale, scale, col);
            }
        }
    }
}

static void draw_text(int x, int y, const char *s, uint16_t col, int scale) {
    while (*s) {
        draw_char(x, y, *s++, col, scale);
        x += 6 * scale;
    }
}

static void draw_text_center(int cx, int y, const char *s, uint16_t col, int scale) {
    int w = (int)strlen(s) * 6 * scale - scale;
    draw_text(cx - w / 2, y, s, col, scale);
}

/* =========================================================================
 * 3. SINTETIZADOR CHIPTUNE SDL 1.2 (ONDA CUADRADA / RUIDO)
 * ========================================================================= */
typedef struct {
    volatile float freq;
    volatile float slide;
    volatile float time_left;
    volatile float vol;
    volatile int wave;
    float phase;
} Synth;

static Synth sfx = {0};
static int audio_ok = 0;

static void audio_cb(void *userdata, Uint8 *stream, int len) {
    (void)userdata;
    int16_t *out = (int16_t *)stream;
    int samples = len / 2;
    for (int i = 0; i < samples; i++) {
        int16_t val = 0;
        if (sfx.time_left > 0.0f) {
            float dt = 1.0f / 22050.0f;
            sfx.time_left -= dt;
            sfx.freq += sfx.slide * dt;
            if (sfx.freq < 40.0f) sfx.freq = 40.0f;
            if (sfx.wave == 0) {
                sfx.phase += sfx.freq * dt;
                if (sfx.phase >= 1.0f) sfx.phase -= 1.0f;
                val = (int16_t)((sfx.phase < 0.5f ? 1 : -1) * 14000 * sfx.vol);
            } else {
                val = (int16_t)(((rand() % 2000) - 1000) * 10 * sfx.vol);
            }
        }
        out[i] = val;
    }
}

static void play_tone(float freq, float dur, float slide, float vol, int wave) {
    if (!audio_ok) return;
    SDL_LockAudio();
    sfx.freq = freq;
    sfx.slide = slide;
    sfx.time_left = dur;
    sfx.vol = vol;
    sfx.wave = wave;
    SDL_UnlockAudio();
}

static void sfx_tick(void)    { play_tone(620, 0.035f, 1200, 0.35f, 0); }
static void sfx_confirm(void) { play_tone(520, 0.09f,  2600, 0.45f, 0); }
static void sfx_bounce(void)  { play_tone(240, 0.05f,  -800, 0.40f, 0); }
static void sfx_glitch(void)  { play_tone(320, 0.14f,  3500, 0.45f, 1); }
static void sfx_die(void)     { play_tone(280, 0.28f,  -750, 0.50f, 0); }

/* =========================================================================
 * 4. ENTRADA UNIFICADA (BITTBOY + TECLADO PC)
 * ========================================================================= */
enum { BTN_UP=0, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_START, BTN_SELECT, BTN_MENU, BTN_COUNT };
static int btn_curr[BTN_COUNT];
static int btn_prev[BTN_COUNT];

/* Mapeo SDL joystick por defecto para mandos tipo Miyoo/BittBoy:
   botones 0=A, 1=B, 6=SELECT, 7=START, 8=MENU; ejes 0/1=D-Pad.
   El teclado sigue disponible para pruebas en PC. */
static void joy_set_axis(int axis, int value) {
    if (axis == 0) {
        btn_curr[BTN_LEFT] = value < -12000;
        btn_curr[BTN_RIGHT] = value > 12000;
    } else if (axis == 1) {
        btn_curr[BTN_UP] = value < -12000;
        btn_curr[BTN_DOWN] = value > 12000;
    }
}

static void joy_set_hat(Uint8 value) {
    btn_curr[BTN_UP] = (value & SDL_HAT_UP) != 0;
    btn_curr[BTN_DOWN] = (value & SDL_HAT_DOWN) != 0;
    btn_curr[BTN_LEFT] = (value & SDL_HAT_LEFT) != 0;
    btn_curr[BTN_RIGHT] = (value & SDL_HAT_RIGHT) != 0;
}

static int key_to_btn(SDLKey k) {
    switch (k) {
        case SDLK_UP:     case SDLK_w: return BTN_UP;
        case SDLK_DOWN:   case SDLK_s: return BTN_DOWN;
        case SDLK_LEFT:   case SDLK_a: return BTN_LEFT;
        case SDLK_RIGHT:  case SDLK_d: return BTN_RIGHT;
        case SDLK_LCTRL:  case SDLK_z: return BTN_A;
        case SDLK_SPACE:  case SDLK_LALT: case SDLK_x: return BTN_B;
        case SDLK_RETURN: return BTN_START;
        case SDLK_ESCAPE: return BTN_SELECT;
        case SDLK_RCTRL:  return BTN_MENU;
        default: return -1;
    }
}

static int down(int b) { return btn_curr[b]; }
static int pressed(int b) { return btn_curr[b] && !btn_prev[b]; }

/* =========================================================================
 * 5. ESTADO GLOBAL DEL SISTEMA Y BARRA OLED
 * ========================================================================= */
enum { OS_BOOT=0, OS_MENU, OS_VIPER, OS_PING };
static int os_mode = OS_BOOT;
static int os_running = 1;
static int menu_sel = 0;
static int pause_open = 0;
static int pause_sel = 0;
static float boot_timer = 1.4f;
static float glitch_flash = 0.0f;
static float global_time = 0.0f;
static int high_scores[2] = {0, 0};

static char oled_title[40] = "GLITCH BOY // BITTBOY";
static char oled_desc[40]  = "LISTO";
static float oled_prog = 0.0f;
static int oled_mode = 0;

static void set_oled(int mode, const char *title, const char *desc, float prog) {
    oled_mode = mode;
    strncpy(oled_title, title, sizeof(oled_title) - 1);
    oled_title[sizeof(oled_title) - 1] = 0;
    strncpy(oled_desc, desc, sizeof(oled_desc) - 1);
    oled_desc[sizeof(oled_desc) - 1] = 0;
    oled_prog = prog < 0 ? 0 : (prog > 1 ? 1 : prog);
}

static void save_scores(void) {
    FILE *f = fopen("scores.dat", "wb");
    if (f) { fwrite(high_scores, sizeof(int), 2, f); fclose(f); }
}

static void load_scores(void) {
    FILE *f = fopen("scores.dat", "rb");
    if (f) {
        if (fread(high_scores, sizeof(int), 2, f) != 2) {
            high_scores[0] = 0; high_scores[1] = 0;
        }
        fclose(f);
    }
}

static void draw_oled_bar(void) {
    uint16_t bg = rgb(8, 12, 20);
    uint16_t tc = rgb(74, 222, 128);
    uint16_t bc = rgb(56, 189, 248);
    if (oled_mode == 1) { bg = rgb(36, 24, 6); tc = rgb(245, 158, 11); bc = rgb(245, 158, 11); }
    else if (oled_mode == 2) { bg = rgb(44, 10, 18); tc = rgb(253, 164, 175); bc = rgb(244, 63, 94); }
    fill_rect(0, OLED_Y, SCREEN_W, OLED_H, bg);
    fill_rect(0, OLED_Y, SCREEN_W, 1, rgb(30, 41, 59));
    draw_text(6, OLED_Y + 4, oled_title, tc, 1);
    int dw = (int)strlen(oled_desc) * 6;
    draw_text(SCREEN_W - dw - 6, OLED_Y + 4, oled_desc, rgb(203, 213, 225), 1);
    if (oled_prog > 0.0f) {
        fill_rect(0, SCREEN_H - 3, (int)(SCREEN_W * oled_prog), 3, bc);
    }
}

/* =========================================================================
 * 6. CARTUCHO #01: VIPER.SYS // KERNEL PANIC (SNAKE CON GLITCHES)
 * ========================================================================= */
#define V_TILE 10
#define V_COLS 30
#define V_ROWS 19
#define V_OX   10
#define V_OY   22
#define V_MAX  512

typedef struct { int x, y; } Pt;
typedef struct { int x, y, kind; } Apple;

enum {
    VB_NONE=-1, VB_MUROS=0, VB_PATAS, VB_AUTOCANIBAL, VB_REVERSA,
    VB_OVERFLOW, VB_IMAN, VB_CABLES, VB_NOKIA, VB_COUNT
};
static const char *VB_NAME[VB_COUNT] = {
    "MUROS ELECTRICOS", "MANZANA CON PATAS", "AUTOCANIBALISMO", "CAMBIO DE CABEZA",
    "LLUVIA DE FRUTA",  "IMAN DE FRUTA",     "CABLES CRUZADOS", "MODO 3310 (1999)"
};
static const char *VB_DESC[VB_COUNT] = {
    "BORDES LETALES X2", "LA FRUTA HUYE", "MUERDE TU COLA", "CONDUCES AL REVES",
    "6 MANZANAS EXTRA",  "FRUTA ATRAIDA", "CONTROLES INVERT", "LCD VERDE X2 PTS"
};

static struct {
    int state;
    Pt snake[V_MAX];
    int len, dirx, diry, nextx, nexty;
    Apple apples[12];
    int apple_n;
    int score, bugs_n, tick;
    float step_acc, bug_rem, bug_tot, next_bug, man_cd;
    int bug_id;
} vp;

static int vp_occ(int x, int y) {
    for (int i = 0; i < vp.len; i++) if (vp.snake[i].x == x && vp.snake[i].y == y) return 1;
    for (int i = 0; i < vp.apple_n; i++) if (vp.apples[i].x == x && vp.apples[i].y == y) return 1;
    return 0;
}

static void vp_spawn_apple(int kind) {
    if (vp.apple_n >= 12) return;
    for (int tries = 0; tries < 80; tries++) {
        int x = rand() % V_COLS, y = rand() % V_ROWS;
        if (!vp_occ(x, y)) {
            vp.apples[vp.apple_n].x = x;
            vp.apples[vp.apple_n].y = y;
            vp.apples[vp.apple_n].kind = kind;
            vp.apple_n++;
            return;
        }
    }
}

static void vp_trigger_bug(int manual) {
    int pick = rand() % VB_COUNT;
    if (pick == vp.bug_id) pick = (pick + 1) % VB_COUNT;
    vp.bug_id = pick;
    vp.bug_tot = (pick == VB_REVERSA) ? 4.0f : 10.0f;
    vp.bug_rem = vp.bug_tot;
    vp.bugs_n++;
    if (manual) vp.man_cd = 2.5f;
    glitch_flash = 0.25f;
    sfx_glitch();

    if (pick == VB_REVERSA && vp.len >= 2) {
        for (int i = 0; i < vp.len / 2; i++) {
            Pt tmp = vp.snake[i];
            vp.snake[i] = vp.snake[vp.len - 1 - i];
            vp.snake[vp.len - 1 - i] = tmp;
        }
        int dx = vp.snake[0].x - vp.snake[1].x;
        int dy = vp.snake[0].y - vp.snake[1].y;
        if (abs(dx) > 1 || abs(dy) > 1) { dx = -vp.dirx; dy = -vp.diry; }
        if (dx || dy) { vp.dirx = dx > 0 ? 1 : (dx < 0 ? -1 : 0); vp.diry = dy > 0 ? 1 : (dy < 0 ? -1 : 0); }
        vp.nextx = vp.dirx; vp.nexty = vp.diry;
    } else if (pick == VB_OVERFLOW) {
        for (int i = 0; i < 5; i++) vp_spawn_apple(i == 0 ? 1 : 0);
    }
}

static void viper_init(void) {
    vp.state = 1;
    vp.len = 4;
    for (int i = 0; i < 4; i++) { vp.snake[i].x = 12 - i; vp.snake[i].y = 9; }
    vp.dirx = 1; vp.diry = 0; vp.nextx = 1; vp.nexty = 0;
    vp.apple_n = 0;
    vp_spawn_apple(0);
    vp.score = 0; vp.bugs_n = 0; vp.tick = 0;
    vp.step_acc = 0; vp.bug_id = VB_NONE; vp.bug_rem = 0; vp.next_bug = 9.0f; vp.man_cd = 0;
    set_oled(0, "VIPER.SYS", "A:NITRO B:GLITCH", 0);
    sfx_confirm();
}

static void viper_update(float dt) {
    if (vp.state != 1) {
        if (pressed(BTN_A) || pressed(BTN_START)) viper_init();
        return;
    }
    int inv = (vp.bug_id == VB_CABLES) ? -1 : 1;
    if (pressed(BTN_UP)    && vp.diry !=  1 * inv) { vp.nextx = 0; vp.nexty = -1 * inv; }
    if (pressed(BTN_DOWN)  && vp.diry != -1 * inv) { vp.nextx = 0; vp.nexty =  1 * inv; }
    if (pressed(BTN_LEFT)  && vp.dirx !=  1 * inv) { vp.nextx = -1 * inv; vp.nexty = 0; }
    if (pressed(BTN_RIGHT) && vp.dirx != -1 * inv) { vp.nextx =  1 * inv; vp.nexty = 0; }

    if (vp.man_cd > 0) vp.man_cd -= dt;
    if (pressed(BTN_B) && vp.man_cd <= 0) vp_trigger_bug(1);

    vp.next_bug -= dt;
    if (vp.next_bug <= 0) { vp_trigger_bug(0); vp.next_bug = 10.0f; }

    if (vp.bug_id != VB_NONE) {
        vp.bug_rem -= dt;
        if (vp.bug_rem <= 0) vp.bug_id = VB_NONE;
        else set_oled(vp.bug_id == VB_MUROS || vp.bug_rem < 2.0f ? 2 : 1, VB_NAME[vp.bug_id], VB_DESC[vp.bug_id], vp.bug_rem / vp.bug_tot);
    } else {
        set_oled(0, "BORDES LIBRES", "A:NITRO B:GLITCH", 0);
    }

    float interval = down(BTN_A) ? 0.065f : 0.115f;
    vp.step_acc += dt;
    if (vp.step_acc < interval) return;
    vp.step_acc -= interval;
    vp.tick++;

    vp.dirx = vp.nextx; vp.diry = vp.nexty;
    int nx = vp.snake[0].x + vp.dirx;
    int ny = vp.snake[0].y + vp.diry;

    if (nx < 0 || nx >= V_COLS || ny < 0 || ny >= V_ROWS) {
        if (vp.bug_id == VB_MUROS) {
            vp.state = 2; sfx_die();
            if (vp.score > high_scores[0]) { high_scores[0] = vp.score; save_scores(); }
            return;
        }
        nx = (nx + V_COLS) % V_COLS;
        ny = (ny + V_ROWS) % V_ROWS;
    }

    int hit = -1;
    for (int i = 0; i < vp.len - 1; i++) {
        if (vp.snake[i].x == nx && vp.snake[i].y == ny) { hit = i; break; }
    }
    if (hit != -1) {
        if (vp.bug_id == VB_AUTOCANIBAL) {
            vp.len = hit;
            vp.score += 30;
            sfx_bounce();
        } else {
            vp.state = 2; sfx_die();
            if (vp.score > high_scores[0]) { high_scores[0] = vp.score; save_scores(); }
            return;
        }
    }

    int ate = -1;
    for (int i = 0; i < vp.apple_n; i++) {
        if (vp.apples[i].x == nx && vp.apples[i].y == ny) { ate = i; break; }
    }

    if (ate != -1 && vp.len < V_MAX) {
        vp.len++;
        int mult = (vp.bug_id == VB_NOKIA || vp.bug_id == VB_MUROS) ? 2 : 1;
        vp.score += (vp.apples[ate].kind == 1 ? 35 : 15) * mult;
        int k = vp.apples[ate].kind;
        vp.apples[ate] = vp.apples[vp.apple_n - 1];
        vp.apple_n--;
        sfx_confirm();
        if (k == 1) vp_trigger_bug(0);
    }

    for (int i = vp.len - 1; i > 0; i--) vp.snake[i] = vp.snake[i - 1];
    vp.snake[0].x = nx; vp.snake[0].y = ny;

    if (vp.apple_n == 0) vp_spawn_apple(0);

    if ((vp.bug_id == VB_PATAS || vp.bug_id == VB_IMAN) && (vp.tick % 2 == 0)) {
        for (int i = 0; i < vp.apple_n; i++) {
            int dx = vp.apples[i].x - vp.snake[0].x;
            int dy = vp.apples[i].y - vp.snake[0].y;
            int sgn = (vp.bug_id == VB_PATAS) ? 1 : -1;
            int tx = vp.apples[i].x + (dx > 0 ? sgn : (dx < 0 ? -sgn : 0));
            int ty = vp.apples[i].y + (dy > 0 ? sgn : (dy < 0 ? -sgn : 0));
            if (tx >= 0 && tx < V_COLS && ty >= 0 && ty < V_ROWS && !vp_occ(tx, ty)) {
                vp.apples[i].x = tx; vp.apples[i].y = ty;
            }
        }
    }
}

static void viper_draw(void) {
    int nokia = (vp.bug_id == VB_NOKIA);
    uint16_t bg = nokia ? rgb(155,188,15) : rgb(8,12,18);
    uint16_t fg = nokia ? rgb(15,56,15)   : rgb(74,222,128);
    fill_rect(0, 0, SCREEN_W, GAME_H, bg);

    if (vp.state == 0) {
        draw_text_center(160, 42, "VIPER.SYS", rgb(74,222,128), 3);
        draw_text_center(160, 74, "KERNEL PANIC // SNAKE", rgb(245,158,11), 1);
        draw_text_center(160, 108, "D-PAD: GIRAR (BORDES LIBRES)", rgb(203,213,225), 1);
        draw_text_center(160, 124, "[A]: NITRO   [B]: GLITCH", rgb(56,189,248), 1);
        char buf[32]; sprintf(buf, "RECORD: %d PTS", high_scores[0]);
        draw_text_center(160, 150, buf, rgb(250,204,21), 1);
        if (((int)(global_time * 3)) % 2 == 0)
            draw_text_center(160, 184, "PULSA [A] PARA JUGAR", rgb(74,222,128), 1);
        return;
    }

    fill_rect(0, 0, SCREEN_W, 18, nokia ? rgb(139,172,15) : rgb(17,24,39));
    char hud[48];
    sprintf(hud, "PTS:%d  LEN:%d", vp.score, vp.len);
    draw_text(8, 5, hud, fg, 1);
    draw_text(SCREEN_W - 76, 5, vp.bug_id == VB_MUROS ? "MUROS: ON" : "LIBRE: ON",
              vp.bug_id == VB_MUROS ? rgb(244,63,94) : rgb(56,189,248), 1);

    uint16_t bcol = nokia ? rgb(15,56,15) : (vp.bug_id == VB_MUROS ? rgb(244,63,94) : rgb(30,64,95));
    draw_rect(V_OX - 1, V_OY - 1, V_COLS * V_TILE + 2, V_ROWS * V_TILE + 2, bcol);

    for (int i = 0; i < vp.apple_n; i++) {
        int ax = V_OX + vp.apples[i].x * V_TILE;
        int ay = V_OY + vp.apples[i].y * V_TILE;
        uint16_t ac = nokia ? rgb(15,56,15) : (vp.apples[i].kind == 1 ? rgb(192,132,252) : rgb(239,68,68));
        fill_rect(ax + 1, ay + 1, V_TILE - 2, V_TILE - 2, ac);
        if (vp.bug_id == VB_PATAS) {
            fill_rect(ax + 1, ay + V_TILE - 1, 2, 2, rgb(250,204,21));
            fill_rect(ax + V_TILE - 3, ay + V_TILE - 1, 2, 2, rgb(250,204,21));
        }
    }

    for (int i = vp.len - 1; i >= 0; i--) {
        int sx = V_OX + vp.snake[i].x * V_TILE;
        int sy = V_OY + vp.snake[i].y * V_TILE;
        uint16_t sc = nokia ? rgb(15,56,15)
                            : (i == 0 ? (down(BTN_A) ? rgb(56,189,248) : rgb(74,222,128))
                                      : (i % 2 ? rgb(22,163,74) : rgb(34,197,94)));
        fill_rect(sx + 1, sy + 1, V_TILE - 2, V_TILE - 2, sc);
    }

    if (vp.state == 2) {
        fill_rect(40, 62, 240, 102, rgb(10, 20, 44));
        draw_rect(40, 62, 240, 102, rgb(244, 63, 94));
        draw_text_center(160, 76, "KERNEL PANIC!", rgb(244, 63, 94), 2);
        char b2[40]; sprintf(b2, "PUNTOS: %d  (REC: %d)", vp.score, high_scores[0]);
        draw_text_center(160, 108, b2, rgb(250, 204, 21), 1);
        draw_text_center(160, 136, "[A] REINTENTAR  [START] PAUSA", rgb(74, 222, 128), 1);
    }
}

/* =========================================================================
 * 7. CARTUCHO #02: PING.EXE // FISICA ROTA (PONG CON PALAS GIRATORIAS)
 * ========================================================================= */
enum {
    PB_NONE=-1, PB_HELICE=0, PB_GRAVEDAD, PB_BUFFER, PB_WIN95,
    PB_MITOSIS, PB_CABLES, PB_PORTALES, PB_DMG89, PB_COUNT
};
static const char *PB_NAME[PB_COUNT] = {
    "HELICE LOCA", "GRAVEDAD LOCA", "BUFFERING 99%", "VENTANA 95",
    "MITOSIS X3",  "CABLES CRUZADOS","PORTALES",      "MODO 1989"
};
static const char *PB_DESC[PB_COUNT] = {
    "GIRO SIN FRENO", "CURVA LA BOLA", "LAG + TURBO", "OBSTACULO EN PISTA",
    "3 BOLAS A LA VEZ","ARRIBA/ABAJO INV","TECHO=SUELO", "LCD VERDE 8-BIT"
};

typedef struct { float x, y, vx, vy; int active; } PBall;
static struct {
    int state;
    int sp1, sia;
    float p1y, p1ang, p1av, iay, iaang, iaav;
    PBall balls[3];
    float wx, wy, wvx, wvy;
    int bug_id;
    float bug_rem, bug_tot, next_bug, man_cd, spin_cd, buf_t;
} pg;

static void pg_reset_ball(int idx, int dir) {
    pg.balls[idx].x = 160;
    pg.balls[idx].y = 115;
    float a = ((rand() % 60) - 30) * 0.015f;
    pg.balls[idx].vx = cosf(a) * 165.0f * dir;
    pg.balls[idx].vy = sinf(a) * 165.0f;
    pg.balls[idx].active = 1;
}

static void pg_trigger_bug(int manual) {
    int pick = rand() % PB_COUNT;
    if (pick == pg.bug_id) pick = (pick + 1) % PB_COUNT;
    pg.bug_id = pick;
    pg.bug_tot = 10.0f;
    pg.bug_rem = pg.bug_tot;
    if (manual) pg.man_cd = 2.5f;
    glitch_flash = 0.25f;
    sfx_glitch();

    if (pick == PB_MITOSIS) {
        for (int i = 1; i < 3; i++) {
            if (!pg.balls[i].active) pg_reset_ball(i, i == 1 ? 1 : -1);
        }
    } else if (pick == PB_WIN95) {
        pg.wx = 120; pg.wy = 90; pg.wvx = 32; pg.wvy = 24;
    }
}

static void ping_init(void) {
    pg.state = 1;
    pg.sp1 = 0; pg.sia = 0;
    pg.p1y = 115; pg.p1ang = 0; pg.p1av = 0;
    pg.iay = 115; pg.iaang = 0; pg.iaav = 0;
    for (int i = 0; i < 3; i++) pg.balls[i].active = 0;
    pg_reset_ball(0, 1);
    pg.bug_id = PB_NONE; pg.bug_rem = 0; pg.next_bug = 8.0f; pg.man_cd = 0; pg.spin_cd = 0; pg.buf_t = 0;
    set_oled(0, "PING.EXE", "A:GIRO B:GLITCH", 0);
    sfx_confirm();
}

static void ping_update(float dt) {
    if (pg.state != 1) {
        if (pressed(BTN_A) || pressed(BTN_START)) ping_init();
        return;
    }
    if (pg.man_cd > 0) pg.man_cd -= dt;
    if (pg.spin_cd > 0) pg.spin_cd -= dt;
    if (pressed(BTN_B) && pg.man_cd <= 0) pg_trigger_bug(1);

    pg.next_bug -= dt;
    if (pg.next_bug <= 0) { pg_trigger_bug(0); pg.next_bug = 9.5f; }

    if (pg.bug_id != PB_NONE) {
        pg.bug_rem -= dt;
        if (pg.bug_rem <= 0) pg.bug_id = PB_NONE;
        else set_oled(pg.bug_rem < 2.0f ? 2 : 1, PB_NAME[pg.bug_id], PB_DESC[pg.bug_id], pg.bug_rem / pg.bug_tot);
    } else {
        set_oled(0, "PISTA ESTABLE", "A:GIRO B:GLITCH", 0);
    }

    int inv = (pg.bug_id == PB_CABLES) ? -1 : 1;
    float dir = 0;
    if (down(BTN_UP)) dir -= 1;
    if (down(BTN_DOWN)) dir += 1;
    pg.p1y += dir * inv * 195.0f * dt;
    if (pg.p1y < 42) pg.p1y = 42;
    if (pg.p1y > GAME_H - 24) pg.p1y = GAME_H - 24;

    if (pressed(BTN_A) && pg.spin_cd <= 0) {
        pg.p1av += (dir != 0 ? dir : 1.0f) * 14.0f;
        pg.spin_cd = 0.30f;
        sfx_tick();
    }

    float ty = 115;
    for (int i = 0; i < 3; i++) if (pg.balls[i].active) { ty = pg.balls[i].y; break; }
    float diff = ty - pg.iay;
    if (fabsf(diff) > 4) pg.iay += (diff > 0 ? 1 : -1) * 145.0f * dt;
    if (pg.iay < 42) pg.iay = 42;
    if (pg.iay > GAME_H - 24) pg.iay = GAME_H - 24;

    float k = (pg.bug_id == PB_HELICE) ? 0.0f : 16.0f;
    float dmp = (pg.bug_id == PB_HELICE) ? 0.3f : 4.2f;
    pg.p1av += (-pg.p1ang * k - pg.p1av * dmp) * dt;
    pg.p1ang += pg.p1av * dt;
    pg.iaav += (-pg.iaang * k - pg.iaav * dmp) * dt;
    pg.iaang += pg.iaav * dt;

    if (pg.bug_id == PB_WIN95) {
        pg.wx += pg.wvx * dt; pg.wy += pg.wvy * dt;
        if (pg.wx < 75 || pg.wx + 80 > 245) pg.wvx *= -1;
        if (pg.wy < 28 || pg.wy + 46 > GAME_H - 12) pg.wvy *= -1;
    }

    float bdt = dt;
    if (pg.bug_id == PB_BUFFER) {
        pg.buf_t += dt;
        if (fmodf(pg.buf_t, 1.5f) < 0.35f) bdt = 0.0f;
        else bdt = dt * 1.35f;
    }

    int active_cnt = 0;
    for (int i = 0; i < 3; i++) {
        PBall *b = &pg.balls[i];
        if (!b->active) continue;
        active_cnt++;
        if (pg.bug_id == PB_GRAVEDAD) b->vy += 190.0f * bdt;
        b->x += b->vx * bdt;
        b->y += b->vy * bdt;

        if (pg.bug_id == PB_PORTALES) {
            if (b->y < 22) b->y = GAME_H - 6;
            else if (b->y > GAME_H - 4) b->y = 24;
        } else {
            if (b->y < 24) { b->y = 24; b->vy = fabsf(b->vy); sfx_bounce(); }
            if (b->y > GAME_H - 6) { b->y = GAME_H - 6; b->vy = -fabsf(b->vy); sfx_bounce(); }
        }

        if (b->vx < 0 && b->x <= 26 && b->x >= 14 && fabsf(b->y - pg.p1y) <= 24) {
            b->x = 27;
            b->vx = fabsf(b->vx) * 1.04f;
            if (b->vx > 270) b->vx = 270;
            float hit = (b->y - pg.p1y) / 22.0f;
            b->vy += hit * 75.0f + pg.p1av * 10.0f;
            pg.p1av += hit * 8.0f * (pg.bug_id == PB_HELICE ? 2.5f : 1.0f);
            sfx_confirm();
        }
        if (b->vx > 0 && b->x >= SCREEN_W - 26 && b->x <= SCREEN_W - 14 && fabsf(b->y - pg.iay) <= 24) {
            b->x = SCREEN_W - 27;
            b->vx = -fabsf(b->vx) * 1.03f;
            if (b->vx < -270) b->vx = -270;
            float hit = (b->y - pg.iay) / 22.0f;
            b->vy += hit * 70.0f;
            pg.iaav -= hit * 8.0f;
            sfx_bounce();
        }
        if (pg.bug_id == PB_WIN95) {
            if (b->x > pg.wx && b->x < pg.wx + 80 && b->y > pg.wy && b->y < pg.wy + 46) {
                b->vx *= -1; sfx_bounce();
            }
        }

        if (b->x < 0 || b->x > SCREEN_W) {
            if (b->x > SCREEN_W) { pg.sp1++; sfx_confirm(); }
            else { pg.sia++; sfx_die(); }
            b->active = 0;
            if (pg.sp1 >= 7 || pg.sia >= 7) {
                pg.state = 2;
                int pts = pg.sp1 * 100 + (pg.sp1 >= 7 ? 300 : 0);
                if (pts > high_scores[1]) { high_scores[1] = pts; save_scores(); }
                return;
            }
        }
    }
    if (active_cnt == 0) pg_reset_ball(0, (rand() % 2) ? 1 : -1);
}

static void draw_rot_paddle(float cx, float cy, float ang, uint16_t col) {
    float ca = cosf(ang), sa = sinf(ang);
    for (int py = -20; py <= 20; py++) {
        for (int px = -3; px <= 3; px++) {
            int rx = (int)(cx + px * ca - py * sa);
            int ry = (int)(cy + px * sa + py * ca);
            put_px(rx, ry, col);
        }
    }
}

static void ping_draw(void) {
    int dmg = (pg.bug_id == PB_DMG89);
    uint16_t bg = dmg ? rgb(155,188,15) : rgb(9,13,20);
    uint16_t p1c = dmg ? rgb(15,56,15)  : rgb(56,189,248);
    uint16_t iac = dmg ? rgb(48,98,48)  : rgb(244,63,94);
    fill_rect(0, 0, SCREEN_W, GAME_H, bg);

    if (pg.state == 0) {
        draw_text_center(160, 42, "PING.EXE", rgb(56,189,248), 3);
        draw_text_center(160, 74, "FISICA ROTA // PRIMERO A 7", rgb(245,158,11), 1);
        draw_text_center(160, 108, "D-PAD: MOVER PALA", rgb(203,213,225), 1);
        draw_text_center(160, 124, "[A]: GOLPE GIRO   [B]: GLITCH", rgb(244,63,94), 1);
        char buf[32]; sprintf(buf, "RECORD: %d PTS", high_scores[1]);
        draw_text_center(160, 150, buf, rgb(250,204,21), 1);
        if (((int)(global_time * 3)) % 2 == 0)
            draw_text_center(160, 184, "PULSA [A] PARA JUGAR", rgb(74,222,128), 1);
        return;
    }

    fill_rect(0, 0, SCREEN_W, 18, dmg ? rgb(139,172,15) : rgb(17,24,39));
    char sc[32];
    sprintf(sc, "P1: %d", pg.sp1); draw_text(10, 5, sc, p1c, 1);
    sprintf(sc, "IA: %d", pg.sia); draw_text(SCREEN_W - 46, 5, sc, iac, 1);
    draw_text_center(160, 5, "PING.EXE", dmg ? rgb(15,56,15) : rgb(148,163,184), 1);

    for (int y = 24; y < GAME_H - 4; y += 10)
        fill_rect(159, y, 2, 5, dmg ? rgb(48,98,48) : rgb(30,41,59));

    if (pg.bug_id == PB_WIN95) {
        int wx = (int)pg.wx, wy = (int)pg.wy;
        fill_rect(wx, wy, 80, 46, dmg ? rgb(139,172,15) : rgb(203,213,225));
        fill_rect(wx + 1, wy + 1, 78, 10, dmg ? rgb(15,56,15) : rgb(29,78,216));
        draw_text(wx + 4, wy + 2, "ERROR 95", rgb(255,255,255), 1);
        draw_text(wx + 10, wy + 22, "FISICA ROTA", rgb(15,23,42), 1);
    }

    draw_rot_paddle(20, pg.p1y, pg.p1ang, p1c);
    draw_rot_paddle(SCREEN_W - 20, pg.iay, pg.iaang, iac);

    for (int i = 0; i < 3; i++) {
        if (pg.balls[i].active) {
            fill_circle((int)pg.balls[i].x, (int)pg.balls[i].y, 4, dmg ? rgb(15,56,15) : rgb(248,250,252));
        }
    }

    if (pg.state == 2) {
        fill_rect(40, 62, 240, 102, rgb(15, 20, 34));
        draw_rect(40, 62, 240, 102, pg.sp1 >= 7 ? rgb(56,189,248) : rgb(244,63,94));
        draw_text_center(160, 76, pg.sp1 >= 7 ? "VICTORIA P1!" : "IA GANA!",
                         pg.sp1 >= 7 ? rgb(56,189,248) : rgb(244,63,94), 2);
        char b2[32]; sprintf(b2, "MARCADOR %d - %d", pg.sp1, pg.sia);
        draw_text_center(160, 108, b2, rgb(250,204,21), 1);
        draw_text_center(160, 136, "[A] REVANCHA   [START] PAUSA", rgb(74,222,128), 1);
    }
}

/* =========================================================================
 * 8. PANTALLAS DEL SISTEMA (BOOT, MENU CARRUSEL Y PAUSA)
 * ========================================================================= */
static void draw_boot(void) {
    fill_rect(0, 0, SCREEN_W, SCREEN_H, rgb(7, 10, 20));
    float p = 1.0f - (boot_timer / 1.4f);
    int y = (int)(-20 + (p < 0.6f ? p / 0.6f : 1.0f) * 115);
    draw_text_center(162, y, "GLITCH BOY", rgb(244, 63, 94), 3);
    draw_text_center(158, y, "GLITCH BOY", rgb(56, 189, 248), 3);
    draw_text_center(160, y, "GLITCH BOY", rgb(248, 250, 252), 3);
    if (p > 0.55f) {
        draw_text_center(160, y + 28, "BITTBOY NATIVE OS v1.0", rgb(74, 222, 128), 1);
    }
}

static void draw_menu(void) {
    fill_rect(0, 0, SCREEN_W, GAME_H, rgb(9, 13, 24));
    fill_rect(0, 0, SCREEN_W, 20, rgb(15, 23, 42));
    draw_text(8, 6, "GLITCH BOY // CARTUCHOS", rgb(56, 189, 248), 1);
    draw_text(SCREEN_W - 76, 6, "SELECT:SALIR", rgb(148, 163, 184), 1);

    const char *titles[2] = { "VIPER.SYS", "PING.EXE" };
    const char *subs[2]   = { "SNAKE + 8 GLITCHES", "PONG ROTATORIO + 8 BUGS" };
    uint16_t cols[2]      = { rgb(74,222,128), rgb(56,189,248) };

    for (int i = 0; i < 2; i++) {
        int bx = 22 + i * 144;
        int by = 44;
        int sel = (i == menu_sel);
        fill_rect(bx, by, 132, 136, sel ? rgb(30, 41, 59) : rgb(15, 20, 32));
        draw_rect(bx, by, 132, 136, sel ? cols[i] : rgb(51, 65, 85));
        if (sel) draw_rect(bx + 1, by + 1, 130, 134, cols[i]);

        fill_rect(bx + 10, by + 18, 112, 72, rgb(7, 10, 18));
        draw_text_center(bx + 66, by + 34, titles[i], cols[i], 2);
        draw_text_center(bx + 66, by + 62, i == 0 ? "CART #01" : "CART #02", rgb(245,158,11), 1);

        char rb[24]; sprintf(rb, "REC: %d", high_scores[i]);
        draw_text_center(bx + 66, by + 102, rb, rgb(250, 204, 21), 1);
        draw_text_center(bx + 66, by + 118, sel ? "> PULSA [A] <" : "INACTIVO",
                         sel ? rgb(248, 250, 252) : rgb(100, 116, 139), 1);
    }

    set_oled(0, titles[menu_sel], subs[menu_sel], 0);
}

static void draw_pause(void) {
    fill_rect(64, 48, 192, 126, rgb(12, 18, 32));
    draw_rect(64, 48, 192, 126, rgb(56, 189, 248));
    draw_text_center(160, 58, "PAUSA", rgb(250, 204, 21), 2);
    const char *items[4] = { "CONTINUAR", "REINICIAR", "MENU GLITCH BOY", "SALIR A BITTBOY" };
    for (int i = 0; i < 4; i++) {
        int iy = 86 + i * 20;
        if (i == pause_sel) fill_rect(78, iy - 3, 164, 14, rgb(30, 58, 100));
        draw_text_center(160, iy, items[i], i == pause_sel ? rgb(248,250,252) : rgb(148,163,184), 1);
    }
}

static void apply_glitch_fx(void) {
    if (glitch_flash <= 0.0f) return;
    for (int s = 0; s < 6; s++) {
        int y = rand() % (SCREEN_H - 6);
        int h = 2 + rand() % 5;
        int shift = (rand() % 19) - 9;
        for (int row = y; row < y + h && row < SCREEN_H; row++) {
            uint16_t tmp[SCREEN_W];
            memcpy(tmp, &fb[row * SCREEN_W], sizeof(tmp));
            for (int x = 0; x < SCREEN_W; x++) {
                int sx = (x + shift + SCREEN_W) % SCREEN_W;
                fb[row * SCREEN_W + x] = tmp[sx] ^ rgb(24, 0, 24);
            }
        }
    }
}

/* =========================================================================
 * 9. BUCLE PRINCIPAL (60 FPS FIJOS)
 * ========================================================================= */
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    srand((unsigned)time(NULL));
    load_scores();

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK) < 0) {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK) < 0) {
            if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;
        }
    }

    SDL_JoystickEventState(SDL_ENABLE);
    if (SDL_NumJoysticks() > 0) joystick = SDL_JoystickOpen(0);

    screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 16, SDL_SWSURFACE);
    if (!screen) { SDL_Quit(); return 1; }
    SDL_ShowCursor(SDL_DISABLE);

    SDL_AudioSpec want, have;
    memset(&want, 0, sizeof(want));
    want.freq = 22050;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audio_cb;
    if (SDL_OpenAudio(&want, &have) == 0) {
        audio_ok = 1;
        SDL_PauseAudio(0);
    }

    Uint32 last_ticks = SDL_GetTicks();

    while (os_running) {
        memcpy(btn_prev, btn_curr, sizeof(btn_curr));
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) os_running = 0;
            else if (ev.type == SDL_KEYDOWN) {
                int b = key_to_btn(ev.key.keysym.sym);
                if (b >= 0) btn_curr[b] = 1;
            } else if (ev.type == SDL_KEYUP) {
                int b = key_to_btn(ev.key.keysym.sym);
                if (b >= 0) btn_curr[b] = 0;
            } else if (ev.type == SDL_JOYAXISMOTION) {
                joy_set_axis(ev.jaxis.axis, ev.jaxis.value);
            } else if (ev.type == SDL_JOYHATMOTION) {
                joy_set_hat(ev.jhat.value);
            } else if (ev.type == SDL_JOYBUTTONDOWN || ev.type == SDL_JOYBUTTONUP) {
                int down_now = (ev.type == SDL_JOYBUTTONDOWN);
                switch (ev.jbutton.button) {
                    case 0: btn_curr[BTN_A] = down_now; break;
                    case 1: btn_curr[BTN_B] = down_now; break;
                    case 6: btn_curr[BTN_SELECT] = down_now; break;
                    case 7: btn_curr[BTN_START] = down_now; break;
                    case 8: btn_curr[BTN_MENU] = down_now; break;
                    default: break;
                }
            }
        }

        if (pressed(BTN_MENU)) os_running = 0;

        Uint32 now = SDL_GetTicks();
        float dt = (now - last_ticks) / 1000.0f;
        last_ticks = now;
        if (dt > 0.05f) dt = 0.05f;
        global_time += dt;
        if (glitch_flash > 0.0f) glitch_flash -= dt;

        if (os_mode == OS_BOOT) {
            boot_timer -= dt;
            if (boot_timer <= 0.0f || pressed(BTN_A) || pressed(BTN_START)) {
                os_mode = OS_MENU;
                sfx_confirm();
            }
        } else if (os_mode == OS_MENU) {
            if (pressed(BTN_LEFT) || pressed(BTN_RIGHT)) { menu_sel ^= 1; sfx_tick(); }
            if (pressed(BTN_SELECT)) os_running = 0;
            if (pressed(BTN_A) || pressed(BTN_START)) {
                pause_open = 0;
                if (menu_sel == 0) { vp.state = 0; os_mode = OS_VIPER; }
                else               { pg.state = 0; os_mode = OS_PING; }
                sfx_confirm();
            }
        } else {
            if (pressed(BTN_START)) { pause_open = !pause_open; pause_sel = 0; sfx_tick(); }
            if (pause_open) {
                if (pressed(BTN_UP))   { pause_sel = (pause_sel + 3) % 4; sfx_tick(); }
                if (pressed(BTN_DOWN)) { pause_sel = (pause_sel + 1) % 4; sfx_tick(); }
                if (pressed(BTN_B))    { pause_open = 0; sfx_tick(); }
                if (pressed(BTN_A)) {
                    pause_open = 0;
                    if (pause_sel == 1) { if (os_mode == OS_VIPER) viper_init(); else ping_init(); }
                    else if (pause_sel == 2) { os_mode = OS_MENU; sfx_tick(); }
                    else if (pause_sel == 3) { os_running = 0; }
                }
            }
        }

        if (os_mode == OS_VIPER) {
            viper_update(dt);
            if (vp.state == 2 && vp.score > high_scores[0]) {
                high_scores[0] = vp.score;
                save_scores();
            }
        } else if (os_mode == OS_PING) {
            ping_update(dt);
            if (pg.sp1 > high_scores[1]) {
                high_scores[1] = pg.sp1;
                save_scores();
            }
        }

        if (os_mode == OS_BOOT) {
            draw_boot();
        } else if (os_mode == OS_MENU) {
            draw_menu();
        } else if (os_mode == OS_VIPER) {
            viper_draw();
            if (pause_open) draw_pause();
        } else if (os_mode == OS_PING) {
            ping_draw();
            if (pause_open) draw_pause();
        }

        apply_glitch_fx();

        if (SDL_MUSTLOCK(screen) && SDL_LockSurface(screen) < 0) {
            SDL_Delay(16);
            continue;
        }
        for (int y = 0; y < SCREEN_H; y++) {
            uint16_t *dst = (uint16_t *)((uint8_t *)screen->pixels + y * screen->pitch);
            memcpy(dst, &fb[y * SCREEN_W], SCREEN_W * sizeof(uint16_t));
        }
        if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
        SDL_Flip(screen);
        SDL_Delay(1);
    }

    if (joystick) SDL_JoystickClose(joystick);
    if (audio_ok) SDL_CloseAudio();
    save_scores();
    SDL_Quit();
    return 0;
}
