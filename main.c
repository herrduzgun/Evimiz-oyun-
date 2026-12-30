/*
 * EVIMIZ - GBA Salon Duzenleme Oyunu (60 FPS Optimize Surum)
 *
 * Ozellikler:
 *  - Mode 4 (240x160 8bpp) + EWRAM cift tampon + DMA3 aktarim
 *  - Tamamen tamsayi / fixed-point matematik (sifir float)
 *  - On-render edilmis arka plan (BG_CACHE) ile ultra hizli kare yenileme
 *  - Ok tuslari (D-Pad) ile dogrudan esyalar ve kopek arasi akilli gecis
 *  - 14 salon esyasi + otonom siyah-beyaz kopek (toz bulutu, kalp, zil sesi)
 *  - Turkce karakter destekli 4x7 piksel font (C, G, I, O, S, U)
 *
 * Harici kutuphane bagimliligi YOKTUR.
 */

#include <stdint.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;

/* GBA Donanim Kayitlari */
#define REG_DISPCNT     (*(volatile u16*)0x04000000)
#define REG_VCOUNT      (*(volatile u16*)0x04000006)
#define REG_KEYINPUT    (*(volatile u16*)0x04000130)

#define REG_DMA3SAD     (*(volatile u32*)0x040000D4)
#define REG_DMA3DAD     (*(volatile u32*)0x040000D8)
#define REG_DMA3CNT     (*(volatile u32*)0x040000DC)

#define REG_SOUNDCNT_L  (*(volatile u16*)0x04000080)
#define REG_SOUNDCNT_H  (*(volatile u16*)0x04000082)
#define REG_SOUNDCNT_X  (*(volatile u16*)0x04000084)
#define REG_SOUND1CNT_L (*(volatile u16*)0x04000060)
#define REG_SOUND1CNT_H (*(volatile u16*)0x04000062)
#define REG_SOUND1CNT_X (*(volatile u16*)0x04000064)

#define BG_PALETTE      ((volatile u16*)0x05000000)
#define VRAM_PAGE0      ((u32*)0x06000000)
#define VRAM_PAGE1      ((u32*)0x0600A000)

/* EWRAM guvenli bolgesi (0x02020000..0x02033600) - IWRAM tasmasi olmaz */
#define BG_CACHE        ((u8*)0x02020000)
#define FB_BUF          ((u8*)0x0202A000)

#define SCREEN_W        240
#define SCREEN_H        160
#define SCREEN_BYTES    (SCREEN_W * SCREEN_H)

#define DCNT_MODE4      0x0004
#define DCNT_BG2        0x0400
#define DCNT_PAGE       0x0010

#define KEY_A           0x0001
#define KEY_B           0x0002
#define KEY_SELECT      0x0004
#define KEY_START       0x0008
#define KEY_RIGHT       0x0010
#define KEY_LEFT        0x0020
#define KEY_UP          0x0040
#define KEY_DOWN        0x0080
#define KEY_R           0x0100
#define KEY_L           0x0200
#define KEY_DPAD        (KEY_RIGHT | KEY_LEFT | KEY_UP | KEY_DOWN)

#define DMA_ENABLE      0x80000000u
#define DMA_32BIT       0x04000000u

#define RGB(r,g,b) ((u16)((((r)>>3)&31) | ((((g)>>3)&31)<<5) | ((((b)>>3)&31)<<10)))

enum {
    C_OUTER = 0, C_HUD_BG, C_HUD_ACC, C_WHITE, C_CREAM,
    C_MINT, C_MINT_D, C_MINT_L, C_WALL, C_WALL_D,
    C_FLOOR_L, C_FLOOR_M, C_FLOOR_S, C_GLASS, C_GLASS_L,
    C_BALC, C_BALC_S, C_RAIL, C_SOFA, C_SOFA_L, C_SOFA_D,
    C_WOOD_D, C_WOOD_M, C_WOOD_L, C_TV, C_CAB, C_CAB_S,
    C_BERJ, C_BERJ_L, C_BERJ_D, C_PINE_D, C_PINE_L,
    C_RED, C_YELLOW, C_ORANGE, C_RUG, C_RUG_PAT, C_RUG_BDR,
    C_DOG_BLK, C_PINK, C_SHADOW, C_DUST_L, C_DUST_M,
    C_BOOK_B, C_BOOK_G, C_POT, C_LAMP, C_BLACK, C_COUNT
};

static const u16 palette_data[C_COUNT] = {
    RGB(26, 32, 40),    RGB(20, 30, 44),    RGB(38, 56, 76),
    RGB(250, 250, 245), RGB(238, 232, 214), RGB(130, 198, 170),
    RGB(92, 154, 130),  RGB(170, 224, 198), RGB(220, 212, 194),
    RGB(78, 70, 62),    RGB(216, 184, 140), RGB(202, 168, 124),
    RGB(174, 142, 102), RGB(136, 200, 236), RGB(196, 232, 248),
    RGB(202, 200, 194), RGB(166, 164, 158), RGB(56, 64, 72),
    RGB(112, 130, 146), RGB(146, 164, 180), RGB(78, 94, 110),
    RGB(108, 70, 44),   RGB(144, 98, 64),   RGB(176, 130, 92),
    RGB(26, 30, 38),    RGB(240, 240, 236), RGB(192, 196, 192),
    RGB(214, 156, 60),  RGB(238, 188, 92),  RGB(164, 112, 36),
    RGB(32, 102, 60),   RGB(66, 152, 88),   RGB(230, 62, 64),
    RGB(250, 208, 62),  RGB(248, 130, 38),  RGB(230, 216, 192),
    RGB(186, 104, 84),  RGB(118, 152, 130), RGB(28, 28, 32),
    RGB(236, 118, 130), RGB(144, 118, 86),  RGB(234, 230, 220),
    RGB(190, 184, 172), RGB(72, 116, 178),  RGB(82, 154, 102),
    RGB(188, 100, 66),  RGB(252, 234, 162), RGB(12, 14, 18)
};

/* Oda Olculeri: 5m x 4m (1 metre = 30 piksel) */
#define ROOM_X 42
#define ROOM_Y 20
#define ROOM_W 150
#define ROOM_H 120
#define BALC_X (ROOM_X + ROOM_W + 4)
#define BALC_Y 40
#define BALC_W 26
#define BALC_H 80

static inline void dma3_copy32(void* dst, const void* src, u32 bytes) {
    REG_DMA3SAD = (u32)src;
    REG_DMA3DAD = (u32)dst;
    REG_DMA3CNT = (bytes >> 2) | DMA_32BIT | DMA_ENABLE;
}

static inline void vsync(void) {
    while (REG_VCOUNT >= 160) {}
    while (REG_VCOUNT < 160) {}
}

static u8* draw_target = 0;

static inline void put_px(s32 x, s32 y, u8 c) {
    if ((u32)x < SCREEN_W && (u32)y < SCREEN_H) {
        draw_target[y * SCREEN_W + x] = c;
    }
}

static void hline_fast(s32 x, s32 y, s32 w, u8 c) {
    if ((u32)y >= SCREEN_H || w <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (w <= 0) return;

    u8* p = draw_target + y * SCREEN_W + x;
    while (w > 0 && ((uintptr_t)p & 3u)) { *p++ = c; w--; }
    u32 c4 = (u32)c | ((u32)c << 8) | ((u32)c << 16) | ((u32)c << 24);
    u32* p4 = (u32*)p;
    while (w >= 4) { *p4++ = c4; w -= 4; }
    p = (u8*)p4;
    while (w-- > 0) *p++ = c;
}

static void vline_fast(s32 x, s32 y, s32 h, u8 c) {
    if ((u32)x >= SCREEN_W || h <= 0) return;
    if (y < 0) { h += y; y = 0; }
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    u8* p = draw_target + y * SCREEN_W + x;
    while (h-- > 0) { *p = c; p += SCREEN_W; }
}

static void fill_rect(s32 x, s32 y, s32 w, s32 h, u8 c) {
    if (w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > SCREEN_W) w = SCREEN_W - x;
    if (y + h > SCREEN_H) h = SCREEN_H - y;
    if (w <= 0 || h <= 0) return;

    u32 c4 = (u32)c | ((u32)c << 8) | ((u32)c << 16) | ((u32)c << 24);
    u8* row = draw_target + y * SCREEN_W + x;
    while (h-- > 0) {
        u8* p = row;
        s32 rem = w;
        while (rem > 0 && ((uintptr_t)p & 3u)) { *p++ = c; rem--; }
        u32* p4 = (u32*)p;
        while (rem >= 4) { *p4++ = c4; rem -= 4; }
        p = (u8*)p4;
        while (rem-- > 0) *p++ = c;
        row += SCREEN_W;
    }
}

static void rect_outline(s32 x, s32 y, s32 w, s32 h, u8 c) {
    if (w <= 0 || h <= 0) return;
    hline_fast(x, y, w, c);
    hline_fast(x, y + h - 1, w, c);
    vline_fast(x, y, h, c);
    vline_fast(x + w - 1, y, h, c);
}

static void fill_disc_small(s32 cx, s32 cy, s32 r, u8 c) {
    s32 dy, r2 = r * r;
    for (dy = -r; dy <= r; dy++) {
        s32 dx, max_dx = 0;
        for (dx = r; dx >= 0; dx--) {
            if (dx * dx + dy * dy <= r2) { max_dx = dx; break; }
        }
        hline_fast(cx - max_dx, cy + dy, max_dx * 2 + 1, c);
    }
}

/* Keskin 4x7 Turkce Karakter Destekli Piksel Font */
static const u8 font4x7[][7] = {
    {0x0,0x6,0x9,0x9,0x9,0x6,0x0}, /* 0 */ {0x0,0x2,0x6,0x2,0x2,0x7,0x0}, /* 1 */
    {0x0,0x6,0x9,0x2,0x4,0xF,0x0}, /* 2 */ {0x0,0xE,0x1,0x6,0x1,0xE,0x0}, /* 3 */
    {0x0,0x9,0x9,0xF,0x1,0x1,0x0}, /* 4 */ {0x0,0xF,0x8,0xE,0x1,0xE,0x0}, /* 5 */
    {0x0,0x6,0x8,0xE,0x9,0x6,0x0}, /* 6 */ {0x0,0xF,0x1,0x2,0x4,0x4,0x0}, /* 7 */
    {0x0,0x6,0x9,0x6,0x9,0x6,0x0}, /* 8 */ {0x0,0x6,0x9,0x7,0x1,0x6,0x0}, /* 9 */
    {0x0,0x6,0x9,0xF,0x9,0x9,0x0}, /* A */ {0x0,0xE,0x9,0xE,0x9,0xE,0x0}, /* B */
    {0x0,0x7,0x8,0x8,0x8,0x7,0x0}, /* C */ {0x0,0xE,0x9,0x9,0x9,0xE,0x0}, /* D */
    {0x0,0xF,0x8,0xE,0x8,0xF,0x0}, /* E */ {0x0,0xF,0x8,0xE,0x8,0x8,0x0}, /* F */
    {0x0,0x7,0x8,0xB,0x9,0x7,0x0}, /* G */ {0x0,0x9,0x9,0xF,0x9,0x9,0x0}, /* H */
    {0x0,0x7,0x2,0x2,0x2,0x7,0x0}, /* I */ {0x0,0x3,0x1,0x1,0x9,0x6,0x0}, /* J */
    {0x0,0x9,0xA,0xC,0xA,0x9,0x0}, /* K */ {0x0,0x8,0x8,0x8,0x8,0xF,0x0}, /* L */
    {0x0,0x9,0xF,0xF,0x9,0x9,0x0}, /* M */ {0x0,0x9,0xD,0xB,0x9,0x9,0x0}, /* N */
    {0x0,0x6,0x9,0x9,0x9,0x6,0x0}, /* O */ {0x0,0xE,0x9,0xE,0x8,0x8,0x0}, /* P */
    {0x0,0x6,0x9,0x9,0xA,0x5,0x0}, /* Q */ {0x0,0xE,0x9,0xE,0xA,0x9,0x0}, /* R */
    {0x0,0x7,0x8,0x6,0x1,0xE,0x0}, /* S */ {0x0,0xF,0x4,0x4,0x4,0x4,0x0}, /* T */
    {0x0,0x9,0x9,0x9,0x9,0x6,0x0}, /* U */ {0x0,0x9,0x9,0x9,0x6,0x6,0x0}, /* V */
    {0x0,0x9,0x9,0xF,0xF,0x9,0x0}, /* W */ {0x0,0x9,0x6,0x6,0x6,0x9,0x0}, /* X */
    {0x0,0x9,0x9,0x6,0x2,0x2,0x0}, /* Y */ {0x0,0xF,0x2,0x4,0x8,0xF,0x0}, /* Z */
    {0x0,0x0,0x0,0x0,0x0,0x0,0x0}, /* 36: space */
    {0x0,0x0,0x2,0x0,0x2,0x0,0x0}, /* 37: : */
    {0x0,0x1,0x2,0x2,0x4,0x8,0x0}, /* 38: / */
    {0x0,0x0,0x0,0xE,0x0,0x0,0x0}, /* 39: - */
    {0x0,0x4,0x4,0x4,0x0,0x4,0x0}, /* 40: ! */
    {0x0,0x0,0x0,0x0,0x0,0x4,0x0}, /* 41: . */
    {0x0,0x0,0x9,0x6,0x9,0x0,0x0}, /* 42: x */
    {0x0,0x7,0x8,0x8,0x8,0x7,0x2}, /* 43: Ç */
    {0x6,0x7,0x8,0xB,0x9,0x7,0x0}, /* 44: Ğ */
    {0x2,0x7,0x2,0x2,0x2,0x7,0x0}, /* 45: İ */
    {0xA,0x6,0x9,0x9,0x9,0x6,0x0}, /* 46: Ö */
    {0x0,0x7,0x8,0x6,0x1,0xE,0x2}, /* 47: Ş */
    {0xA,0x9,0x9,0x9,0x9,0x6,0x0}, /* 48: Ü */
    {0x0,0x0,0x4,0xE,0x4,0x0,0x0}, /* 49: + */
    {0x0,0x0,0x0,0x0,0x0,0x0,0x0}, /* 50: unused */
    {0x0,0x4,0x4,0x0,0x0,0x0,0x0}, /* 51: unused */
    {0x0,0x6,0x9,0x2,0x0,0x2,0x0}, /* 52: ? */
};

static u8 utf8_next_glyph(const char** s) {
    const u8* p = (const u8*)(*s);
    u8 b = *p++;
    if (b == 0) return 255;
    if (b >= 0xC0 && *p != 0) {
        u8 b2 = *p++;
        *s = (const char*)p;
        if (b == 0xC3) {
            if (b2 == 0x87 || b2 == 0xA7) return 43;
            if (b2 == 0x96 || b2 == 0xB6) return 46;
            if (b2 == 0x9C || b2 == 0xBC) return 48;
        } else if (b == 0xC4) {
            if (b2 == 0x9E || b2 == 0x9F) return 44;
            if (b2 == 0xB0) return 45;
            if (b2 == 0xB1) return (u8)(10 + 'I' - 'A');
        } else if (b == 0xC5) {
            if (b2 == 0x9E || b2 == 0x9F) return 47;
        }
        return 36;
    }
    *s = (const char*)p;
    if (b >= '0' && b <= '9') return (u8)(b - '0');
    if (b >= 'A' && b <= 'Z') return (u8)(10 + b - 'A');
    if (b >= 'a' && b <= 'z') return (b == 'x') ? 42 : (u8)(10 + b - 'a');
    switch (b) {
        case ':': return 37;
        case '/': return 38;
        case '-': return 39;
        case '!': return 40;
        case '.': return 41;
        case '+': return 49;
        case '?': return 52;
        default:  return 36;
    }
}

static void draw_text(s32 x, s32 y, const char* str, u8 col) {
    s32 cx = x;
    while (*str) {
        u8 g = utf8_next_glyph(&str);
        if (g == 255) break;
        if (g != 36) {
            s32 r, k;
            for (r = 0; r < 7; r++) {
                u8 bits = font4x7[g][r];
                if (!bits) continue;
                for (k = 0; k < 4; k++) {
                    if (bits & (1 << (3 - k))) put_px(cx + k, y + r, col);
                }
            }
        }
        cx += 5;
    }
}

static void draw_int2(s32 x, s32 y, s32 val, u8 col) {
    char buf[3];
    s32 tens = 0;
    if (val < 0) val = 0;
    if (val > 99) val = 99;
    while (val >= 10) { val -= 10; tens++; }
    buf[0] = (char)('0' + tens);
    buf[1] = (char)('0' + val);
    buf[2] = '\0';
    draw_text(x, y, buf, col);
}

static void draw_int3(s32 x, s32 y, s32 val, u8 col) {
    char buf[4];
    s32 h = 0, t = 0;
    if (val < 0) val = 0;
    if (val > 999) val = 999;
    while (val >= 100) { val -= 100; h++; }
    while (val >= 10)  { val -= 10;  t++; }
    if (h > 0) {
        buf[0] = (char)('0' + h); buf[1] = (char)('0' + t);
        buf[2] = (char)('0' + val); buf[3] = '\0';
    } else if (t > 0) {
        buf[0] = (char)('0' + t); buf[1] = (char)('0' + val); buf[2] = '\0';
    } else {
        buf[0] = (char)('0' + val); buf[1] = '\0';
    }
    draw_text(x, y, buf, col);
}

/* PSG Ses Efektleri */
static u8 chime_timer = 0;

static void sound_init(void) {
    REG_SOUNDCNT_X  = 0x0080;
    REG_SOUNDCNT_L  = 0x1177;
    REG_SOUNDCNT_H  = 0x0002;
    REG_SOUND1CNT_L = 0x0000;
}

static void sfx_tick(void)  { REG_SOUND1CNT_H = 0x5180; REG_SOUND1CNT_X = 0xC740; }
static void sfx_drop(void)  { REG_SOUND1CNT_H = 0x9280; REG_SOUND1CNT_X = 0xC5E0; }
static void sfx_grab(void)  { REG_SOUND1CNT_H = 0x8180; REG_SOUND1CNT_X = 0xC710; }
static void sfx_chime_start(void) {
    chime_timer = 18;
    REG_SOUND1CNT_H = 0xD280;
    REG_SOUND1CNT_X = 0x8783; /* C6 */
}
static void sfx_update(void) {
    if (chime_timer > 0) {
        chime_timer--;
        if (chime_timer == 12) { REG_SOUND1CNT_H = 0xC280; REG_SOUND1CNT_X = 0x879D; } /* E6 */
        else if (chime_timer == 6) { REG_SOUND1CNT_H = 0xB380; REG_SOUND1CNT_X = 0xC7AC; } /* G6 */
    }
}

static u32 rng_state = 0x1A2B3C4Du;
static inline u32 rng_next(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state >> 16;
}

enum {
    ITEM_LSOFA = 0, ITEM_DINING, ITEM_TV, ITEM_COFFEE, ITEM_BERJER,
    ITEM_CABINET, ITEM_XMAS, ITEM_BOOKSHELF, ITEM_SHELF1, ITEM_SHELF2,
    ITEM_RUG, ITEM_POUF, ITEM_LAMP, ITEM_PLANT,
    NUM_FURNITURE, ENTITY_DOG = NUM_FURNITURE, NUM_ENTITIES
};

typedef struct {
    const char* name;
    s16 x, y, bw, bh;
    u8 cm_w, cm_h, rot, is_floor;
} Item;

static Item items[NUM_FURNITURE];

typedef enum { DOG_IDLE = 0, DOG_WALK, DOG_ESCAPE, DOG_HAPPY } DogState;

typedef struct {
    s32 x8, y8;
    s16 tx, ty;
    s8  dir;
    u8  state, anim, tail_phase;
    u16 timer;
} Dog;

static Dog dog;

typedef struct {
    s32 x8, y8;
    s16 vx8, vy8;
    u8  life, max_life, type; /* 0=toz, 1=kalp */
} Particle;

#define MAX_PARTICLES 20
static Particle particles[MAX_PARTICLES];

static u8  sel_idx = 0, last_furn_idx = 0, mode_grab = 0;
static s16 grab_ox = 0, grab_oy = 0;
static u8  grab_orot = 0, dpad_hold_frames = 0, reset_confirm_timer = 0;
static u32 frame_count = 0;
static u16 prev_keys = 0, cur_keys = 0;

static void item_size(const Item* it, s16* w, s16* h) {
    if (it->rot & 1) { *w = it->bh; *h = it->bw; }
    else             { *w = it->bw; *h = it->bh; }
}

static void item_clamp(Item* it) {
    s16 w, h;
    item_size(it, &w, &h);
    if (it->x < ROOM_X) it->x = ROOM_X;
    if (it->y < ROOM_Y) it->y = ROOM_Y;
    if (it->x + w > ROOM_X + ROOM_W) it->x = (s16)(ROOM_X + ROOM_W - w);
    if (it->y + h > ROOM_Y + ROOM_H) it->y = (s16)(ROOM_Y + ROOM_H - h);
}

static void entity_center(u8 idx, s32* cx, s32* cy) {
    if (idx == ENTITY_DOG) { *cx = dog.x8 >> 8; *cy = dog.y8 >> 8; return; }
    s16 w, h;
    item_size(&items[idx], &w, &h);
    *cx = items[idx].x + (w >> 1);
    *cy = items[idx].y + (h >> 1);
}

static void reset_room(void) {
    static const struct {
        const char* name; s16 x, y, bw, bh; u8 cm_w, cm_h, is_floor;
    } defs[NUM_FURNITURE] = {
        { "L-KÖŞE KOLTUK",  44,  22, 78, 54, 26, 18, 0 },
        { "YEMEK TAKIMI",  131,  31, 54, 42, 18, 14, 0 },
        { "TV ÜNİTESİ",     76, 124, 54, 14, 18,  5, 0 },
        { "ORTA SEHPA",     76,  50, 30, 18, 10,  6, 0 },
        { "BERJER",         44,  90, 24, 24,  8,  8, 0 },
        { "BEYAZ DOLAP",   134, 123, 42, 15, 14,  5, 0 },
        { "YILBAŞI AĞACI", 169,  98, 21, 21,  7,  7, 0 },
        { "KİTAPLIK",       44, 116, 11, 22,  4,  7, 0 },
        { "RAF 1",         130,  21, 24,  7,  8,  2, 0 },
        { "RAF 2",         160,  21, 24,  7,  8,  2, 0 },
        { "HALI",           56,  34, 68, 48, 23, 16, 1 },
        { "PUF",            78,  86, 15, 15,  5,  5, 0 },
        { "LAMBADER",       44,  77, 12, 12,  4,  4, 0 },
        { "SALON BİTKİSİ", 174,  78, 14, 14,  5,  5, 0 },
    };

    u8 i;
    for (i = 0; i < NUM_FURNITURE; i++) {
        items[i].name = defs[i].name;
        items[i].x = defs[i].x; items[i].y = defs[i].y;
        items[i].bw = defs[i].bw; items[i].bh = defs[i].bh;
        items[i].cm_w = defs[i].cm_w; items[i].cm_h = defs[i].cm_h;
        items[i].rot = 0; items[i].is_floor = defs[i].is_floor;
        item_clamp(&items[i]);
    }

    dog.x8 = 122 << 8; dog.y8 = 96 << 8;
    dog.tx = 122; dog.ty = 96; dog.dir = 1;
    dog.state = DOG_IDLE; dog.timer = 20;
    dog.anim = 0; dog.tail_phase = 0;
    for (i = 0; i < MAX_PARTICLES; i++) particles[i].life = 0;
    mode_grab = 0; reset_confirm_timer = 0;
}

static void spawn_particle(s32 x, s32 y, s16 vx8, s16 vy8, u8 life, u8 type) {
    u8 i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life == 0) {
            particles[i].x8 = x << 8; particles[i].y8 = y << 8;
            particles[i].vx8 = vx8; particles[i].vy8 = vy8;
            particles[i].life = life; particles[i].max_life = life;
            particles[i].type = type;
            return;
        }
    }
}

static void trigger_dog_escape(s32 threat_x, s32 threat_y) {
    s32 dx = (dog.x8 >> 8) - threat_x;
    s32 dy = (dog.y8 >> 8) - threat_y;
    s32 tx = (dx >= 0) ? (ROOM_X + ROOM_W - 14) : (ROOM_X + 14);
    s32 ty = (dy >= 0) ? (ROOM_Y + ROOM_H - 14) : (ROOM_Y + 14);
    s32 cx = dog.x8 >> 8, cy = dog.y8 >> 8;

    if ((tx - cx) > -18 && (tx - cx) < 18 && (ty - cy) > -18 && (ty - cy) < 18) {
        tx = (cx < ROOM_X + (ROOM_W >> 1)) ? (ROOM_X + ROOM_W - 14) : (ROOM_X + 14);
        ty = (cy < ROOM_Y + (ROOM_H >> 1)) ? (ROOM_Y + ROOM_H - 14) : (ROOM_Y + 14);
    }
    dog.tx = (s16)tx; dog.ty = (s16)ty;
    dog.state = DOG_ESCAPE; dog.timer = 45;
}

static void trigger_dog_happy(void) {
    dog.state = DOG_HAPPY; dog.timer = 75;
    sfx_chime_start();
    s32 dx = dog.x8 >> 8, dy = (dog.y8 >> 8) - 8;
    spawn_particle(dx - 5, dy,     -45, -160, 42, 1);
    spawn_particle(dx,     dy - 3,   0, -200, 48, 1);
    spawn_particle(dx + 5, dy,      45, -165, 42, 1);
}

static void dog_update(void) {
    s32 dx = (dog.tx << 8) - dog.x8, dy = (dog.ty << 8) - dog.y8;
    s32 adx = (dx < 0) ? -dx : dx,   ady = (dy < 0) ? -dy : dy;

    if (dog.state == DOG_HAPPY) {
        dog.tail_phase += 3;
        if (dog.timer > 0) {
            dog.timer--;
            if (dog.timer == 52 || dog.timer == 30) {
                spawn_particle(dog.x8 >> 8, (dog.y8 >> 8) - 9,
                               (s16)((rng_next() & 63) - 32), -180, 38, 1);
            }
        } else { dog.state = DOG_IDLE; dog.timer = 30; }
        return;
    }

    if (dog.state == DOG_ESCAPE) {
        dog.tail_phase += 4; dog.anim++;
        s32 spd = 820; /* ~3.2 px/kare: seri kacis */
        if (adx > spd || ady > spd) {
            s32 sx, sy;
            if (adx >= ady) {
                sx = (dx > 0) ? spd : -spd;
                sy = (ady > (adx >> 1)) ? ((dy > 0) ? (spd * 3) >> 2 : -((spd * 3) >> 2))
                   : (ady > (adx >> 2)) ? ((dy > 0) ? (spd >> 1) : -(spd >> 1))
                   : ((dy > 0) ? (spd >> 2) : -(spd >> 2));
            } else {
                sy = (dy > 0) ? spd : -spd;
                sx = (adx > (ady >> 1)) ? ((dx > 0) ? (spd * 3) >> 2 : -((spd * 3) >> 2))
                   : (adx > (ady >> 2)) ? ((dx > 0) ? (spd >> 1) : -(spd >> 1))
                   : ((dx > 0) ? (spd >> 2) : -(spd >> 2));
            }
            dog.x8 += sx; dog.y8 += sy;
            if (sx > 20) dog.dir = 1; else if (sx < -20) dog.dir = -1;
            if ((dog.anim % 3) == 0) {
                spawn_particle((dog.x8 >> 8) - dog.dir * 6, (dog.y8 >> 8) + 4,
                               (s16)(-dog.dir * (30 + (s32)(rng_next() & 31))),
                               (s16)(-20 - (s32)(rng_next() & 31)), 16, 0);
            }
        } else if (dog.timer > 8) {
            dog.tx = (s16)(ROOM_X + 14 + (rng_next() % (ROOM_W - 28)));
            dog.ty = (s16)(ROOM_Y + 14 + (rng_next() % (ROOM_H - 28)));
        }
        if (dog.timer > 0) dog.timer--;
        else { dog.state = DOG_IDLE; dog.timer = 28; }
    } else if (dog.state == DOG_WALK) {
        dog.tail_phase += 1; dog.anim++;
        s32 spd = 320; /* ~1.25 px/kare */
        if (adx > spd || ady > spd) {
            s32 sx = (adx > 256) ? ((dx > 0) ? spd : -spd) : dx;
            s32 sy = (ady > 256) ? ((dy > 0) ? spd : -spd) : dy;
            dog.x8 += sx; dog.y8 += sy;
            if (sx > 0) dog.dir = 1; else if (sx < 0) dog.dir = -1;
        } else {
            dog.state = DOG_IDLE;
            dog.timer = (u16)(25 + (rng_next() & 31));
        }
    } else {
        if ((frame_count & 7) == 0) dog.tail_phase++;
        if (dog.timer > 0) dog.timer--;
        else {
            dog.tx = (s16)(ROOM_X + 12 + (rng_next() % (ROOM_W - 24)));
            dog.ty = (s16)(ROOM_Y + 12 + (rng_next() % (ROOM_H - 24)));
            dog.state = DOG_WALK;
        }
    }

    if (dog.x8 < ((ROOM_X + 10) << 8)) dog.x8 = (ROOM_X + 10) << 8;
    if (dog.x8 > ((ROOM_X + ROOM_W - 10) << 8)) dog.x8 = (ROOM_X + ROOM_W - 10) << 8;
    if (dog.y8 < ((ROOM_Y + 10) << 8)) dog.y8 = (ROOM_Y + 10) << 8;
    if (dog.y8 > ((ROOM_Y + ROOM_H - 10) << 8)) dog.y8 = (ROOM_Y + ROOM_H - 10) << 8;
}

static void particles_update(void) {
    u8 i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0) {
            particles[i].x8 += particles[i].vx8;
            particles[i].y8 += particles[i].vy8;
            if (particles[i].type == 0) {
                particles[i].vx8 = (s16)((particles[i].vx8 * 7) >> 3);
                particles[i].vy8 = (s16)((particles[i].vy8 * 7) >> 3);
            }
            particles[i].life--;
        }
    }
}

/* Ok tuslariyla (D-Pad) en yakin esyaya / kopege gecis */
static u8 find_neighbor(u8 cur, s32 dx, s32 dy) {
    s32 cx, cy;
    entity_center(cur, &cx, &cy);
    u8 best = 255, fallback = 255, wrap = 255;
    s32 best_sc = 0x7FFFFFFF, fb_sc = 0x7FFFFFFF, wrap_sc = -0x7FFFFFFF;
    u8 i;

    for (i = 0; i < NUM_ENTITIES; i++) {
        if (i == cur) continue;
        s32 ix, iy;
        entity_center(i, &ix, &iy);
        s32 vx = ix - cx, vy = iy - cy;
        s32 proj = vx * dx + vy * dy;
        s32 perp = vx * dy - vy * dx;
        if (perp < 0) perp = -perp;

        if (proj > 2) {
            s32 sc = proj + (perp * 3);
            if (perp <= (proj * 2) && sc < best_sc) { best_sc = sc; best = i; }
            if (sc < fb_sc) { fb_sc = sc; fallback = i; }
        } else {
            s32 wsc = -proj - (perp * 2);
            if (wsc > wrap_sc) { wrap_sc = wsc; wrap = i; }
        }
    }
    if (best != 255) return best;
    if (fallback != 255) return fallback;
    if (wrap != 255) return wrap;
    return (u8)((cur + 1) % NUM_ENTITIES);
}

static void build_static_bg(void) {
    draw_target = BG_CACHE;
    fill_rect(0, 0, SCREEN_W, SCREEN_H, C_OUTER);
    fill_rect(0, 0, SCREEN_W, 13, C_HUD_BG);
    hline_fast(0, 13, SCREEN_W, C_HUD_ACC);
    fill_rect(0, 147, SCREEN_W, 13, C_HUD_BG);
    hline_fast(0, 146, SCREEN_W, C_HUD_ACC);

    /* Balkon */
    fill_rect(BALC_X, BALC_Y, BALC_W, BALC_H, C_BALC);
    {
        s32 bx, by;
        for (by = BALC_Y + 10; by < BALC_Y + BALC_H; by += 10) hline_fast(BALC_X, by, BALC_W, C_BALC_S);
        for (bx = BALC_X + 13; bx < BALC_X + BALC_W; bx += 13) vline_fast(bx, BALC_Y, BALC_H, C_BALC_S);
        fill_rect(BALC_X + BALC_W - 2, BALC_Y, 2, BALC_H, C_RAIL);
        fill_rect(BALC_X, BALC_Y, BALC_W, 2, C_RAIL);
        fill_rect(BALC_X, BALC_Y + BALC_H - 2, BALC_W, 2, C_RAIL);
    }

    /* Mint yesili ust vurgu duvari */
    fill_rect(ROOM_X - 4, ROOM_Y - 4, ROOM_W + 8, 4, C_MINT);
    hline_fast(ROOM_X - 4, ROOM_Y - 4, ROOM_W + 8, C_MINT_L);
    hline_fast(ROOM_X - 4, ROOM_Y - 1, ROOM_W + 8, C_MINT_D);

    /* Sol duvar: Pencere */
    fill_rect(ROOM_X - 4, ROOM_Y, 4, ROOM_H, C_WALL);
    fill_rect(ROOM_X - 4, 46, 4, 58, C_GLASS);
    vline_fast(ROOM_X - 2, 46, 58, C_GLASS_L);
    hline_fast(ROOM_X - 4, 74, 4, C_WHITE);
    hline_fast(ROOM_X - 4, 46, 4, C_WALL_D);
    hline_fast(ROOM_X - 4, 103, 4, C_WALL_D);

    /* Sag duvar: Balkon kapisi */
    fill_rect(ROOM_X + ROOM_W, ROOM_Y, 4, ROOM_H, C_WALL);
    fill_rect(ROOM_X + ROOM_W, 54, 4, 52, C_GLASS);
    vline_fast(ROOM_X + ROOM_W + 1, 54, 52, C_GLASS_L);
    hline_fast(ROOM_X + ROOM_W, 80, 4, C_WHITE);
    hline_fast(ROOM_X + ROOM_W, 54, 4, C_WALL_D);
    hline_fast(ROOM_X + ROOM_W, 105, 4, C_WALL_D);

    /* Alt duvar: Giris kapisi */
    fill_rect(ROOM_X - 4, ROOM_Y + ROOM_H, ROOM_W + 8, 4, C_WALL);
    fill_rect(56, ROOM_Y + ROOM_H, 18, 4, C_FLOOR_M);
    vline_fast(56, ROOM_Y + ROOM_H, 4, C_WOOD_D);
    vline_fast(74, ROOM_Y + ROOM_H, 4, C_WOOD_D);
    rect_outline(ROOM_X - 4, ROOM_Y - 4, ROOM_W + 8, ROOM_H + 8, C_WALL_D);

    /* Parke zemin (1m = 30px) */
    {
        s32 y, x;
        for (y = 0; y < ROOM_H; y++) {
            hline_fast(ROOM_X, ROOM_Y + y, ROOM_W, ((y >> 3) & 1) ? C_FLOOR_M : C_FLOOR_L);
            if ((y & 7) == 0 && y > 0) hline_fast(ROOM_X, ROOM_Y + y, ROOM_W, C_FLOOR_S);
        }
        for (y = 0; y < ROOM_H; y += 8) {
            s32 off = ((y >> 3) & 1) ? 14 : 0;
            for (x = off + 24; x < ROOM_W; x += 28) vline_fast(ROOM_X + x, ROOM_Y + y, 8, C_FLOOR_S);
        }
        for (x = 30; x < ROOM_W; x += 30) {
            put_px(ROOM_X + x, ROOM_Y, C_MINT_D);
            put_px(ROOM_X + x, ROOM_Y + ROOM_H - 1, C_WOOD_D);
        }
        for (y = 30; y < ROOM_H; y += 30) {
            put_px(ROOM_X, ROOM_Y + y, C_WOOD_D);
            put_px(ROOM_X + ROOM_W - 1, ROOM_Y + y, C_WOOD_D);
        }
    }

    draw_text(10, 72, "PNC", C_GLASS_L);
    draw_text(4, 118, "5x4M", C_MINT_L);
    draw_text(200, 30, "BLK", C_BALC);
}

static void draw_l_sofa(s32 x, s32 y, s32 w, s32 h, u8 rot) {
    s32 thick = 20, bx, by, bw, bh, ax, ay, aw, ah;
    switch (rot & 3) {
        case 0: bx = x; by = y; bw = w; bh = thick; ax = x; ay = y; aw = thick; ah = h; break;
        case 1: bx = x + w - thick; by = y; bw = thick; bh = h; ax = x; ay = y; aw = w; ah = thick; break;
        case 2: bx = x; by = y + h - thick; bw = w; bh = thick; ax = x + w - thick; ay = y; aw = thick; ah = h; break;
        default: bx = x; by = y; bw = thick; bh = h; ax = x; ay = y + h - thick; aw = w; ah = thick; break;
    }
    fill_rect(bx + 2, by + 2, bw, bh, C_SHADOW);
    fill_rect(ax + 2, ay + 2, aw, ah, C_SHADOW);
    fill_rect(bx, by, bw, bh, C_SOFA);
    fill_rect(ax, ay, aw, ah, C_SOFA);
    fill_rect(bx + 4, by + 4, bw - 8, bh - 8, C_SOFA_L);
    fill_rect(ax + 4, ay + 4, aw - 8, ah - 8, C_SOFA_L);

    if ((rot & 3) == 0) {
        fill_rect(bx, by, bw, 5, C_SOFA_D); fill_rect(ax, ay, 5, ah, C_SOFA_D);
        fill_rect(x + 2, y + h - 4, thick - 4, 4, C_SOFA_D);
        fill_rect(x + w - 4, y + 2, 4, thick - 4, C_SOFA_D);
        fill_rect(x + (w >> 1) - 2, y + 6, 7, 7, C_BERJ_L);
        fill_rect(x + 6, y + h - 14, 7, 7, C_CREAM);
    } else if ((rot & 3) == 1) {
        fill_rect(bx + bw - 5, by, 5, bh, C_SOFA_D); fill_rect(ax, ay, aw, 5, C_SOFA_D);
        fill_rect(x + w - thick + 2, y + h - 4, thick - 4, 4, C_SOFA_D);
        fill_rect(x, y + 2, 4, thick - 4, C_SOFA_D);
        fill_rect(x + w - 13, y + (h >> 1) - 2, 7, 7, C_BERJ_L);
        fill_rect(x + 8, y + 6, 7, 7, C_CREAM);
    } else if ((rot & 3) == 2) {
        fill_rect(bx, by + bh - 5, bw, 5, C_SOFA_D); fill_rect(ax + aw - 5, ay, 5, ah, C_SOFA_D);
        fill_rect(x + w - thick + 2, y, thick - 4, 4, C_SOFA_D);
        fill_rect(x, y + h - thick + 2, 4, thick - 4, C_SOFA_D);
        fill_rect(x + (w >> 1) - 5, y + h - 13, 7, 7, C_BERJ_L);
        fill_rect(x + w - 13, y + 8, 7, 7, C_CREAM);
    } else {
        fill_rect(bx, by, 5, bh, C_SOFA_D); fill_rect(ax, ay + ah - 5, aw, 5, C_SOFA_D);
        fill_rect(x + 2, y, thick - 4, 4, C_SOFA_D);
        fill_rect(x + w - 4, y + h - thick + 2, 4, thick - 4, C_SOFA_D);
        fill_rect(x + 6, y + (h >> 1) - 5, 7, 7, C_BERJ_L);
        fill_rect(x + w - 14, y + h - 13, 7, 7, C_CREAM);
    }
}

static void draw_dining(s32 x, s32 y, s32 w, s32 h, u8 rot) {
    /* Gruplanmis yemek masasi + 1 bank + 4 sandalye */
    s32 horiz = ((rot & 1) == 0);
    s32 tw = horiz ? (w - 16) : 22, th = horiz ? 22 : (h - 16);
    s32 tx = x + ((w - tw) >> 1), ty = y + ((h - th) >> 1);

    if (horiz) {
        if (rot == 0) {
            fill_rect(tx + 3, y + 1, tw - 6, 7, C_WOOD_D);
            fill_rect(tx + 4, y + 2, tw - 8, 5, C_WOOD_L);
            fill_rect(tx + 4, y + h - 8, 10, 7, C_WOOD_D);
            fill_rect(tx + 5, y + h - 7, 8, 5, C_CREAM);
            fill_rect(tx + tw - 14, y + h - 8, 10, 7, C_WOOD_D);
            fill_rect(tx + tw - 13, y + h - 7, 8, 5, C_CREAM);
        } else {
            fill_rect(tx + 3, y + h - 8, tw - 6, 7, C_WOOD_D);
            fill_rect(tx + 4, y + h - 7, tw - 8, 5, C_WOOD_L);
            fill_rect(tx + 4, y + 1, 10, 7, C_WOOD_D);
            fill_rect(tx + 5, y + 2, 8, 5, C_CREAM);
            fill_rect(tx + tw - 14, y + 1, 10, 7, C_WOOD_D);
            fill_rect(tx + tw - 13, y + 2, 8, 5, C_CREAM);
        }
        fill_rect(x + 1, ty + 6, 6, 10, C_WOOD_D);
        fill_rect(x + 2, ty + 7, 4, 8, C_CREAM);
        fill_rect(x + w - 7, ty + 6, 6, 10, C_WOOD_D);
        fill_rect(x + w - 6, ty + 7, 4, 8, C_CREAM);
    } else {
        if (rot == 1) {
            fill_rect(x + w - 8, ty + 3, 7, th - 6, C_WOOD_D);
            fill_rect(x + w - 7, ty + 4, 5, th - 8, C_WOOD_L);
            fill_rect(x + 1, ty + 4, 7, 10, C_WOOD_D);
            fill_rect(x + 2, ty + 5, 5, 8, C_CREAM);
            fill_rect(x + 1, ty + th - 14, 7, 10, C_WOOD_D);
            fill_rect(x + 2, ty + th - 13, 5, 8, C_CREAM);
        } else {
            fill_rect(x + 1, ty + 3, 7, th - 6, C_WOOD_D);
            fill_rect(x + 2, ty + 4, 5, th - 8, C_WOOD_L);
            fill_rect(x + w - 8, ty + 4, 7, 10, C_WOOD_D);
            fill_rect(x + w - 7, ty + 5, 5, 8, C_CREAM);
            fill_rect(x + w - 8, ty + th - 14, 7, 10, C_WOOD_D);
            fill_rect(x + w - 7, ty + th - 13, 5, 8, C_CREAM);
        }
        fill_rect(tx + 6, y + 1, 10, 6, C_WOOD_D);
        fill_rect(tx + 7, y + 2, 8, 4, C_CREAM);
        fill_rect(tx + 6, y + h - 7, 10, 6, C_WOOD_D);
        fill_rect(tx + 7, y + h - 6, 8, 4, C_CREAM);
    }

    fill_rect(tx + 2, ty + 2, tw, th, C_SHADOW);
    fill_rect(tx, ty, tw, th, C_WOOD_M);
    fill_rect(tx + 2, ty + 2, tw - 4, th - 4, C_WOOD_L);
    rect_outline(tx, ty, tw, th, C_WOOD_D);
    fill_rect(tx + (tw >> 1) - 3, ty + (th >> 1) - 3, 6, 6, C_MINT_L);
    put_px(tx + (tw >> 1), ty + (th >> 1), C_RED);
}

static void draw_item(u8 idx, u8 is_lifted) {
    const Item* it = &items[idx];
    s16 w, h;
    item_size(it, &w, &h);
    s32 x = it->x, y = it->y - (is_lifted ? 1 : 0);

    if (is_lifted && !it->is_floor) fill_rect(it->x + 3, it->y + 3, w, h, C_SHADOW);

    switch (idx) {
        case ITEM_LSOFA: draw_l_sofa(x, y, w, h, it->rot); break;
        case ITEM_DINING: draw_dining(x, y, w, h, it->rot); break;
        case ITEM_TV:
            fill_rect(x + 2, y + 2, w, h, C_SHADOW);
            fill_rect(x, y, w, h, C_WOOD_M); rect_outline(x, y, w, h, C_WOOD_D);
            if ((it->rot & 1) == 0) {
                fill_rect(x + 8, y + (h >> 1) - 2, w - 16, 4, C_TV);
                hline_fast(x + 10, y + (h >> 1) - 1, w - 20, C_HUD_ACC);
            } else {
                fill_rect(x + (w >> 1) - 2, y + 8, 4, h - 16, C_TV);
                vline_fast(x + (w >> 1) - 1, y + 10, h - 20, C_HUD_ACC);
            }
            break;
        case ITEM_COFFEE:
            fill_rect(x + 2, y + 2, w, h, C_SHADOW);
            fill_rect(x, y, w, h, C_WOOD_L); rect_outline(x, y, w, h, C_WOOD_D);
            fill_rect(x + 4, y + 4, w - 8, h - 8, C_WOOD_M);
            fill_rect(x + (w >> 1) - 2, y + (h >> 1) - 2, 4, 4, C_CREAM);
            break;
        case ITEM_BERJER:
            fill_rect(x + 2, y + 2, w, h, C_SHADOW);
            fill_rect(x, y, w, h, C_BERJ); fill_rect(x + 4, y + 4, w - 8, h - 8, C_BERJ_L);
            rect_outline(x, y, w, h, C_BERJ_D);
            if ((it->rot & 3) == 0) fill_rect(x, y, w, 5, C_BERJ_D);
            else if ((it->rot & 3) == 1) fill_rect(x + w - 5, y, 5, h, C_BERJ_D);
            else if ((it->rot & 3) == 2) fill_rect(x, y + h - 5, w, 5, C_BERJ_D);
            else fill_rect(x, y, 5, h, C_BERJ_D);
            break;
        case ITEM_CABINET:
            fill_rect(x + 2, y + 2, w, h, C_SHADOW);
            fill_rect(x, y, w, h, C_CAB); rect_outline(x, y, w, h, C_CAB_S);
            if ((it->rot & 1) == 0) {
                vline_fast(x + (w >> 1), y + 1, h - 2, C_CAB_S);
                put_px(x + (w >> 1) - 3, y + h - 3, C_WOOD_D);
                put_px(x + (w >> 1) + 2, y + h - 3, C_WOOD_D);
            } else {
                hline_fast(x + 1, y + (h >> 1), w - 2, C_CAB_S);
                put_px(x + 3, y + (h >> 1) - 3, C_WOOD_D);
                put_px(x + 3, y + (h >> 1) + 2, C_WOOD_D);
            }
            break;
        case ITEM_XMAS:
            fill_disc_small(x + (w >> 1) + 1, y + (h >> 1) + 1, 9, C_SHADOW);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 9, C_PINE_D);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 6, C_PINE_L);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 3, C_PINE_D);
            put_px(x + (w >> 1), y + (h >> 1), C_YELLOW);
            put_px(x + (w >> 1) - 1, y + (h >> 1), C_YELLOW);
            put_px(x + (w >> 1) + 1, y + (h >> 1), C_YELLOW);
            put_px(x + (w >> 1), y + (h >> 1) - 1, C_YELLOW);
            put_px(x + (w >> 1) - 5, y + (h >> 1) - 3, C_RED);
            put_px(x + (w >> 1) + 4, y + (h >> 1) - 2, C_RED);
            put_px(x + (w >> 1) - 3, y + (h >> 1) + 5, C_WHITE);
            put_px(x + (w >> 1) + 5, y + (h >> 1) + 3, C_YELLOW);
            put_px(x + (w >> 1) - 6, y + (h >> 1) + 2, C_YELLOW);
            break;
        case ITEM_BOOKSHELF:
            fill_rect(x + 1, y + 1, w, h, C_SHADOW);
            fill_rect(x, y, w, h, C_WOOD_D); fill_rect(x + 1, y + 1, w - 2, h - 2, C_WOOD_M);
            if ((it->rot & 1) == 0) {
                fill_rect(x + 2, y + 2, 7, 4, C_BOOK_B); fill_rect(x + 2, y + 7, 7, 4, C_RED);
                fill_rect(x + 2, y + 12, 7, 4, C_BOOK_G); fill_rect(x + 2, y + 17, 7, 3, C_BERJ_L);
            } else {
                fill_rect(x + 2, y + 2, 4, 7, C_BOOK_B); fill_rect(x + 7, y + 2, 4, 7, C_RED);
                fill_rect(x + 12, y + 2, 4, 7, C_BOOK_G); fill_rect(x + 17, y + 2, 3, 7, C_BERJ_L);
            }
            break;
        case ITEM_SHELF1:
        case ITEM_SHELF2:
            fill_rect(x + 1, y + 1, w, h, C_SHADOW);
            fill_rect(x, y, w, h, C_WOOD_L); rect_outline(x, y, w, h, C_WOOD_D);
            if ((it->rot & 1) == 0) {
                fill_rect(x + 3, y + 2, 4, 3, C_POT);
                fill_rect(x + 11, y + 2, 5, 3, C_BOOK_B);
                fill_rect(x + 18, y + 2, 3, 3, C_PINE_L);
            } else {
                fill_rect(x + 2, y + 3, 3, 4, C_POT);
                fill_rect(x + 2, y + 11, 3, 5, C_BOOK_B);
                fill_rect(x + 2, y + 18, 3, 3, C_PINE_L);
            }
            break;
        case ITEM_RUG: {
            s32 px, py;
            fill_rect(x, y, w, h, C_RUG);
            rect_outline(x + 2, y + 2, w - 4, h - 4, C_RUG_BDR);
            rect_outline(x + 5, y + 5, w - 10, h - 10, C_RUG_PAT);
            for (py = y + 10; py < y + h - 10; py += 10) {
                for (px = x + 10; px < x + w - 10; px += 12) {
                    fill_rect(px, py, 4, 2, C_RUG_PAT);
                    put_px(px + 1, py - 1, C_RUG_BDR);
                    put_px(px + 1, py + 2, C_RUG_BDR);
                }
            }
            break;
        }
        case ITEM_POUF:
            fill_disc_small(x + (w >> 1) + 1, y + (h >> 1) + 1, 6, C_SHADOW);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 6, C_RUG_PAT);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 3, C_CREAM);
            break;
        case ITEM_LAMP:
            fill_disc_small(x + (w >> 1) + 1, y + (h >> 1) + 1, 5, C_SHADOW);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 5, C_WOOD_D);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 4, C_LAMP);
            put_px(x + (w >> 1), y + (h >> 1), C_WHITE);
            break;
        case ITEM_PLANT:
            fill_disc_small(x + (w >> 1) + 1, y + (h >> 1) + 1, 6, C_SHADOW);
            fill_disc_small(x + (w >> 1), y + (h >> 1), 5, C_POT);
            fill_disc_small(x + (w >> 1) - 2, y + (h >> 1) - 2, 3, C_PINE_L);
            fill_disc_small(x + (w >> 1) + 2, y + (h >> 1) - 1, 3, C_PINE_D);
            fill_disc_small(x + (w >> 1), y + (h >> 1) + 2, 3, C_PINE_L);
            break;
        default: break;
    }
}

static void draw_dog(void) {
    s32 cx = dog.x8 >> 8, cy = dog.y8 >> 8, d = dog.dir;
    s32 step = (dog.state == DOG_WALK || dog.state == DOG_ESCAPE) ? ((dog.anim >> 2) & 1) : 0;
    s32 tail_y = ((dog.tail_phase >> 1) & 1) ? -3 : 0;
    s32 leg_off = step ? 2 : -1;
    s32 tx = cx - d * 6, hx = cx + d * 4;

    fill_rect(cx - 6, cy + 4, 12, 3, C_SHADOW);
    fill_rect(cx - 4 + leg_off, cy + 2, 2, 4, C_DOG_BLK);
    fill_rect(cx + 2 - leg_off, cy + 2, 2, 4, C_WHITE);
    fill_rect(cx - 5, cy - 2, 10, 5, C_DOG_BLK);
    fill_rect(cx - 2, cy - 1, 4, 3, C_WHITE);
    fill_rect(tx, cy - 3 + tail_y, 2, 3, C_DOG_BLK);
    put_px(tx, cy - 4 + tail_y, C_WHITE);
    fill_rect(hx - 3, cy - 6, 7, 5, C_DOG_BLK);
    fill_rect(hx + (d > 0 ? 1 : -3), cy - 3, 3, 2, C_WHITE);
    put_px(hx + (d > 0 ? 2 : -2), cy - 5, C_WHITE);
    hline_fast(hx - 2, cy - 1, 5, C_PINK);
    fill_rect(hx + (d > 0 ? -3 : 2), cy - 7, 2, 3, C_DOG_BLK);
}

static void draw_heart(s32 cx, s32 cy) {
    put_px(cx - 1, cy - 1, C_RED); put_px(cx + 1, cy - 1, C_RED);
    hline_fast(cx - 2, cy, 5, C_RED);
    hline_fast(cx - 1, cy + 1, 3, C_RED);
    put_px(cx, cy + 2, C_RED);
}

static void draw_particles(void) {
    u8 i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0) {
            s32 px = particles[i].x8 >> 8, py = particles[i].y8 >> 8;
            if (particles[i].type == 0) {
                fill_disc_small(px, py, (particles[i].life > 10) ? 2 : 1,
                                (particles[i].life > 8) ? C_DUST_L : C_DUST_M);
            } else draw_heart(px, py);
        }
    }
}

static void draw_selection_brackets(void) {
    s32 x, y, w, h;
    if (sel_idx == ENTITY_DOG) {
        x = (dog.x8 >> 8) - 9; y = (dog.y8 >> 8) - 9; w = 18; h = 17;
    } else {
        s16 iw, ih;
        item_size(&items[sel_idx], &iw, &ih);
        x = items[sel_idx].x - 2; y = items[sel_idx].y - 2 - (mode_grab ? 1 : 0);
        w = iw + 4; h = ih + 4;
    }

    u8 blink = (u8)((frame_count >> 3) & 1);
    u8 col = mode_grab ? (blink ? C_ORANGE : C_WHITE) : (blink ? C_YELLOW : C_ORANGE);
    s32 len = 4;

    hline_fast(x, y, len, col);             vline_fast(x, y, len, col);
    hline_fast(x + w - len, y, len, col);   vline_fast(x + w - 1, y, len, col);
    hline_fast(x, y + h - 1, len, col);     vline_fast(x, y + h - len, len, col);
    hline_fast(x + w - len, y + h - 1, len, col); vline_fast(x + w - 1, y + h - len, len, col);
    if (mode_grab) rect_outline(x + 1, y + 1, w - 2, h - 2, C_ORANGE);
}

static void draw_hud(void) {
    if (reset_confirm_timer > 0) {
        fill_rect(0, 0, SCREEN_W, 13, C_RED);
        draw_text(10, 3, "SIFIRLA? START:EVET", C_WHITE);
    } else if (sel_idx == ENTITY_DOG) {
        draw_text(4, 3, "KÖPEK", C_YELLOW);
        draw_text(158, 3, "15/15", C_CREAM);
        draw_text(196, 3, "SEÇİM", C_MINT_L);
    } else {
        const Item* it = &items[sel_idx];
        draw_text(4, 3, it->name, mode_grab ? C_ORANGE : C_WHITE);
        draw_int2(158, 3, sel_idx + 1, C_CREAM);
        draw_text(168, 3, "/15", C_CREAM);
        if (mode_grab) {
            fill_rect(192, 2, 44, 9, C_ORANGE);
            draw_text(196, 3, "TAŞI", C_BLACK);
        } else {
            draw_text(196, 3, "SEÇİM", C_MINT_L);
        }
    }

    if (sel_idx < NUM_FURNITURE) {
        const Item* it = &items[sel_idx];
        u8 cw = (it->rot & 1) ? it->cm_h : it->cm_w;
        u8 ch = (it->rot & 1) ? it->cm_w : it->cm_h;
        draw_int3(4, 24, cw * 10, C_CREAM);
        draw_text(4, 34, "x", C_MINT_L);
        draw_int3(11, 34, ch * 10, C_CREAM);
        draw_text(4, 44, "CM", C_MINT_L);
    }

    if (mode_grab) {
        draw_text(4, 150, "OK:TAŞI  L/R:DÖN  A:KOY  B:İPTAL", C_WHITE);
    } else if (sel_idx == ENTITY_DOG) {
        draw_text(4, 150, "OK:GEÇ  A:SEV!  SEL:EŞYA", C_YELLOW);
    } else {
        draw_text(4, 150, "OK:GEÇ  A:AL  L/R:SIRA  SEL:KÖPEK", C_CREAM);
    }
}

static void handle_input(void) {
    prev_keys = cur_keys;
    cur_keys = (u16)(~REG_KEYINPUT & 0x03FFu);
    u16 pressed = (u16)(cur_keys & ~prev_keys);

    if (reset_confirm_timer > 0) reset_confirm_timer--;
    if (pressed & KEY_START) {
        if (reset_confirm_timer > 0) { reset_room(); sfx_drop(); }
        else { reset_confirm_timer = 150; sfx_tick(); }
        return;
    }

    if (mode_grab) {
        Item* it = &items[sel_idx];
        s32 step = 1, mx = 0, my = 0;

        if (cur_keys & KEY_DPAD) {
            dpad_hold_frames++;
            if (pressed & KEY_DPAD)         step = 1;
            else if (dpad_hold_frames > 22) step = 3;
            else if (dpad_hold_frames > 6)  step = 2;
            else                            step = 0;
        } else dpad_hold_frames = 0;

        if (cur_keys & KEY_LEFT)  mx = -step;
        if (cur_keys & KEY_RIGHT) mx =  step;
        if (cur_keys & KEY_UP)    my = -step;
        if (cur_keys & KEY_DOWN)  my =  step;

        if (mx != 0 || my != 0) {
            it->x = (s16)(it->x + mx); it->y = (s16)(it->y + my);
            item_clamp(it);
            s32 cx, cy; entity_center(sel_idx, &cx, &cy);
            trigger_dog_escape(cx, cy);
        }

        if (pressed & (KEY_R | KEY_L)) {
            it->rot = (u8)((it->rot + ((pressed & KEY_R) ? 1 : 3)) & 3);
            item_clamp(it); sfx_tick();
            s32 cx, cy; entity_center(sel_idx, &cx, &cy);
            trigger_dog_escape(cx, cy);
        }

        if (pressed & KEY_A) { mode_grab = 0; dpad_hold_frames = 0; sfx_drop(); }
        if (pressed & KEY_B) {
            it->x = grab_ox; it->y = grab_oy; it->rot = grab_orot;
            mode_grab = 0; dpad_hold_frames = 0; sfx_tick();
        }
        return;
    }

    if (cur_keys & KEY_DPAD) dpad_hold_frames++;
    else dpad_hold_frames = 0;

    if ((pressed & KEY_DPAD) || (dpad_hold_frames >= 14 && ((dpad_hold_frames - 14) % 8 == 0))) {
        s32 dx = 0, dy = 0;
        if (cur_keys & KEY_RIGHT)     dx =  1;
        else if (cur_keys & KEY_LEFT) dx = -1;
        if (cur_keys & KEY_DOWN)      dy =  1;
        else if (cur_keys & KEY_UP)   dy = -1;

        if (dx != 0 || dy != 0) {
            sel_idx = find_neighbor(sel_idx, dx, dy);
            if (sel_idx < NUM_FURNITURE) last_furn_idx = sel_idx;
            sfx_tick();
        }
    }

    if (pressed & KEY_R) {
        sel_idx = (u8)((sel_idx + 1) % NUM_ENTITIES);
        if (sel_idx < NUM_FURNITURE) last_furn_idx = sel_idx;
        sfx_tick();
    }
    if (pressed & KEY_L) {
        sel_idx = (u8)((sel_idx + NUM_ENTITIES - 1) % NUM_ENTITIES);
        if (sel_idx < NUM_FURNITURE) last_furn_idx = sel_idx;
        sfx_tick();
    }
    if (pressed & KEY_SELECT) {
        if (sel_idx == ENTITY_DOG) sel_idx = last_furn_idx;
        else { last_furn_idx = sel_idx; sel_idx = ENTITY_DOG; }
        sfx_tick();
    }
    if (pressed & KEY_A) {
        if (sel_idx == ENTITY_DOG) {
            trigger_dog_happy();
        } else {
            grab_ox = items[sel_idx].x; grab_oy = items[sel_idx].y;
            grab_orot = items[sel_idx].rot;
            mode_grab = 1; dpad_hold_frames = 0; sfx_grab();
            s32 cx, cy; entity_center(sel_idx, &cx, &cy);
            trigger_dog_escape(cx, cy);
        }
    }
}

static void render_frame(void) {
    dma3_copy32(FB_BUF, BG_CACHE, SCREEN_BYTES);
    draw_target = FB_BUF;

    u8 i;
    for (i = 0; i < NUM_FURNITURE; i++) {
        if (items[i].is_floor && !(mode_grab && i == sel_idx)) draw_item(i, 0);
    }
    for (i = 0; i < NUM_FURNITURE; i++) {
        if (!items[i].is_floor && !(mode_grab && i == sel_idx)) draw_item(i, 0);
    }

    draw_particles();
    draw_dog();

    if (mode_grab && sel_idx < NUM_FURNITURE) draw_item(sel_idx, 1);

    for (i = 0; i < MAX_PARTICLES; i++) {
        if (particles[i].life > 0 && particles[i].type == 1) {
            draw_heart(particles[i].x8 >> 8, particles[i].y8 >> 8);
        }
    }

    draw_selection_brackets();
    draw_hud();
}

static void init_video(void) {
    u16 i;
    for (i = 0; i < C_COUNT; i++) BG_PALETTE[i] = palette_data[i];
    REG_DISPCNT = DCNT_MODE4 | DCNT_BG2;
    build_static_bg();
}

int main(void) {
    init_video();
    sound_init();
    reset_room();

    while (1) {
        handle_input();
        dog_update();
        particles_update();
        sfx_update();
        render_frame();

        u32* back_buf = (REG_DISPCNT & DCNT_PAGE) ? VRAM_PAGE0 : VRAM_PAGE1;
        dma3_copy32(back_buf, FB_BUF, SCREEN_BYTES);
        vsync();
        REG_DISPCNT ^= DCNT_PAGE;
        frame_count++;
    }
    return 0;
}
