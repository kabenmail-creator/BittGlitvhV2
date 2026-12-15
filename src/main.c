/*
 * BYTE THE GECKO: 16-BIT OVERDRIVE (Acto 1 - Ciudad Neon 1994)
 * Edicion Nativa BittBoy (320x240 @ 60 FPS - C + SDL 1.2)
 */

#include <SDL.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define SCREEN_W 320
#define SCREEN_H 240
#define TILE_SZ  16
#define MAP_W    200
#define MAP_H    15

static SDL_Surface *screen = NULL;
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
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > SCREEN_W ? SCREEN_W : x + w;
    int y1 = y + h > SCREEN_H ? SCREEN_H : y + h;
    for (int py = y0; py < y1; py++) {
        uint16_t *row = &fb[py * SCREEN_W + x0];
        for (int px = x0; px < x1; px++) *row++ = c;
    }
}

/* =========================================================================
 * 1. MAPA DE TILES Y NIVELES (ACTO 1)
 * ========================================================================= */
static uint8_t level_map[MAP_H][MAP_W];

void build_level_1(void) {
    memset(level_map, 0, sizeof(level_map));
    for (int x = 0; x < MAP_W; x++) {
        level_map[12][x] = 1; level_map[13][x] = 2; level_map[14][x] = 2;
    }
    for (int x = 18; x < 24; x++) level_map[12][x] = 0;
    for (int x = 45; x < 52; x++) level_map[12][x] = 0;
    for (int x = 85; x < 95; x++) level_map[12][x] = 0;
    for (int x = 140; x < 152; x++) level_map[12][x] = 0;

    level_map[9][12] = 3; level_map[9][13] = 3;
    level_map[9][30] = 3; level_map[9][31] = 3;
    level_map[8][32] = 3; level_map[8][33] = 3;

    for (int x = 58; x < 68; x++) level_map[9][x] = 1;
    for (int x = 74; x < 80; x++) level_map[7][x] = 3;

    level_map[10][100] = 3; level_map[8][104] = 3; level_map[6][108] = 3;

    for (int x = 114; x < 132; x++) {
        level_map[11][x] = 1;
        if (x % 5 == 0) level_map[8][x] = 3;
    }

    for (int x = 158; x < 172; x++) level_map[9][x] = 1;
    for (int x = 175; x < 185; x++) level_map[7][x] = 3;

    level_map[11][192] = 4;
}

/* =========================================================================
 * 2. ENTIDADES: JUGADOR (BYTE), ENEMIGOS, COLECCIONABLES
 * ========================================================================= */
typedef struct {
    float x, y, vx, vy;
    int facing; /* 1=right, -1=left */
    int state;  /* 0=idle, 1=running, 2=jumping, 3=dash */
    int anim_frame;
    float anim_timer;
    int lives;
    int chips, vhs, score;
    float overclock;
    float dash_cooldown, dash_timer;
    int on_ground;
} Player;

typedef struct {
    float x, y, vx;
    int active, type, anim;
} Enemy;

typedef struct {
    int tx, ty, type, active;
} Item;

static Player byte_p;
#define MAX_ENEMIES 24
static Enemy enemies[MAX_ENEMIES];
#define MAX_ITEMS 60
static Item items[MAX_ITEMS];

static float cam_x = 0;
static float global_time = 0;
static float glitch_flash = 0;
static int game_state = 0; /* 0=title, 1=playing, 2=stage clear, 3=game over */

void init_game(void) {
    byte_p.x = 32; byte_p.y = 120;
    byte_p.vx = 0; byte_p.vy = 0;
    byte_p.facing = 1; byte_p.state = 0;
    byte_p.lives = 3; byte_p.chips = 0; byte_p.vhs = 0; byte_p.score = 0;
    byte_p.overclock = 0.0f; byte_p.dash_cooldown = 0; byte_p.dash_timer = 0;
    byte_p.on_ground = 0;

    build_level_1();

    memset(enemies, 0, sizeof(enemies));
    int ex[] = {400, 620, 1100, 1350, 1600, 2100, 2400};
    for (int i = 0; i < 7; i++) {
        enemies[i].x = ex[i]; enemies[i].y = 176;
        enemies[i].vx = -40; enemies[i].active = 1; enemies[i].type = 0;
    }

    memset(items, 0, sizeof(items));
    int item_idx = 0;
    int item_spots[][2] = {
        {15, 10}, {16, 10}, {28, 8}, {29, 8}, {35, 10},
        {60, 7}, {61, 7}, {62, 7}, {75, 5}, {76, 5},
        {101, 8}, {105, 6}, {109, 4}, {120, 9}, {122, 9},
        {160, 7}, {162, 7}, {164, 7}, {178, 5}, {180, 5}
    };
    for (int i = 0; i < 20 && item_idx < MAX_ITEMS; i++) {
        items[item_idx].tx = item_spots[i][0];
        items[item_idx].ty = item_spots[i][1];
        items[item_idx].type = (i % 5 == 0) ? 1 : 0; /* 0=chip, 1=vhs */
        items[item_idx].active = 1;
        item_idx++;
    }

    cam_x = 0; game_state = 1;
}

/* =========================================================================
 * 3. AUDIO CHIPTUNE
 * ========================================================================= */
static volatile float sound_freq = 0, sound_dur = 0, sound_vol = 0;
static int audio_ok = 0;

static void audio_cb(void *userdata, Uint8 *stream, int len) {
    (void)userdata; int16_t *out = (int16_t *)stream;
    int samples = len / 2;
    for (int i = 0; i < samples; i++) {
        int16_t val = 0;
        if (sound_dur > 0.0f) {
            float dt = 1.0f / 22050.0f; sound_dur -= dt;
            static float phase = 0; phase += sound_freq * dt;
            if (phase >= 1.0f) phase -= 1.0f;
            val = (phase < 0.5f ? 8000 : -8000) * sound_vol;
        }
        out[i] = val;
    }
}

void play_sfx(float f, float d, float v) {
    if (!audio_ok) return;
    SDL_LockAudio(); sound_freq = f; sound_dur = d; sound_vol = v; SDL_UnlockAudio();
}

/* =========================================================================
 * 4. DIBUJO DE SPRITES (BYTE, ENEMIGOS, TILES)
 * ========================================================================= */
void draw_byte_sprite(int sx, int sy, int frame, int facing, int is_dash) {
    uint16_t g_dark = rgb(22, 101, 52);
    uint16_t g_mid  = rgb(34, 197, 94);
    uint16_t g_bright = rgb(132, 204, 22);
    uint16_t d_vest = rgb(29, 78, 216);
    uint16_t shoe   = rgb(239, 68, 68);
    uint16_t glass  = rgb(15, 23, 42);

    if (is_dash) { g_mid = rgb(6, 182, 212); g_bright = rgb(165, 243, 252); }

    int ox = sx - 10;
    int oy = sy - 28;

    /* Cabeza y gafas */
    fill_rect(ox + 6, oy + 2, 12, 10, g_mid);
    fill_rect(ox + 10, oy + 4, 8, 4, glass);
    fill_rect(ox + 8, oy + 8, 4, 1, rgb(255, 255, 255)); /* sonrisa */

    /* Chaleco vaquero */
    fill_rect(ox + 5, oy + 12, 14, 10, d_vest);
    fill_rect(ox + 4, oy + 13, 2, 6, rgb(56, 189, 248));

    /* Cola */
    int tx = facing > 0 ? ox - 2 : ox + 22;
    fill_rect(tx, oy + 14, 4, 4, g_dark);
    fill_rect(tx + (facing > 0 ? -2 : 2), oy + 12, 3, 3, g_bright);

    /* Piernas y Zapatillas */
    int leg_offset = (frame % 3) * 2;
    fill_rect(ox + 5, oy + 22, 4, 4, g_dark);
    fill_rect(ox + 13, oy + 22, 4, 4, g_dark);
    fill_rect(ox + 3 + leg_offset, oy + 26, 6, 4, shoe);
    fill_rect(ox + 11 - leg_offset, oy + 26, 6, 4, shoe);
}

void draw_enemy_crt(int sx, int sy, int anim) {
    uint16_t body = rgb(100, 116, 139);
    uint16_t screen_c = rgb(30, 41, 59);
    uint16_t eye = rgb(239, 68, 68);

    int ox = sx - 8;
    int oy = sy - 14;

    fill_rect(ox, oy, 16, 12, body);
    fill_rect(ox + 2, oy + 2, 12, 8, screen_c);
    fill_rect(ox + 4, oy + 4, 3, 3, eye);
    fill_rect(ox + 9, oy + 4, 3, 3, eye);

    /* Patas robóticas */
    int po = anim ? 1 : 0;
    fill_rect(ox, oy + 12, 2, 4 + po, rgb(30, 41, 59));
    fill_rect(ox + 14, oy + 12, 2, 4 + po, rgb(30, 41, 59));
}

void draw_tile(int x, int y, int type) {
    if (type == 1) { /* Techo */
        fill_rect(x, y, 16, 4, rgb(203, 213, 225));
        fill_rect(x, y + 4, 16, 12, rgb(153, 27, 27));
        fill_rect(x, y + 6, 16, 1, rgb(185, 28, 28));
    } else if (type == 2) { /* Ladrillo interior */
        fill_rect(x, y, 16, 16, rgb(127, 29, 29));
        fill_rect(x, y + 7, 16, 1, rgb(153, 27, 27));
    } else if (type == 3) { /* Plataforma metálica */
        fill_rect(x, y, 16, 5, rgb(148, 163, 184));
        fill_rect(x + 2, y + 5, 2, 6, rgb(71, 85, 105));
        fill_rect(x + 12, y + 5, 2, 6, rgb(71, 85, 105));
    } else if (type == 4) { /* Antena de Meta */
        fill_rect(x + 6, y, 4, 16, rgb(56, 189, 248));
        fill_rect(x + 2, y + 2, 12, 2, rgb(250, 204, 21));
    }
}

/* =========================================================================
 * 5. BUCLE DE JUEGO Y FISICAS
 * ========================================================================= */
enum { BTN_UP, BTN_DOWN, BTN_LEFT, BTN_RIGHT, BTN_A, BTN_B, BTN_START, BTN_SELECT, BTN_COUNT };
static int btn_curr[BTN_COUNT] = {0};
static int btn_prev[BTN_COUNT] = {0};

static int key_to_btn(SDLKey k) {
    switch (k) {
        case SDLK_UP:     return BTN_UP;
        case SDLK_DOWN:   return BTN_DOWN;
        case SDLK_LEFT:   return BTN_LEFT;
        case SDLK_RIGHT:  return BTN_RIGHT;
        case SDLK_LCTRL:  case SDLK_z: return BTN_A;
        case SDLK_LALT:   case SDLK_x: return BTN_B;
        case SDLK_RETURN: return BTN_START;
        case SDLK_ESCAPE: return BTN_SELECT;
        default: return -1;
    }
}

int tile_at(float x, float y) {
    int tx = (int)(x / TILE_SZ);
    int ty = (int)(y / TILE_SZ);
    if (tx < 0 || tx >= MAP_W || ty < 0 || ty >= MAP_H) return 0;
    return level_map[ty][tx];
}

void update_game(float dt) {
    if (game_state == 0) {
        if (btn_curr[BTN_A] && !btn_prev[BTN_A]) init_game();
        return;
    }
    if (game_state == 2 || game_state == 3) {
        if (btn_curr[BTN_START] && !btn_prev[BTN_START]) game_state = 0;
        return;
    }

    /* Input y movimiento */
    float speed = (byte_p.overclock > 0) ? 170.0f : 125.0f;
    if (byte_p.dash_timer > 0) {
        byte_p.vx = byte_p.facing * 280.0f;
        byte_p.vy = 0;
        byte_p.dash_timer -= dt;
    } else {
        if (btn_curr[BTN_LEFT]) {
            byte_p.vx -= 400.0f * dt;
            if (byte_p.vx < -speed) byte_p.vx = -speed;
            byte_p.facing = -1;
            byte_p.state = 1;
        } else if (btn_curr[BTN_RIGHT]) {
            byte_p.vx += 400.0f * dt;
            if (byte_p.vx > speed) byte_p.vx = speed;
            byte_p.facing = 1;
            byte_p.state = 1;
        } else {
            byte_p.vx *= 0.85f;
            if (fabsf(byte_p.vx) < 5) { byte_p.vx = 0; byte_p.state = 0; }
        }

        /* Salto */
        if (btn_curr[BTN_A] && !btn_prev[BTN_A] && byte_p.on_ground) {
            byte_p.vy = -260.0f;
            byte_p.on_ground = 0;
            play_sfx(340, 0.12f, 0.5f);
        }

        /* Glitch Dash (Botón B) */
        if (byte_p.dash_cooldown > 0) byte_p.dash_cooldown -= dt;
        if (btn_curr[BTN_B] && !btn_prev[BTN_B] && byte_p.dash_cooldown <= 0) {
            byte_p.dash_timer = 0.22f;
            byte_p.dash_cooldown = 0.8f;
            glitch_flash = 0.15f;
            play_sfx(550, 0.18f, 0.6f);
        }

        byte_p.vy += 650.0f * dt; /* gravedad */
    }

    /* Aplicar movimiento X */
    byte_p.x += byte_p.vx * dt;
    if (byte_p.x < 10) byte_p.x = 10;
    if (byte_p.x > MAP_W * TILE_SZ - 16) byte_p.x = MAP_W * TILE_SZ - 16;

    /* Aplicar movimiento Y y colisiones */
    byte_p.y += byte_p.vy * dt;
    byte_p.on_ground = 0;

    int foot_y = (int)(byte_p.y);
    int head_y = (int)(byte_p.y - 28);
    int cx0 = (int)(byte_p.x - 6);
    int cx1 = (int)(byte_p.x + 6);

    if (tile_at(cx0, foot_y) || tile_at(cx1, foot_y)) {
        int ty = (foot_y / TILE_SZ) * TILE_SZ;
        byte_p.y = ty;
        byte_p.vy = 0;
        byte_p.on_ground = 1;
    }
    if (tile_at(cx0, head_y) || tile_at(cx1, head_y)) {
        byte_p.vy = 20;
    }

    if (byte_p.y > SCREEN_H + 20) { /* Caída */
        byte_p.lives--;
        if (byte_p.lives <= 0) { game_state = 3; play_sfx(120, 0.5f, 0.7f); }
        else { byte_p.x = cam_x + 30; byte_p.y = 100; byte_p.vy = 0; play_sfx(180, 0.3f, 0.5f); }
    }

    /* Cámara */
    float target_cam = byte_p.x - 120;
    if (target_cam < 0) target_cam = 0;
    if (target_cam > MAP_W * TILE_SZ - SCREEN_W) target_cam = MAP_W * TILE_SZ - SCREEN_W;
    cam_x += (target_cam - cam_x) * 4.0f * dt;

    /* Animación */
    byte_p.anim_timer += dt;
    if (byte_p.anim_timer > 0.08f) {
        byte_p.anim_timer = 0;
        byte_p.anim_frame = (byte_p.anim_frame + 1) % 6;
    }

    /* Enemigos */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;
        enemies[i].x += enemies[i].vx * dt;
        if (tile_at(enemies[i].x, enemies[i].y + 1) == 0) enemies[i].vx *= -1;

        /* Colisión con jugador */
        float dx = fabsf(byte_p.x - enemies[i].x);
        float dy = fabsf(byte_p.y - 12 - enemies[i].y);
        if (dx < 14 && dy < 16) {
            if (byte_p.vy > 10 && byte_p.y < enemies[i].y + 2) {
                enemies[i].active = 0;
                byte_p.vy = -180.0f;
                byte_p.score += 200;
                byte_p.overclock += 0.15f;
                play_sfx(440, 0.1f, 0.5f);
            } else if (byte_p.dash_timer > 0) {
                enemies[i].active = 0;
                byte_p.score += 250;
                play_sfx(480, 0.12f, 0.6f);
            } else {
                byte_p.lives--;
                byte_p.x -= byte_p.facing * 40;
                play_sfx(140, 0.3f, 0.6f);
                if (byte_p.lives <= 0) game_state = 3;
            }
        }
    }

    /* Coleccionables */
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!items[i].active) continue;
        float ix = items[i].tx * TILE_SZ + 8;
        float iy = items[i].ty * TILE_SZ + 8;
        if (fabsf(byte_p.x - ix) < 14 && fabsf(byte_p.y - 14 - iy) < 16) {
            items[i].active = 0;
            if (items[i].type == 0) { byte_p.chips++; byte_p.score += 50; byte_p.overclock += 0.05f; }
            else { byte_p.vhs++; byte_p.score += 300; byte_p.overclock += 0.25f; }
            play_sfx(650, 0.06f, 0.4f);
        }
    }

    if (byte_p.overclock > 1.0f) byte_p.overclock = 1.0f;

    /* Meta */
    if (byte_p.x > 192 * TILE_SZ) {
        game_state = 2;
        play_sfx(580, 0.4f, 0.6f);
    }
}

/* =========================================================================
 * 6. RENDERIZADO COMPLETO
 * ========================================================================= */
void draw_screen(void) {
    if (game_state == 0) {
        fill_rect(0, 0, SCREEN_W, SCREEN_H, rgb(15, 23, 42));
        /* Título */
        fill_rect(40, 40, 240, 40, rgb(29, 78, 216));
        fill_rect(44, 44, 232, 32, rgb(30, 41, 59));
        /* Texto pixelado (simplificado en bloques para título grande) */
        fill_rect(54, 52, 212, 16, rgb(132, 204, 22));
        fill_rect(48, 110, 224, 2, rgb(244, 63, 94));
        fill_rect(100, 140, 120, 14, rgb(239, 68, 68));
        return;
    }

    /* Atardecer dithered de 16 bits */
    uint16_t sky_top = rgb(24, 12, 48);
    uint16_t sky_mid = rgb(194, 65, 12);
    uint16_t sky_bot = rgb(251, 146, 60);

    for (int y = 0; y < SCREEN_H; y++) {
        uint16_t c = (y < 80) ? sky_top : ((y < 160) ? sky_mid : sky_bot);
        uint16_t *row = &fb[y * SCREEN_W];
        for (int x = 0; x < SCREEN_W; x++) *row++ = c;
    }

    /* Parallax: Siluetas de fondo (Capa 2) */
    int bg_offset = (int)(cam_x * 0.25f) % 120;
    for (int i = -1; i < 4; i++) {
        int bx = i * 120 - bg_offset;
        fill_rect(bx + 10, 110, 30, 80, rgb(55, 48, 74));
        fill_rect(bx + 50, 90, 45, 100, rgb(48, 40, 68));
        fill_rect(bx + 110, 120, 25, 70, rgb(55, 48, 74));
    }

    /* Nivel y Tiles (Capa 1) */
    int start_tx = (int)(cam_x / TILE_SZ);
    int end_tx = start_tx + (SCREEN_W / TILE_SZ) + 2;
    if (end_tx > MAP_W) end_tx = MAP_W;

    for (int ty = 0; ty < MAP_H; ty++) {
        for (int tx = start_tx; tx < end_tx; tx++) {
            int t = level_map[ty][tx];
            if (t > 0) {
                draw_tile(tx * TILE_SZ - (int)cam_x, ty * TILE_SZ, t);
            }
        }
    }

    /* Coleccionables */
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (!items[i].active) continue;
        int ix = items[i].tx * TILE_SZ + 4 - (int)cam_x;
        int iy = items[i].ty * TILE_SZ + 4;
        if (ix > -16 && ix < SCREEN_W) {
            if (items[i].type == 0) { /* CHIP */
                fill_rect(ix, iy, 8, 8, rgb(250, 204, 21));
                fill_rect(ix + 2, iy + 2, 4, 4, rgb(245, 158, 11));
            } else { /* VHS */
                fill_rect(ix, iy, 10, 6, rgb(30, 41, 59));
                fill_rect(ix + 2, iy + 1, 6, 2, rgb(255, 255, 255));
            }
        }
    }

    /* Enemigos */
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;
        int ex = (int)enemies[i].x - (int)cam_x;
        int ey = (int)enemies[i].y;
        if (ex > -16 && ex < SCREEN_W + 16) {
            draw_enemy_crt(ex, ey, ((int)(global_time * 8)) % 2);
        }
    }

    /* Jugador (Byte) */
    int px = (int)byte_p.x - (int)cam_x;
    int py = (int)byte_p.y;
    draw_byte_sprite(px, py, byte_p.anim_frame, byte_p.facing, byte_p.dash_timer > 0);

    /* Efecto Glitch Flash */
    if (glitch_flash > 0) {
        for (int s = 0; s < 8; s++) {
            int gy = rand() % (SCREEN_H - 10);
            int gh = 3 + rand() % 8;
            fill_rect(0, gy, SCREEN_W, gh, rgb(6, 182, 212));
        }
    }

    /* HUD superior */
    fill_rect(0, 0, SCREEN_W, 22, rgb(15, 23, 42));
    /* Barras de vida y chips */
    fill_rect(8, 4, 8, 8, rgb(239, 68, 68));
    fill_rect(20, 4, 8, 8, rgb(239, 68, 68));
    fill_rect(32, 4, 8, 8, byte_p.lives >= 3 ? rgb(239, 68, 68) : rgb(71, 85, 105));

    /* Barra Overclock */
    fill_rect(60, 6, 60, 10, rgb(30, 41, 59));
    fill_rect(62, 8, (int)(56 * byte_p.overclock), 6, rgb(6, 182, 212));

    /* Estado de fase */
    if (game_state == 2) {
        fill_rect(50, 80, 220, 80, rgb(15, 23, 42));
        fill_rect(54, 84, 212, 72, rgb(30, 41, 59));
    } else if (game_state == 3) {
        fill_rect(50, 80, 220, 80, rgb(15, 23, 42));
        fill_rect(54, 84, 212, 72, rgb(153, 27, 27));
    }
}

/* =========================================================================
 * 7. BUCLE PRINCIPAL
 * ========================================================================= */
int main(int argc, char **argv) {
    (void)argc; (void)argv;
    srand((unsigned)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) return 1;

    screen = SDL_SetVideoMode(SCREEN_W, SCREEN_H, 16, SDL_SWSURFACE);
    if (!screen) { SDL_Quit(); return 1; }
    SDL_ShowCursor(SDL_DISABLE);

    SDL_AudioSpec want, have;
    memset(&want, 0, sizeof(want));
    want.freq = 22050; want.format = AUDIO_S16SYS;
    want.channels = 1; want.samples = 512; want.callback = audio_cb;
    if (SDL_OpenAudio(&want, &have) == 0) { audio_ok = 1; SDL_PauseAudio(0); }

    Uint32 last_ticks = SDL_GetTicks();
    int running = 1;

    while (running) {
        memcpy(btn_prev, btn_curr, sizeof(btn_curr));
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = 0;
            else if (ev.type == SDL_KEYDOWN) {
                int b = key_to_btn(ev.key.keysym.sym);
                if (b >= 0) btn_curr[b] = 1;
            } else if (ev.type == SDL_KEYUP) {
                int b = key_to_btn(ev.key.keysym.sym);
                if (b >= 0) btn_curr[b] = 0;
            }
        }

        if (btn_curr[BTN_SELECT]) running = 0;

        Uint32 now = SDL_GetTicks();
        float dt = (now - last_ticks) / 1000.0f;
        last_ticks = now;
        if (dt > 0.05f) dt = 0.05f;
        global_time += dt;
        if (glitch_flash > 0) glitch_flash -= dt;

        update_game(dt);
        draw_screen();

        if (SDL_MUSTLOCK(screen)) SDL_LockSurface(screen);
        memcpy(screen->pixels, fb, sizeof(fb));
        if (SDL_MUSTLOCK(screen)) SDL_UnlockSurface(screen);
        SDL_Flip(screen);

        Uint32 frame_ms = SDL_GetTicks() - now;
        if (frame_ms < 16) SDL_Delay(16 - frame_ms);
    }

    if (audio_ok) SDL_CloseAudio();
    SDL_Quit();
    return 0;
}
