/*
 * EVIMIZ - GBA Salon Duzenleme Oyunu (Mode 4, 240x160, 256 Renk)
 * Tamamen bagimsiz (yalnizca stdint.h), sifir harici varlik gerektirir.
 * devkitARM (-specs=gba.specs) ile tek komutla evimiz.gba olarak derlenir.
 */

#include <stdint.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;

/* ================= DONANIM KAYITLARI (GBA) ================= */
#ifndef HOST_TEST
#define REG_DISPCNT    (*(volatile u16*)0x04000000)
#define REG_VCOUNT     (*(volatile u16*)0x04000006)
#define REG_KEYINPUT   (*(volatile u16*)0x04000130)

#define REG_SOUND1CNT_L (*(volatile u16*)0x04000060)
#define REG_SOUND1CNT_H (*(volatile u16*)0x04000062)
#define REG_SOUND1CNT_X (*(volatile u16*)0x04000064)
#define REG_SOUNDCNT_L  (*(volatile u16*)0x04000080)
#define REG_SOUNDCNT_H  (*(volatile u16*)0x04000082)
#define REG_SOUNDCNT_X  (*(volatile u16*)0x04000084)

#define PAL_BG          ((volatile u16*)0x05000000)
#define VRAM_PAGE0      ((volatile u16*)0x06000000)
#define VRAM_PAGE1      ((volatile u16*)0x0600A000)
#else
static u16 host_pal[256];
static u16 host_vram0[240 * 160 / 2];
static u16 host_vram1[240 * 160 / 2];
static u16 host_dispcnt = 0x0404;
static u16 host_keyinput = 0x03FF;
#define REG_DISPCNT     host_dispcnt
#define REG_KEYINPUT    host_keyinput
#define PAL_BG          host_pal
#define VRAM_PAGE0      host_vram0
#define VRAM_PAGE1      host_vram1
#endif

#define SCR_W 240
#define SCR_H 160

/* Tus maskeleri */
#define BTN_A      0x0001
#define BTN_B      0x0002
#define BTN_SELECT 0x0004
#define BTN_START  0x0008
#define BTN_RIGHT  0x0010
#define BTN_LEFT   0x0020
#define BTN_UP     0x0040
#define BTN_DOWN   0x0080
#define BTN_R      0x0100
#define BTN_L      0x0200

/* BGR555 renk makrosu (0..255 -> 0..31) */
#define RGB8(r, g, b) ((u16)(((r) >> 3) | (((g) >> 3) << 5) | (((b) >> 3) << 10)))

/* ================= RENK PALETI INDEKSLERI ================= */
enum {
    C_BG_DARK = 0,
    C_PANEL_BG,
    C_PANEL_ALT,
    C_PANEL_BORDER,
    C_PANEL_HI,
    C_WHITE,
    C_TEXT_SOFT,
    C_TEXT_DIM,
    C_GOLD,
    C_GOLD_DARK,
    C_ACCENT_MINT,
    C_HEART_RED,
    C_HEART_DARK,
    C_HEART_PINK,
    C_WARN_AMBER,

    /* Duvar, zemin, perde */
    C_WALL_LIGHT,
    C_WALL_MID,
    C_WALL_SHADE,
    C_WALL_EDGE,
    C_WALL_BEAM,
    C_FLOOR_1,
    C_FLOOR_2,
    C_FLOOR_3,
    C_FLOOR_LINE,
    C_CURTAIN_NAVY,
    C_CURTAIN_NAVY_D,
    C_CURTAIN_NAVY_L,
    C_TULLE_W,
    C_TULLE_S,
    C_GLASS_BLUE,
    C_DOOR_W,
    C_DOOR_GLASS,
    C_DOOR_EDGE,
    C_DOOR_HANDLE,

    /* Hali */
    C_RUG_CREAM,
    C_RUG_CREAM_D,
    C_RUG_TERRA,
    C_RUG_TERRA_D,
    C_RUG_BORDER,

    /* L-Koltuk */
    C_SOFA_LIGHT,
    C_SOFA_MID,
    C_SOFA_DARK,
    C_SOFA_SEAM,
    C_WALNUT,
    C_WALNUT_D,
    C_WALNUT_L,
    C_BLANKET_G,
    C_BLANKET_D,
    C_PILLOW_W,
    C_BLACK,
    C_EGG_YOLK,
    C_PILLOW_RUST,
    C_PILLOW_TEAL,
    C_PUMPKIN,
    C_PUMPKIN_D,
    C_PUMPKIN_STEM,

    /* Yemek takimi */
    C_OAK_L,
    C_OAK_M,
    C_OAK_D,
    C_RUNNER_W,
    C_RUNNER_RED,
    C_RUNNER_OLIVE,
    C_RUNNER_GOLD,
    C_LAPTOP_G,
    C_LAPTOP_D,
    C_BOWL_SILVER,
    C_BOOK_BLUE,
    C_FRUIT_OR,
    C_FRUIT_GR,
    C_CUSHION_CREAM,

    /* Yesil cizgili berjer */
    C_CHAIR_FRAME,
    C_CHAIR_FRAME_D,
    C_STRIPE_GREEN,
    C_STRIPE_GREEN_D,
    C_STRIPE_WHITE,

    /* TV unitesi & Beyaz dolap */
    C_CAB_W,
    C_CAB_S,
    C_CAB_LINE,
    C_TV_SCR,
    C_TV_GLOSS,
    C_LAMP_OLIVE,
    C_LAMP_OLIVE_D,
    C_VASE_RED,
    C_CANDLE_GLOW,
    C_BLUE_LAMP,
    C_BLUE_LAMP_L,
    C_THERMOS_GREEN,
    C_FRAME_BLK,

    /* Raflar & Plak konsolu */
    C_PLANE_SILV,
    C_FOOTBALL_B,
    C_CLOCK_FACE,
    C_HOUSE_YEL,
    C_VINYL_BG,
    C_VINYL_PINK,
    C_PEACH_VASE,

    /* Bitkiler & Yilbasi agaci */
    C_LEAF_1,
    C_LEAF_2,
    C_LEAF_3,
    C_LEAF_PALE,
    C_TREE_1,
    C_TREE_2,
    C_TREE_3,
    C_POT_TERR,
    C_ORN_RED,
    C_ORN_GOLD,
    C_ORN_BLUE,
    C_ORN_WHITE,

    /* Petek & Golge & Kopek */
    C_RAD_W,
    C_RAD_LINE,
    C_SHADOW,
    C_DOG_W,
    C_DOG_CREAM,
    C_DOG_BLK,
    C_DOG_NOSE,
    C_DUST,

    /* Secim imleci */
    C_SEL_GOLD,
    C_SEL_WHITE,
    C_PAL_COUNT
};

static void init_palette(void) {
    u16 p[C_PAL_COUNT] = {
        [C_BG_DARK]        = RGB8(18, 22, 32),
        [C_PANEL_BG]       = RGB8(26, 32, 46),
        [C_PANEL_ALT]      = RGB8(34, 42, 60),
        [C_PANEL_BORDER]   = RGB8(72, 86, 114),
        [C_PANEL_HI]       = RGB8(116, 136, 170),
        [C_WHITE]          = RGB8(248, 248, 244),
        [C_TEXT_SOFT]      = RGB8(212, 220, 232),
        [C_TEXT_DIM]       = RGB8(146, 160, 184),
        [C_GOLD]           = RGB8(248, 204, 82),
        [C_GOLD_DARK]      = RGB8(186, 136, 32),
        [C_ACCENT_MINT]    = RGB8(112, 206, 168),
        [C_HEART_RED]      = RGB8(236, 56, 72),
        [C_HEART_DARK]     = RGB8(168, 24, 40),
        [C_HEART_PINK]     = RGB8(255, 168, 178),
        [C_WARN_AMBER]     = RGB8(248, 164, 56),

        [C_WALL_LIGHT]     = RGB8(238, 226, 162),
        [C_WALL_MID]       = RGB8(224, 210, 144),
        [C_WALL_SHADE]     = RGB8(194, 178, 118),
        [C_WALL_EDGE]      = RGB8(142, 128, 86),
        [C_WALL_BEAM]      = RGB8(248, 238, 188),
        [C_FLOOR_1]        = RGB8(204, 166, 118),
        [C_FLOOR_2]        = RGB8(192, 152, 106),
        [C_FLOOR_3]        = RGB8(180, 140, 96),
        [C_FLOOR_LINE]     = RGB8(160, 120, 78),
        [C_CURTAIN_NAVY]   = RGB8(26, 38, 78),
        [C_CURTAIN_NAVY_D] = RGB8(16, 24, 52),
        [C_CURTAIN_NAVY_L] = RGB8(46, 62, 108),
        [C_TULLE_W]        = RGB8(238, 242, 246),
        [C_TULLE_S]        = RGB8(204, 212, 224),
        [C_GLASS_BLUE]     = RGB8(152, 180, 204),
        [C_DOOR_W]         = RGB8(242, 240, 232),
        [C_DOOR_GLASS]     = RGB8(210, 218, 214),
        [C_DOOR_EDGE]      = RGB8(164, 160, 146),
        [C_DOOR_HANDLE]    = RGB8(120, 124, 130),

        [C_RUG_CREAM]      = RGB8(224, 198, 168),
        [C_RUG_CREAM_D]    = RGB8(206, 178, 148),
        [C_RUG_TERRA]      = RGB8(176, 92, 72),
        [C_RUG_TERRA_D]    = RGB8(146, 68, 52),
        [C_RUG_BORDER]     = RGB8(136, 66, 52),

        [C_SOFA_LIGHT]     = RGB8(142, 172, 164),
        [C_SOFA_MID]       = RGB8(116, 146, 138),
        [C_SOFA_DARK]      = RGB8(84, 112, 106),
        [C_SOFA_SEAM]      = RGB8(66, 90, 86),
        [C_WALNUT]         = RGB8(148, 86, 44),
        [C_WALNUT_D]       = RGB8(98, 54, 26),
        [C_WALNUT_L]       = RGB8(184, 114, 62),
        [C_BLANKET_G]      = RGB8(178, 180, 176),
        [C_BLANKET_D]      = RGB8(138, 142, 140),
        [C_PILLOW_W]       = RGB8(232, 228, 218),
        [C_BLACK]          = RGB8(24, 24, 28),
        [C_EGG_YOLK]       = RGB8(248, 196, 36),
        [C_PILLOW_RUST]    = RGB8(204, 116, 86),
        [C_PILLOW_TEAL]    = RGB8(86, 146, 150),
        [C_PUMPKIN]        = RGB8(238, 122, 34),
        [C_PUMPKIN_D]      = RGB8(186, 82, 18),
        [C_PUMPKIN_STEM]   = RGB8(88, 108, 48),

        [C_OAK_L]          = RGB8(214, 172, 122),
        [C_OAK_M]          = RGB8(192, 146, 96),
        [C_OAK_D]          = RGB8(142, 98, 56),
        [C_RUNNER_W]       = RGB8(244, 238, 224),
        [C_RUNNER_RED]     = RGB8(188, 48, 52),
        [C_RUNNER_OLIVE]   = RGB8(96, 122, 58),
        [C_RUNNER_GOLD]    = RGB8(216, 172, 62),
        [C_LAPTOP_G]       = RGB8(136, 142, 150),
        [C_LAPTOP_D]       = RGB8(84, 88, 96),
        [C_BOWL_SILVER]    = RGB8(202, 210, 216),
        [C_BOOK_BLUE]      = RGB8(52, 88, 168),
        [C_FRUIT_OR]       = RGB8(238, 134, 42),
        [C_FRUIT_GR]       = RGB8(120, 172, 62),
        [C_CUSHION_CREAM]  = RGB8(232, 224, 206),

        [C_CHAIR_FRAME]    = RGB8(62, 154, 92),
        [C_CHAIR_FRAME_D]  = RGB8(38, 104, 60),
        [C_STRIPE_GREEN]   = RGB8(88, 170, 100),
        [C_STRIPE_GREEN_D] = RGB8(62, 132, 74),
        [C_STRIPE_WHITE]   = RGB8(242, 240, 228),

        [C_CAB_W]          = RGB8(236, 234, 226),
        [C_CAB_S]          = RGB8(200, 198, 190),
        [C_CAB_LINE]       = RGB8(148, 146, 138),
        [C_TV_SCR]         = RGB8(28, 30, 38),
        [C_TV_GLOSS]       = RGB8(62, 68, 84),
        [C_LAMP_OLIVE]     = RGB8(84, 96, 56),
        [C_LAMP_OLIVE_D]   = RGB8(56, 66, 36),
        [C_VASE_RED]       = RGB8(216, 48, 62),
        [C_CANDLE_GLOW]    = RGB8(255, 228, 142),
        [C_BLUE_LAMP]      = RGB8(42, 84, 178),
        [C_BLUE_LAMP_L]    = RGB8(168, 212, 255),
        [C_THERMOS_GREEN]  = RGB8(38, 128, 74),
        [C_FRAME_BLK]      = RGB8(36, 36, 42),

        [C_PLANE_SILV]     = RGB8(206, 212, 220),
        [C_FOOTBALL_B]     = RGB8(38, 82, 186),
        [C_CLOCK_FACE]     = RGB8(244, 240, 224),
        [C_HOUSE_YEL]      = RGB8(242, 198, 68),
        [C_VINYL_BG]       = RGB8(34, 166, 148),
        [C_VINYL_PINK]     = RGB8(232, 132, 154),
        [C_PEACH_VASE]     = RGB8(224, 152, 122),

        [C_LEAF_1]         = RGB8(48, 108, 52),
        [C_LEAF_2]         = RGB8(72, 142, 72),
        [C_LEAF_3]         = RGB8(32, 78, 36),
        [C_LEAF_PALE]      = RGB8(184, 206, 136),
        [C_TREE_1]         = RGB8(24, 72, 42),
        [C_TREE_2]         = RGB8(38, 104, 58),
        [C_TREE_3]         = RGB8(16, 48, 28),
        [C_POT_TERR]       = RGB8(168, 92, 54),
        [C_ORN_RED]        = RGB8(230, 46, 54),
        [C_ORN_GOLD]       = RGB8(252, 208, 68),
        [C_ORN_BLUE]       = RGB8(74, 164, 244),
        [C_ORN_WHITE]      = RGB8(255, 248, 222),

        [C_RAD_W]          = RGB8(240, 242, 242),
        [C_RAD_LINE]       = RGB8(184, 190, 196),
        [C_SHADOW]         = RGB8(118, 94, 66),
        [C_DOG_W]          = RGB8(246, 244, 238),
        [C_DOG_CREAM]      = RGB8(222, 214, 202),
        [C_DOG_BLK]        = RGB8(30, 32, 38),
        [C_DOG_NOSE]       = RGB8(20, 20, 22),
        [C_DUST]           = RGB8(236, 222, 196),

        [C_SEL_GOLD]       = RGB8(255, 218, 72),
        [C_SEL_WHITE]      = RGB8(255, 255, 255)
    };
    for (int i = 0; i < C_PAL_COUNT; i++) {
        PAL_BG[i] = p[i];
    }
    for (int i = C_PAL_COUNT; i < 256; i++) {
        PAL_BG[i] = 0;
    }
}

/* ================= HIZLI CIZIM YARDIMCILARI (MODE 4) ================= */
/* GBA VRAM 8-bit yazmayi desteklemez; tum yazmalar volatile u16 ile yapilir! */
static volatile u16* fb = VRAM_PAGE1;

static void flip_buffer(void) {
#ifndef HOST_TEST
    while (REG_VCOUNT >= 160) {}
    while (REG_VCOUNT < 160) {}
#endif
    REG_DISPCNT ^= 0x0010;
    if (REG_DISPCNT & 0x0010) {
        fb = VRAM_PAGE0;
    } else {
        fb = VRAM_PAGE1;
    }
}

static inline void px(int x, int y, u8 c) {
    if ((unsigned)x >= SCR_W || (unsigned)y >= SCR_H) return;
    int idx = (y * SCR_W + x) >> 1;
    u16 pair = fb[idx];
    if (x & 1) fb[idx] = (u16)((pair & 0x00FF) | ((u16)c << 8));
    else       fb[idx] = (u16)((pair & 0xFF00) | c);
}

static void hline(int x, int y, int w, u8 c) {
    if ((unsigned)y >= SCR_H || w <= 0) return;
    int x2 = x + w;
    if (x < 0) x = 0;
    if (x2 > SCR_W) x2 = SCR_W;
    if (x >= x2) return;

    int row = y * (SCR_W >> 1);
    if (x & 1) {
        int idx = row + (x >> 1);
        fb[idx] = (u16)((fb[idx] & 0x00FF) | ((u16)c << 8));
        x++;
    }
    if (x < x2 && (x2 & 1)) {
        x2--;
        int idx = row + (x2 >> 1);
        fb[idx] = (u16)((fb[idx] & 0xFF00) | c);
    }
    if (x < x2) {
        u16 cc = (u16)(c | ((u16)c << 8));
        int i1 = row + (x >> 1);
        int i2 = row + (x2 >> 1);
        for (int i = i1; i < i2; i++) fb[i] = cc;
    }
}

static void vline(int x, int y, int h, u8 c) {
    if ((unsigned)x >= SCR_W || h <= 0) return;
    int y2 = y + h;
    if (y < 0) y = 0;
    if (y2 > SCR_H) y2 = SCR_H;
    int shift = (x & 1) ? 8 : 0;
    u16 mask = (x & 1) ? 0x00FF : 0xFF00;
    u16 val = (u16)(c << shift);
    int col = x >> 1;
    for (int j = y; j < y2; j++) {
        int idx = j * (SCR_W >> 1) + col;
        fb[idx] = (u16)((fb[idx] & mask) | val);
    }
}

static void rect_fill(int x, int y, int w, int h, u8 c) {
    if (w <= 0 || h <= 0) return;
    int y2 = y + h;
    if (y < 0) y = 0;
    if (y2 > SCR_H) y2 = SCR_H;
    for (int j = y; j < y2; j++) hline(x, j, w, c);
}

static void rect_stroke(int x, int y, int w, int h, u8 c) {
    hline(x, y, w, c);
    hline(x, y + h - 1, w, c);
    vline(x, y, h, c);
    vline(x + w - 1, y, h, c);
}

static void clear_screen(u8 c) {
    u16 cc = (u16)(c | ((u16)c << 8));
    for (int i = 0; i < (SCR_W * SCR_H) / 2; i++) fb[i] = cc;
}

/* ================= YARDIMCI MATEMATIK ================= */
static s32 iabs(s32 v) { return v < 0 ? -v : v; }

static u32 rng_state = 0x13579BDFu;
static u32 rng_next(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state;
}
static int rng_range(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (int)((rng_next() >> 12) % (u32)(hi - lo + 1));
}

/* integer karekok */
static int isqrt(int n) {
    if (n <= 0) return 0;
    int r = 0, b = 1 << 14;
    while (b > n) b >>= 2;
    while (b != 0) {
        if (n >= r + b) { n -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}

/* ================= SES (GBA PSG CH1) ================= */
static int sfx_timer = 0;
static int sfx_step = 0;
static int sfx_kind = 0; /* 1=sevme, 2=basla */

static void sound_init(void) {
#ifndef HOST_TEST
    REG_SOUNDCNT_X = 0x0080;
    REG_SOUNDCNT_L = 0x1177;
    REG_SOUNDCNT_H = 0x0002;
#endif
}

static void play_hz(int hz, int vol, int len, int env_step) {
#ifndef HOST_TEST
    if (hz < 64) hz = 64;
    int reg = 2048 - (131072 / hz);
    if (reg < 0) reg = 0;
    if (reg > 2047) reg = 2047;
    REG_SOUND1CNT_L = 0x0000;
    REG_SOUND1CNT_H = (u16)(((vol & 15) << 12) | ((env_step & 7) << 8) | (2 << 6) | (len & 63));
    REG_SOUND1CNT_X = (u16)(0xC000 | reg);
#else
    (void)hz; (void)vol; (void)len; (void)env_step;
#endif
}

static void sfx_pick(void)   { play_hz(480, 7, 48, 2); }
static void sfx_drop(void)   { play_hz(330, 7, 46, 2); }
static void sfx_rotate(void) { play_hz(620, 6, 52, 1); }
static void sfx_reset(void)  { play_hz(290, 7, 40, 2); }
static void sfx_pet(void)    { sfx_kind = 1; sfx_step = 0; sfx_timer = 0; }
static void sfx_start(void)  { sfx_kind = 2; sfx_step = 0; sfx_timer = 0; }

static void sfx_update(void) {
    if (!sfx_kind) return;
    if (sfx_timer > 0) { sfx_timer--; return; }
    if (sfx_kind == 1) {
        static const int notes[3] = { 587, 740, 988 };
        play_hz(notes[sfx_step], 8, 44, 2);
        sfx_step++;
        sfx_timer = 5;
        if (sfx_step >= 3) sfx_kind = 0;
    } else if (sfx_kind == 2) {
        static const int notes[3] = { 440, 554, 659 };
        play_hz(notes[sfx_step], 8, 46, 2);
        sfx_step++;
        sfx_timer = 5;
        if (sfx_step >= 3) sfx_kind = 0;
    }
}

/* ================= KESKIN TURKCE BITMAP FONT (8 SATIR, ORANTILI) ================= */
/* row 0: ust nokta/sapka (İ,Ö,Ü,Ğ), row 1: bosluk, row 2..6: harf govdesi, row 7: alt cengel (Ç,Ş) */
typedef struct {
    u16 code;
    u8  w;
    u8  rows[8];
} GlyphPx;

static const GlyphPx FONT_DATA[] = {
    { ' ', 3, { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 } },
    { '!', 2, { 0x00,0x00,0x02,0x02,0x02,0x00,0x02,0x00 } },
    { ':', 2, { 0x00,0x00,0x00,0x02,0x00,0x02,0x00,0x00 } },
    { '/', 4, { 0x00,0x00,0x01,0x02,0x02,0x04,0x08,0x00 } },
    { '-', 3, { 0x00,0x00,0x00,0x00,0x07,0x00,0x00,0x00 } },
    { '.', 2, { 0x00,0x00,0x00,0x00,0x00,0x00,0x02,0x00 } },
    { ',', 2, { 0x00,0x00,0x00,0x00,0x00,0x02,0x02,0x04 } },
    { '(', 3, { 0x00,0x00,0x02,0x04,0x04,0x04,0x02,0x00 } },
    { ')', 3, { 0x00,0x00,0x04,0x02,0x02,0x02,0x04,0x00 } },
    { '+', 3, { 0x00,0x00,0x00,0x02,0x07,0x02,0x00,0x00 } },
    { '0', 4, { 0x00,0x00,0x06,0x09,0x09,0x09,0x06,0x00 } },
    { '1', 3, { 0x00,0x00,0x02,0x06,0x02,0x02,0x07,0x00 } },
    { '2', 4, { 0x00,0x00,0x0E,0x01,0x06,0x08,0x0F,0x00 } },
    { '3', 4, { 0x00,0x00,0x0E,0x01,0x06,0x01,0x0E,0x00 } },
    { '4', 4, { 0x00,0x00,0x09,0x09,0x0F,0x01,0x01,0x00 } },
    { '5', 4, { 0x00,0x00,0x0F,0x08,0x0E,0x01,0x0E,0x00 } },
    { '6', 4, { 0x00,0x00,0x06,0x08,0x0E,0x09,0x06,0x00 } },
    { '7', 4, { 0x00,0x00,0x0F,0x01,0x02,0x04,0x04,0x00 } },
    { '8', 4, { 0x00,0x00,0x06,0x09,0x06,0x09,0x06,0x00 } },
    { '9', 4, { 0x00,0x00,0x06,0x09,0x07,0x01,0x06,0x00 } },
    { 'A', 4, { 0x00,0x00,0x06,0x09,0x0F,0x09,0x09,0x00 } },
    { 'B', 4, { 0x00,0x00,0x0E,0x09,0x0E,0x09,0x0E,0x00 } },
    { 'C', 4, { 0x00,0x00,0x07,0x08,0x08,0x08,0x07,0x00 } },
    { 'D', 4, { 0x00,0x00,0x0E,0x09,0x09,0x09,0x0E,0x00 } },
    { 'E', 4, { 0x00,0x00,0x0F,0x08,0x0E,0x08,0x0F,0x00 } },
    { 'F', 4, { 0x00,0x00,0x0F,0x08,0x0E,0x08,0x08,0x00 } },
    { 'G', 4, { 0x00,0x00,0x07,0x08,0x0B,0x09,0x07,0x00 } },
    { 'H', 4, { 0x00,0x00,0x09,0x09,0x0F,0x09,0x09,0x00 } },
    { 'I', 3, { 0x00,0x00,0x07,0x02,0x02,0x02,0x07,0x00 } },
    { 'J', 4, { 0x00,0x00,0x01,0x01,0x01,0x09,0x06,0x00 } },
    { 'K', 4, { 0x00,0x00,0x09,0x0A,0x0C,0x0A,0x09,0x00 } },
    { 'L', 4, { 0x00,0x00,0x08,0x08,0x08,0x08,0x0F,0x00 } },
    { 'M', 5, { 0x00,0x00,0x11,0x1B,0x15,0x11,0x11,0x00 } },
    { 'N', 4, { 0x00,0x00,0x09,0x0D,0x0B,0x09,0x09,0x00 } },
    { 'O', 4, { 0x00,0x00,0x06,0x09,0x09,0x09,0x06,0x00 } },
    { 'P', 4, { 0x00,0x00,0x0E,0x09,0x0E,0x08,0x08,0x00 } },
    { 'R', 4, { 0x00,0x00,0x0E,0x09,0x0E,0x0A,0x09,0x00 } },
    { 'S', 4, { 0x00,0x00,0x07,0x08,0x06,0x01,0x0E,0x00 } },
    { 'T', 3, { 0x00,0x00,0x07,0x02,0x02,0x02,0x02,0x00 } },
    { 'U', 4, { 0x00,0x00,0x09,0x09,0x09,0x09,0x06,0x00 } },
    { 'V', 4, { 0x00,0x00,0x09,0x09,0x09,0x06,0x06,0x00 } },
    { 'W', 5, { 0x00,0x00,0x11,0x11,0x15,0x1B,0x11,0x00 } },
    { 'X', 4, { 0x00,0x00,0x09,0x06,0x06,0x06,0x09,0x00 } },
    { 'Y', 3, { 0x00,0x00,0x05,0x05,0x02,0x02,0x02,0x00 } },
    { 'Z', 4, { 0x00,0x00,0x0F,0x01,0x06,0x08,0x0F,0x00 } },
    /* Turkce karakterler */
    { 0x00C7, 4, { 0x00,0x00,0x07,0x08,0x08,0x08,0x07,0x02 } }, /* Ç */
    { 0x011E, 4, { 0x06,0x00,0x07,0x08,0x0B,0x09,0x07,0x00 } }, /* Ğ */
    { 0x0130, 3, { 0x02,0x00,0x07,0x02,0x02,0x02,0x07,0x00 } }, /* İ */
    { 0x00D6, 4, { 0x0A,0x00,0x06,0x09,0x09,0x09,0x06,0x00 } }, /* Ö */
    { 0x015E, 4, { 0x00,0x00,0x07,0x08,0x06,0x01,0x0E,0x04 } }, /* Ş */
    { 0x00DC, 4, { 0x0A,0x00,0x09,0x09,0x09,0x09,0x06,0x00 } }, /* Ü */
    { 0x0131, 3, { 0x00,0x00,0x07,0x02,0x02,0x02,0x07,0x00 } }, /* ı -> I */
    { 0x00D7, 3, { 0x00,0x00,0x00,0x05,0x02,0x05,0x00,0x00 } }, /* × */
    { 0x00B0, 3, { 0x00,0x02,0x05,0x02,0x00,0x00,0x00,0x00 } }, /* ° */
    { 0x2665, 5, { 0x00,0x00,0x0A,0x1F,0x1F,0x0E,0x04,0x00 } }, /* ♥ */
    { 0x25BA, 4, { 0x00,0x00,0x08,0x0C,0x0E,0x0C,0x08,0x00 } }, /* ► */
};
#define FONT_COUNT (int)(sizeof(FONT_DATA) / sizeof(FONT_DATA[0]))

static const GlyphPx* find_glyph(u16 code) {
    if (code >= 'a' && code <= 'z') code = (u16)(code - 32);
    if (code == 0x00E7) code = 0x00C7;
    if (code == 0x011F) code = 0x011E;
    if (code == 0x00F6) code = 0x00D6;
    if (code == 0x015F) code = 0x015E;
    if (code == 0x00FC) code = 0x00DC;
    for (int i = 0; i < FONT_COUNT; i++) {
        if (FONT_DATA[i].code == code) return &FONT_DATA[i];
    }
    return &FONT_DATA[0];
}

static u16 utf8_next(const char** s) {
    const u8* p = (const u8*)(*s);
    if (*p == 0) return 0;
    if (*p < 0x80) { (*s)++; return *p; }
    if ((*p & 0xE0) == 0xC0 && p[1]) {
        u16 c = (u16)(((*p & 0x1F) << 6) | (p[1] & 0x3F));
        (*s) += 2;
        return c;
    }
    if ((*p & 0xF0) == 0xE0 && p[1] && p[2]) {
        u16 c = (u16)(((*p & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F));
        (*s) += 3;
        return c;
    }
    (*s)++;
    return '?';
}

static int text_width(const char* s, int scale) {
    int total = 0;
    const char* p = s;
    u16 code;
    while ((code = utf8_next(&p)) != 0) {
        const GlyphPx* g = find_glyph(code);
        total += (g->w + 1) * scale;
    }
    return total > 0 ? total - scale : 0;
}

static void draw_text(int x, int y, const char* s, u8 color, int scale) {
    int cx = x;
    const char* p = s;
    u16 code;
    while ((code = utf8_next(&p)) != 0) {
        const GlyphPx* g = find_glyph(code);
        u8 topbit = (u8)(1u << (g->w - 1));
        for (int r = 0; r < 8; r++) {
            u8 row = g->rows[r];
            for (int c = 0; c < g->w; c++) {
                if (row & (topbit >> c)) {
                    if (scale == 1) px(cx + c, y + r, color);
                    else rect_fill(cx + c * scale, y + r * scale, scale, scale, color);
                }
            }
        }
        cx += (g->w + 1) * scale;
    }
}

static void draw_text_center(int cx, int y, const char* s, u8 color, int scale) {
    draw_text(cx - text_width(s, scale) / 2, y, s, color, scale);
}

static void int_to_str(int v, char* out) {
    char tmp[12];
    int n = 0, neg = 0;
    if (v == 0) { out[0] = '0'; out[1] = 0; return; }
    if (v < 0) { neg = 1; v = -v; }
    while (v > 0 && n < 10) { tmp[n++] = (char)('0' + (v % 10)); v /= 10; }
    int k = 0;
    if (neg) out[k++] = '-';
    while (n > 0) out[k++] = tmp[--n];
    out[k] = 0;
}

/* ================= SALON OLCEGI (4m x 5m = 104 x 130 px, 26 px/m) ================= */
#define ROOM_X 62
#define ROOM_Y 14
#define ROOM_W 104
#define ROOM_H 130
#define PX_PER_M 26

/* ================= ESYA TANIMLARI ================= */
enum {
    IT_RUG = 0,
    IT_SOFA,
    IT_TABLE_SET,
    IT_TV_UNIT,
    IT_CABINET,
    IT_RAD_NW,
    IT_RAD_E,
    IT_VINYL,
    IT_MONSTERA,
    IT_XMAS_TREE,
    IT_PLANT_SMALL,
    IT_GREEN_CHAIR,
    IT_SHELF_PLANE,
    IT_SHELF_ENTRY,
    ITEM_COUNT
};

typedef struct {
    const char* line1;
    const char* line2;
    s16 x, y;         /* Oda ici sol-ust koordinat (px) */
    s16 w, h;         /* rot=0 iken boyut (px) */
    s16 def_x, def_y;
    u8  def_rot;
    u8  rot;          /* 0,1,2,3 (0,90,180,270 deg) */
    u8  layer;        /* 0=hali, 1=mobilya, 2=raf/ust */
} Item;

static Item items[ITEM_COUNT];

static void item_reset_all(void) {
    /* { line1, line2, x, y, w, h, def_x, def_y, def_rot, rot, layer } */
    static const Item INIT[ITEM_COUNT] = {
        [IT_RUG]         = { "TERRACOTTA", "HALI",          18, 44, 44, 64, 18, 44, 0, 0, 0 },
        [IT_SOFA]        = { "L-KÖŞE",     "KOLTUK",        26,  2, 76, 52, 26,  2, 0, 0, 1 },
        [IT_TABLE_SET]   = { "YEMEK",      "TAKIMI",        50, 74, 36, 48, 50, 74, 0, 0, 1 },
        [IT_TV_UNIT]     = { "TV",         "ÜNİTESİ",        0, 48, 13, 38,  0, 48, 0, 0, 1 },
        [IT_CABINET]     = { "BEYAZ",      "DOLAP",          0, 21, 13, 24,  0, 21, 0, 0, 1 },
        [IT_RAD_NW]      = { "PETEK",      "(KUZEY)",        0,  2,  6, 16,  0,  2, 0, 0, 1 },
        [IT_RAD_E]       = { "PETEK",      "(DOĞU)",        98, 75,  6, 12, 98, 75, 0, 0, 1 },
        [IT_VINYL]       = { "PLAK",       "KONSOLU",       94, 89, 10, 26, 94, 89, 0, 0, 1 },
        [IT_MONSTERA]    = { "MONSTERA",   "BİTKİSİ",       88,116, 15, 14, 88,116, 0, 0, 1 },
        [IT_XMAS_TREE]   = { "YILBAŞI",    "AĞACI",         84, 55, 18, 18, 84, 55, 0, 0, 1 },
        [IT_PLANT_SMALL] = { "SAKSI",      "BİTKİ",         73, 56, 10, 10, 73, 56, 0, 0, 1 },
        [IT_GREEN_CHAIR] = { "YEŞİL",      "BERJER",        11, 92, 20, 20, 11, 92, 0, 0, 1 },
        [IT_SHELF_PLANE] = { "UÇAK",       "RAFI",           0, 24,  8, 18,  0, 24, 0, 0, 2 },
        [IT_SHELF_ENTRY] = { "GİRİŞ",      "RAFI",           0, 90,  8, 18,  0, 90, 0, 0, 2 }
    };
    for (int i = 0; i < ITEM_COUNT; i++) items[i] = INIT[i];
}

static void item_cur_size(const Item* it, int* out_w, int* out_h) {
    if (it->rot & 1) { *out_w = it->h; *out_h = it->w; }
    else             { *out_w = it->w; *out_h = it->h; }
}

static void item_clamp(Item* it) {
    int cw, ch;
    item_cur_size(it, &cw, &ch);
    if (it->x < 0) it->x = 0;
    if (it->y < 0) it->y = 0;
    if (it->x + cw > ROOM_W) it->x = (s16)(ROOM_W - cw);
    if (it->y + ch > ROOM_H) it->y = (s16)(ROOM_H - ch);
}

/* Lokal esya pikselini rotasyona gore ekran koordinatina cevirir */
static void rot_pt(const Item* it, int lx, int ly, int* ox, int* oy) {
    int rx = lx, ry = ly;
    switch (it->rot & 3) {
        case 1: rx = it->h - 1 - ly; ry = lx; break;
        case 2: rx = it->w - 1 - lx; ry = it->h - 1 - ly; break;
        case 3: rx = ly; ry = it->w - 1 - lx; break;
        default: break;
    }
    *ox = ROOM_X + it->x + rx;
    *oy = ROOM_Y + it->y + ry;
}

static void it_px(const Item* it, int lx, int ly, u8 c) {
    int ox, oy;
    rot_pt(it, lx, ly, &ox, &oy);
    px(ox, oy, c);
}

static void it_rect(const Item* it, int lx, int ly, int lw, int lh, u8 c) {
    int x0, y0, x1, y1;
    rot_pt(it, lx, ly, &x0, &y0);
    rot_pt(it, lx + lw - 1, ly + lh - 1, &x1, &y1);
    int rx = x0 < x1 ? x0 : x1;
    int ry = y0 < y1 ? y0 : y1;
    int rw = iabs(x1 - x0) + 1;
    int rh = iabs(y1 - y0) + 1;
    rect_fill(rx, ry, rw, rh, c);
}

static void it_stroke(const Item* it, int lx, int ly, int lw, int lh, u8 c) {
    int x0, y0, x1, y1;
    rot_pt(it, lx, ly, &x0, &y0);
    rot_pt(it, lx + lw - 1, ly + lh - 1, &x1, &y1);
    int rx = x0 < x1 ? x0 : x1;
    int ry = y0 < y1 ? y0 : y1;
    int rw = iabs(x1 - x0) + 1;
    int rh = iabs(y1 - y0) + 1;
    rect_stroke(rx, ry, rw, rh, c);
}

/* L-koltuk icin iki dikdortgenli hassas secim testi */
static int hit_item(int id, int rx, int ry) {
    const Item* it = &items[id];
    int cw, ch;
    item_cur_size(it, &cw, &ch);
    int dx = rx - it->x;
    int dy = ry - it->y;
    if (dx < 0 || dy < 0 || dx >= cw || dy >= ch) return 0;

    if (id == IT_SOFA) {
        /* Ters rotasyonla lokal koordinat */
        int lx = dx, ly = dy;
        switch (it->rot & 3) {
            case 1: lx = dy; ly = it->h - 1 - dx; break;
            case 2: lx = it->w - 1 - dx; ly = it->h - 1 - dy; break;
            case 3: lx = it->w - 1 - dy; ly = dx; break;
            default: break;
        }
        /* Kuzey kol (76x20) veya Dogu kol (22x52) */
        return (ly < 20) || (lx >= it->w - 22);
    }
    return 1;
}

static int find_top_item(int rx, int ry) {
    for (int layer = 2; layer >= 0; layer--) {
        for (int i = ITEM_COUNT - 1; i >= 0; i--) {
            if (items[i].layer == layer && hit_item(i, rx, ry)) return i;
        }
    }
    return -1;
}

/* ================= ESYA CIZIMLERI ================= */
static u32 frame_tick = 0;

static void draw_rug(const Item* it) {
    /* Terracotta ve krem geometrik desenli hali */
    it_rect(it, 0, 0, it->w, it->h, C_RUG_CREAM);
    it_stroke(it, 0, 0, it->w, it->h, C_RUG_BORDER);
    for (int y = 2; y < it->h - 2; y++) {
        for (int x = 2; x < it->w - 2; x++) {
            int band = ((y / 14) + (x / 15)) & 1;
            int diag = band ? ((x + y) % 6) : ((x - y + 60) % 6);
            if (y % 14 == 0 || x % 15 == 0) {
                if ((x + y) % 5 < 3) it_px(it, x, y, C_RUG_CREAM_D);
            } else if (diag < 3) {
                it_px(it, x, y, ((x ^ y) & 7) == 0 ? C_RUG_TERRA_D : C_RUG_TERRA);
            }
        }
    }
}

static void draw_sofa(const Item* it) {
    /* L-Kose Koltuk: Kuzey kol 76x20, Dogu kol 22x52 (ic bosluk acik!) */
    /* Golge */
    it_rect(it, 1, 20, 53, 2, C_SHADOW);
    it_rect(it, 52, 20, 2, 32, C_SHADOW);
    it_rect(it, 54, 51, 22, 1, C_SHADOW);

    /* Ceviz ahsap alt cerceve */
    it_rect(it, 0, 0, 76, 20, C_WALNUT_D);
    it_rect(it, 54, 0, 22, 52, C_WALNUT_D);

    /* Koltuk sirtlik (pencere tarafina donuk) */
    it_rect(it, 1, 1, 74, 5, C_SOFA_DARK);
    it_rect(it, 69, 1, 6, 50, C_SOFA_DARK);

    /* Oturma minderleri (Kuzey kol) */
    it_rect(it, 4, 6, 65, 13, C_SOFA_MID);
    it_rect(it, 5, 7, 63, 4, C_SOFA_LIGHT);
    it_rect(it, 21, 6, 1, 13, C_SOFA_SEAM);
    it_rect(it, 39, 6, 1, 13, C_SOFA_SEAM);
    it_rect(it, 54, 6, 1, 13, C_SOFA_SEAM);
    it_rect(it, 4, 14, 65, 1, C_SOFA_SEAM);

    /* Oturma minderleri (Dogu kol) */
    it_rect(it, 55, 6, 14, 42, C_SOFA_MID);
    it_rect(it, 56, 7, 4, 40, C_SOFA_LIGHT);
    it_rect(it, 55, 20, 14, 1, C_SOFA_SEAM);
    it_rect(it, 55, 34, 14, 1, C_SOFA_SEAM);
    it_rect(it, 62, 6, 1, 42, C_SOFA_SEAM);

    /* Ceviz kolcak uclari (fotograftaki kavisli detay!) */
    it_rect(it, 0, 5, 4, 15, C_WALNUT);
    it_rect(it, 1, 6, 2, 13, C_WALNUT_L);
    it_rect(it, 54, 47, 22, 4, C_WALNUT);
    it_rect(it, 55, 48, 20, 2, C_WALNUT_L);

    /* Sol ucta katli gri battaniye + krem yastik */
    it_rect(it, 5, 10, 9, 7, C_BLANKET_G);
    it_rect(it, 5, 12, 9, 1, C_BLANKET_D);
    it_rect(it, 5, 15, 9, 1, C_BLANKET_D);
    it_rect(it, 7, 4, 8, 5, C_PILLOW_W);

    /* Kosede sahanda yumurta siyah yastik */
    it_rect(it, 46, 6, 9, 8, C_BLACK);
    it_rect(it, 48, 8, 5, 4, C_WHITE);
    it_rect(it, 50, 9, 2, 2, C_EGG_YOLK);

    /* Kosede siyah-beyaz cizgili yastik */
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            it_px(it, 58 + x, 6 + y, ((x + y) & 2) ? C_WHITE : C_BLACK);
        }
    }

    /* Dogu kolda desenli yastik */
    it_rect(it, 59, 26, 8, 8, C_PILLOW_RUST);
    it_rect(it, 61, 28, 4, 4, C_PILLOW_TEAL);
    it_px(it, 62, 29, C_RUNNER_W);
    it_px(it, 65, 31, C_EGG_YOLK);

    /* Dogu kol ucunda turuncu balkabagi yastik! */
    it_rect(it, 57, 39, 7, 5, C_PUMPKIN);
    it_rect(it, 58, 38, 5, 7, C_PUMPKIN);
    it_rect(it, 59, 39, 1, 5, C_PUMPKIN_D);
    it_rect(it, 62, 39, 1, 5, C_PUMPKIN_D);
    it_px(it, 60, 41, C_PUMPKIN_STEM);
    it_px(it, 60, 42, C_PUMPKIN_STEM);
}

static void draw_chair_part(const Item* it, int x, int y, int w, int h, int back_side) {
    /* back_side: 0=ust(N), 1=alt(S), 2=sag(E) */
    it_rect(it, x, y, w, h, C_OAK_D);
    it_rect(it, x + 1, y + 1, w - 2, h - 2, C_CUSHION_CREAM);
    if (back_side == 0) it_rect(it, x, y, w, 2, C_WALNUT);
    else if (back_side == 1) it_rect(it, x, y + h - 2, w, 2, C_WALNUT);
    else if (back_side == 2) it_rect(it, x + w - 2, y, 2, h, C_WALNUT);
}

static void draw_table_set(const Item* it) {
    /* 36x48: 1 MASA (20x32) + 1 ADET 2 KISILIK BANK (Bati) + 4 SANDALYE (2 Dogu, 1 K, 1 G) */
    /* Golge */
    it_rect(it, 9, 9, 20, 32, C_SHADOW);

    /* 1 ADET 2 KISILIK AHSAP BANK (Bati uzun kenar, iki minderli!) */
    it_rect(it, 0, 10, 6, 28, C_OAK_D);
    it_rect(it, 1, 11, 4, 26, C_OAK_M);
    it_rect(it, 1, 12, 4, 11, C_CUSHION_CREAM);
    it_rect(it, 1, 25, 4, 11, C_CUSHION_CREAM);
    it_rect(it, 2, 12, 1, 11, C_WHITE);
    it_rect(it, 2, 25, 1, 11, C_WHITE);

    /* 4 ADET SANDALYE */
    draw_chair_part(it, 13,  0, 10, 7, 0); /* Kuzey kisa kenar */
    draw_chair_part(it, 13, 41, 10, 7, 1); /* Guney kisa kenar */
    draw_chair_part(it, 29, 11,  7, 10, 2); /* Dogu uzun kenar #1 */
    draw_chair_part(it, 29, 27,  7, 10, 2); /* Dogu uzun kenar #2 */

    /* ANA YEMEK MASASI */
    it_rect(it, 8, 8, 20, 32, C_OAK_D);
    it_rect(it, 9, 9, 18, 30, C_OAK_M);
    it_rect(it, 10, 10, 16, 28, C_OAK_L);

    /* Nakisli beyaz runner (ortadan uzunlamasina) */
    it_rect(it, 14, 9, 8, 30, C_RUNNER_W);
    for (int y = 10; y < 38; y += 3) {
        it_px(it, 14, y, C_RUNNER_RED);
        it_px(it, 21, y, C_RUNNER_RED);
    }
    /* Cicek motifleri */
    it_px(it, 17, 13, C_RUNNER_RED); it_px(it, 18, 13, C_RUNNER_GOLD);
    it_px(it, 17, 14, C_RUNNER_OLIVE); it_px(it, 18, 14, C_RUNNER_OLIVE);
    it_px(it, 17, 33, C_RUNNER_RED); it_px(it, 18, 33, C_RUNNER_GOLD);
    it_px(it, 17, 32, C_RUNNER_OLIVE); it_px(it, 18, 32, C_RUNNER_OLIVE);

    /* Gumus meyve kasesi */
    it_rect(it, 15, 19, 6, 6, C_BOWL_SILVER);
    it_px(it, 16, 20, C_FRUIT_OR);
    it_px(it, 18, 21, C_FRUIT_GR);
    it_px(it, 19, 22, C_FRUIT_OR);

    /* Gri laptop (Guney kenarda) */
    it_rect(it, 13, 28, 10, 7, C_LAPTOP_D);
    it_rect(it, 14, 29, 8, 5, C_LAPTOP_G);

    /* Mavi kitap & siyah telefon */
    it_rect(it, 10, 16, 4, 6, C_BOOK_BLUE);
    it_px(it, 11, 18, C_RUNNER_RED);
    it_rect(it, 10, 31, 2, 5, C_BLACK);
}

static void draw_tv_unit(const Item* it) {
    /* 13x38: mese ust + beyaz alt + siyah TV + zeytin abajur + kirmizi obje + 3 mum */
    it_rect(it, 13, 2, 1, 36, C_SHADOW);
    it_rect(it, 0, 0, 13, 38, C_CAB_S);
    it_rect(it, 0, 0, 12, 37, C_OAK_M);
    it_rect(it, 1, 1, 10, 35, C_OAK_L);

    /* Buyuk duz ekran TV */
    it_rect(it, 2, 2, 4, 23, C_BLACK);
    it_rect(it, 3, 4, 1, 19, C_TV_SCR);
    it_px(it, 3, 8, C_TV_GLOSS);
    it_px(it, 3, 9, C_TV_GLOSS);
    /* Ayak */
    it_rect(it, 6, 6, 2, 1, C_BLACK);
    it_rect(it, 6, 20, 2, 1, C_BLACK);

    /* Zeytin yesili pileli abajur */
    it_rect(it, 3, 26, 7, 7, C_LAMP_OLIVE_D);
    it_rect(it, 4, 27, 5, 5, C_LAMP_OLIVE);
    it_px(it, 6, 29, C_CANDLE_GLOW);

    /* Kirmizi kum saati vazo */
    it_rect(it, 8, 33, 3, 3, C_VASE_RED);
    /* 3 kucuk tea-light mum */
    it_px(it, 9, 25, C_CANDLE_GLOW);
    it_px(it, 10, 29, C_CANDLE_GLOW);
    it_px(it, 7, 35, C_CANDLE_GLOW);
}

static void draw_cabinet(const Item* it) {
    /* 13x24: yuksek beyaz dolap + mavi mantar lamba + yesil termos + cizim cerceve + kurdele cicegi */
    it_rect(it, 13, 2, 1, 22, C_SHADOW);
    it_rect(it, 0, 0, 13, 24, C_CAB_LINE);
    it_rect(it, 0, 1, 12, 22, C_CAB_W);
    it_rect(it, 1, 12, 10, 1, C_CAB_LINE);

    /* Kurdele cicegi (Kuzey kenar) */
    it_rect(it, 2, 2, 8, 6, C_LEAF_2);
    it_px(it, 3, 3, C_LEAF_1); it_px(it, 7, 2, C_LEAF_PALE);
    it_px(it, 5, 6, C_LEAF_1); it_px(it, 8, 5, C_LEAF_2);

    /* Siyah-beyaz portre cercevesi */
    it_rect(it, 2, 9, 5, 7, C_FRAME_BLK);
    it_rect(it, 3, 10, 3, 5, C_WHITE);
    it_px(it, 4, 11, C_FRAME_BLK);
    it_px(it, 4, 13, C_FRAME_BLK);

    /* Mavi mantar lamba + parlama */
    it_rect(it, 4, 16, 6, 5, C_BLUE_LAMP);
    it_rect(it, 5, 17, 4, 3, C_BLUE_LAMP_L);

    /* Yesil termos */
    it_rect(it, 1, 19, 3, 3, C_THERMOS_GREEN);
}

static void draw_rad(const Item* it) {
    it_rect(it, 0, 0, it->w, it->h, C_RAD_LINE);
    it_rect(it, 1, 1, it->w - 2, it->h - 2, C_RAD_W);
    for (int y = 2; y < it->h - 1; y += 2) {
        it_rect(it, 1, y, it->w - 2, 1, C_RAD_LINE);
    }
}

static void draw_vinyl(const Item* it) {
    /* 10x26: asma ahsap plak konsolu */
    it_rect(it, 0, 0, 10, 26, C_OAK_D);
    it_rect(it, 1, 1, 8, 24, C_OAK_M);
    /* Cerceveli turkuaz plak + pembe gobek */
    it_rect(it, 2, 6, 6, 10, C_BLACK);
    it_rect(it, 3, 7, 4, 8, C_VINYL_BG);
    it_rect(it, 4, 10, 2, 2, C_BLACK);
    it_px(it, 4, 10, C_VINYL_PINK);
    /* Kucuk krem lamba */
    it_rect(it, 3, 19, 4, 4, C_CANDLE_GLOW);
    it_rect(it, 2, 2, 4, 3, C_FRAME_BLK);
}

static void draw_monstera(const Item* it) {
    /* 15x14: buyuk yirtik yaprakli monstera */
    it_rect(it, 4, 4, 7, 6, C_POT_TERR);
    static const s8 lx[6] = { 0, 5, 9, 1, 7, 4 };
    static const s8 ly[6] = { 2, 0, 2, 7, 8, 5 };
    for (int k = 0; k < 6; k++) {
        it_rect(it, lx[k], ly[k], 6, 5, (k & 1) ? C_LEAF_2 : C_LEAF_1);
        it_px(it, lx[k] + 2, ly[k] + 2, C_LEAF_3);
        if ((k & 1) == 0) it_px(it, lx[k] + 4, ly[k] + 1, C_FLOOR_2);
    }
}

static void draw_plant_small(const Item* it) {
    it_rect(it, 3, 3, 4, 4, C_POT_TERR);
    it_rect(it, 1, 1, 8, 8, C_LEAF_1);
    it_px(it, 2, 2, C_LEAF_PALE); it_px(it, 6, 2, C_LEAF_2);
    it_px(it, 3, 6, C_LEAF_PALE); it_px(it, 7, 6, C_LEAF_2);
    it_px(it, 4, 4, C_LEAF_PALE);
}

static void draw_xmas_tree(const Item* it) {
    /* 18x18: koyu cam yesili yilbasi agaci + yanip sonen susler */
    for (int y = 0; y < 18; y++) {
        for (int x = 0; x < 18; x++) {
            int dx = x - 8;
            int dy = y - 8;
            int d2 = dx * dx + dy * dy;
            if (d2 <= 74) {
                u8 c = (d2 > 46) ? C_TREE_3 : (((x + y) & 1) ? C_TREE_1 : C_TREE_2);
                it_px(it, x, y, c);
            }
        }
    }
    /* Sus toplari ve isiklar */
    static const u8 ox[9] = { 4, 12, 6, 11, 3, 13, 8, 5, 11 };
    static const u8 oy[9] = { 4,  5, 9,  8, 11, 11, 14, 13, 14 };
    int phase = (int)((frame_tick >> 4) & 3);
    for (int k = 0; k < 9; k++) {
        u8 c = C_ORN_RED;
        if ((k + phase) % 4 == 1) c = C_ORN_GOLD;
        else if ((k + phase) % 4 == 2) c = C_ORN_WHITE;
        else if ((k + phase) % 4 == 3) c = C_ORN_BLUE;
        it_px(it, ox[k], oy[k], c);
    }
    /* Tepe yildizi */
    it_rect(it, 8, 7, 2, 2, C_ORN_GOLD);
    it_px(it, 8, 6, C_ORN_WHITE);
}

static void draw_green_chair(const Item* it) {
    /* 20x20: yesil boru iskelet + yesil-beyaz cizgili berjer */
    it_rect(it, 2, 19, 18, 1, C_SHADOW);
    /* Dis yesil metal boru cerceve */
    it_rect(it, 0, 0, 20, 20, C_CHAIR_FRAME_D);
    it_rect(it, 1, 1, 18, 18, C_CHAIR_FRAME);

    /* Cizgili oturma ve sirtlik minderi */
    for (int y = 2; y < 18; y++) {
        for (int x = 3; x < 17; x++) {
            int stripe = ((x + y) / 3) & 1;
            u8 c = stripe ? C_STRIPE_GREEN : C_STRIPE_WHITE;
            if (x <= 5 && stripe) c = C_STRIPE_GREEN_D;
            it_px(it, x, y, c);
        }
    }
    /* Oturma/sirtlik katlama cizgisi */
    it_rect(it, 8, 2, 1, 16, C_CHAIR_FRAME_D);
}

static void draw_shelf_plane(const Item* it) {
    /* 8x18: beyaz duvar rafi + 2 maket ucak + sari ev */
    it_rect(it, 0, 0, 8, 18, C_CAB_LINE);
    it_rect(it, 0, 1, 7, 16, C_WHITE);
    /* Maket ucak 1 */
    it_rect(it, 3, 2, 2, 6, C_PLANE_SILV);
    it_rect(it, 1, 4, 6, 1, C_PLANE_SILV);
    /* Sari minik ev */
    it_rect(it, 2, 9, 4, 4, C_HOUSE_YEL);
    it_px(it, 3, 10, C_BLACK);
    /* Kitaplar */
    it_rect(it, 1, 14, 5, 2, C_VASE_RED);
}

static void draw_shelf_entry(const Item* it) {
    /* 8x18: mavi Amerikan futbolu + fil + saat + sarkan pothos */
    it_rect(it, 0, 0, 8, 18, C_CAB_LINE);
    it_rect(it, 0, 1, 7, 16, C_WHITE);
    /* Mavi Amerikan futbolu topu */
    it_rect(it, 2, 2, 4, 5, C_FOOTBALL_B);
    it_px(it, 3, 4, C_WHITE);
    /* Siyah fil biblo */
    it_rect(it, 2, 8, 3, 3, C_BLACK);
    /* Beyaz saat */
    it_rect(it, 2, 12, 3, 3, C_CLOCK_FACE);
    it_px(it, 3, 13, C_BLACK);
    /* Seftali vazo + sarkan yesil yaprak */
    it_px(it, 5, 14, C_PEACH_VASE);
    it_px(it, 6, 15, C_LEAF_2);
    it_px(it, 7, 16, C_LEAF_1);
}

static void draw_item(int id) {
    const Item* it = &items[id];
    switch (id) {
        case IT_RUG:         draw_rug(it); break;
        case IT_SOFA:        draw_sofa(it); break;
        case IT_TABLE_SET:   draw_table_set(it); break;
        case IT_TV_UNIT:     draw_tv_unit(it); break;
        case IT_CABINET:     draw_cabinet(it); break;
        case IT_RAD_NW:
        case IT_RAD_E:       draw_rad(it); break;
        case IT_VINYL:       draw_vinyl(it); break;
        case IT_MONSTERA:    draw_monstera(it); break;
        case IT_XMAS_TREE:   draw_xmas_tree(it); break;
        case IT_PLANT_SMALL: draw_plant_small(it); break;
        case IT_GREEN_CHAIR: draw_green_chair(it); break;
        case IT_SHELF_PLANE: draw_shelf_plane(it); break;
        case IT_SHELF_ENTRY: draw_shelf_entry(it); break;
        default: break;
    }
}

/* ================= SALON ARKA PLANI (DUVAR, PENCERE, PERDE, PARKE, KAPI) ================= */
static void draw_room_shell(void) {
    /* Dis duvar cercevesi */
    rect_fill(ROOM_X - 6, ROOM_Y - 7, ROOM_W + 12, ROOM_H + 14, C_WALL_EDGE);
    rect_fill(ROOM_X - 5, ROOM_Y - 6, ROOM_W + 10, ROOM_H + 12, C_WALL_LIGHT);

    /* Bati duvarinda gizli led/kiris isik bandi */
    rect_fill(ROOM_X - 5, ROOM_Y - 1, 2, ROOM_H + 2, C_WALL_BEAM);
    rect_fill(ROOM_X - 3, ROOM_Y - 1, 1, ROOM_H + 2, C_WALL_SHADE);

    /* KUZEY PENCERE: lacivert fon perde + beyaz tul + lacivert fon perde */
    rect_fill(ROOM_X + 8,  ROOM_Y - 6, 14, 6, C_CURTAIN_NAVY);
    rect_fill(ROOM_X + 10, ROOM_Y - 6,  3, 6, C_CURTAIN_NAVY_L);
    rect_fill(ROOM_X + 17, ROOM_Y - 6,  2, 6, C_CURTAIN_NAVY_D);

    rect_fill(ROOM_X + 22, ROOM_Y - 6, 56, 6, C_TULLE_W);
    for (int x = ROOM_X + 24; x < ROOM_X + 78; x += 4) vline(x, ROOM_Y - 6, 6, C_TULLE_S);
    hline(ROOM_X + 22, ROOM_Y - 1, 56, C_GLASS_BLUE);

    rect_fill(ROOM_X + 78, ROOM_Y - 6, 16, 6, C_CURTAIN_NAVY);
    rect_fill(ROOM_X + 81, ROOM_Y - 6,  3, 6, C_CURTAIN_NAVY_L);
    rect_fill(ROOM_X + 89, ROOM_Y - 6,  2, 6, C_CURTAIN_NAVY_D);

    /* KD Kose kolonu */
    rect_fill(ROOM_X + ROOM_W - 6, ROOM_Y - 6, 11, 11, C_WALL_MID);
    rect_stroke(ROOM_X + ROOM_W - 6, ROOM_Y - 6, 11, 11, C_WALL_EDGE);

    /* DOGU PENCERE: lacivert fon + tul + lacivert fon */
    rect_fill(ROOM_X + ROOM_W, ROOM_Y + 6, 5, 14, C_CURTAIN_NAVY);
    rect_fill(ROOM_X + ROOM_W, ROOM_Y + 20, 5, 34, C_TULLE_W);
    for (int y = ROOM_Y + 22; y < ROOM_Y + 54; y += 4) hline(ROOM_X + ROOM_W, y, 5, C_TULLE_S);
    vline(ROOM_X + ROOM_W, ROOM_Y + 20, 34, C_GLASS_BLUE);
    rect_fill(ROOM_X + ROOM_W, ROOM_Y + 54, 5, 14, C_CURTAIN_NAVY);

    /* Guney duvar: Beyaz 4 camli oda kapisi (iceride acik izi!) */
    rect_fill(ROOM_X + 26, ROOM_Y + ROOM_H, 24, 6, C_DOOR_EDGE);
    rect_fill(ROOM_X + 28, ROOM_Y + ROOM_H, 20, 5, C_DOOR_W);
    /* Acik kapi kanadi iceride hafif acik */
    rect_fill(ROOM_X + 28, ROOM_Y + ROOM_H - 14, 3, 14, C_DOOR_W);
    vline(ROOM_X + 29, ROOM_Y + ROOM_H - 12, 10, C_DOOR_GLASS);
    px(ROOM_X + 31, ROOM_Y + ROOM_H - 11, C_DOOR_HANDLE);

    /* Bal mese parke zemin */
    for (int y = 0; y < ROOM_H; y++) {
        int plank_y = y / 6;
        int seam_y = (y % 6) == 0;
        u8 base = (plank_y % 3 == 0) ? C_FLOOR_1 : ((plank_y % 3 == 1) ? C_FLOOR_2 : C_FLOOR_3);
        hline(ROOM_X, ROOM_Y + y, ROOM_W, seam_y ? C_FLOOR_LINE : base);
        if (!seam_y) {
            int offset = (plank_y & 1) ? 14 : 4;
            for (int x = offset; x < ROOM_W; x += 26) {
                px(ROOM_X + x, ROOM_Y + y, C_FLOOR_LINE);
            }
        }
    }
    rect_stroke(ROOM_X, ROOM_Y, ROOM_W, ROOM_H, C_WALL_EDGE);
}

/* ================= OTONOM KOPEK & KALP / TOZ EFEKTLERI ================= */
enum {
    DOG_WANDER = 0,
    DOG_SNIFF,
    DOG_FLEE,
    DOG_PET
};

typedef struct {
    s32 x, y;          /* 8-bit sabit nokta (px * 16) */
    s32 tx, ty;        /* Hedef nokta (px * 16) */
    s16 dx, dy;        /* Yon */
    u8  state;
    u16 timer;
    u16 wag_tick;
    u16 hearts_given;
} Dog;

typedef struct {
    s32 x, y;          /* px * 16 */
    s16 vx, vy;
    u8  life;
    u8  kind;          /* 0=kalp, 1=toz */
} Particle;

#define MAX_PARTICLES 24
static Dog dog;
static Particle parts[MAX_PARTICLES];

static void dog_pick_target(int avoid_x, int avoid_y, int flee) {
    int margin = 12;
    if (!flee) {
        dog.tx = rng_range(margin, ROOM_W - margin) << 4;
        dog.ty = rng_range(margin, ROOM_H - margin) << 4;
        return;
    }
    int best_x = ROOM_W / 2, best_y = ROOM_H / 2, best_d = -1;
    for (int k = 0; k < 10; k++) {
        int cx = rng_range(margin, ROOM_W - margin);
        int cy = rng_range(margin, ROOM_H - margin);
        int d = (cx - avoid_x) * (cx - avoid_x) + (cy - avoid_y) * (cy - avoid_y);
        if (d > best_d) { best_d = d; best_x = cx; best_y = cy; }
    }
    dog.tx = best_x << 4;
    dog.ty = best_y << 4;
}

static void dog_init(void) {
    dog.x = 36 << 4;
    dog.y = 74 << 4;
    dog.dx = 1; dog.dy = 0;
    dog.state = DOG_WANDER;
    dog.timer = 90;
    dog.wag_tick = 0;
    dog.hearts_given = 0;
    dog_pick_target(0, 0, 0);
    for (int i = 0; i < MAX_PARTICLES; i++) parts[i].life = 0;
}

static void spawn_particle(int px_x, int px_y, int vx, int vy, u8 life, u8 kind) {
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (parts[i].life == 0) {
            parts[i].x = px_x << 4;
            parts[i].y = px_y << 4;
            parts[i].vx = (s16)vx;
            parts[i].vy = (s16)vy;
            parts[i].life = life;
            parts[i].kind = kind;
            return;
        }
    }
}

static void dog_scare_from(int item_id) {
    int cw, ch;
    item_cur_size(&items[item_id], &cw, &ch);
    int fx = items[item_id].x + cw / 2;
    int fy = items[item_id].y + ch / 2;
    if (dog.state != DOG_FLEE) {
        dog_pick_target(fx, fy, 1);
    } else if ((frame_tick & 15) == 0) {
        dog_pick_target(fx, fy, 1);
    }
    dog.state = DOG_FLEE;
    dog.timer = 95;
}

static void dog_pet_now(void) {
    dog.state = DOG_PET;
    dog.timer = 65;
    dog.hearts_given++;
    sfx_pet();
    int bx = dog.x >> 4;
    int by = (dog.y >> 4) - 4;
    for (int i = 0; i < 6; i++) {
        int vx = rng_range(-9, 9);
        int vy = -rng_range(10, 18);
        spawn_particle(bx + rng_range(-5, 5), by + rng_range(-3, 2), vx, vy, (u8)rng_range(34, 52), 0);
    }
}

static int cursor_near_dog(int cx, int cy) {
    int dx = cx - (dog.x >> 4);
    int dy = cy - (dog.y >> 4);
    return (dx * dx + dy * dy) <= (11 * 11);
}

static void dog_update(void) {
    dog.wag_tick++;
    int speed = 0;

    if (dog.state == DOG_WANDER) {
        speed = 5;
        if (dog.timer > 0) dog.timer--;
    } else if (dog.state == DOG_SNIFF) {
        speed = 0;
        if (dog.timer > 0) dog.timer--;
        else { dog.state = DOG_WANDER; dog.timer = (u16)rng_range(90, 160); dog_pick_target(0, 0, 0); }
    } else if (dog.state == DOG_FLEE) {
        speed = 13;
        if ((frame_tick & 7) == 0) {
            spawn_particle((dog.x >> 4) - dog.dx * 4, (dog.y >> 4) + 2, rng_range(-3, 3), -2, 14, 1);
        }
        if (dog.timer > 0) dog.timer--;
        else { dog.state = DOG_SNIFF; dog.timer = 45; }
    } else if (dog.state == DOG_PET) {
        speed = 0;
        if (dog.timer > 0) dog.timer--;
        else { dog.state = DOG_WANDER; dog.timer = 80; dog_pick_target(0, 0, 0); }
    }

    if (speed > 0) {
        s32 ddx = dog.tx - dog.x;
        s32 ddy = dog.ty - dog.y;
        int dist = isqrt((int)((ddx * ddx + ddy * ddy) >> 4)) << 2;
        if (dist < 48) {
            if (dog.state == DOG_FLEE) {
                dog_pick_target(dog.x >> 4, dog.y >> 4, 1);
            } else {
                dog.state = DOG_SNIFF;
                dog.timer = (u16)rng_range(40, 80);
            }
        } else {
            s32 step_x = (ddx * speed) / dist;
            s32 step_y = (ddy * speed) / dist;
            dog.x += step_x;
            dog.y += step_y;
            if (iabs(ddx) >= iabs(ddy)) {
                dog.dx = (s16)(ddx >= 0 ? 1 : -1);
                dog.dy = 0;
            } else {
                dog.dx = 0;
                dog.dy = (s16)(ddy >= 0 ? 1 : -1);
            }
        }
    }

    if (dog.x < (10 << 4)) dog.x = 10 << 4;
    if (dog.x > ((ROOM_W - 10) << 4)) dog.x = (ROOM_W - 10) << 4;
    if (dog.y < (10 << 4)) dog.y = 10 << 4;
    if (dog.y > ((ROOM_H - 10) << 4)) dog.y = (ROOM_H - 10) << 4;

    /* Parcaciklari guncelle */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (parts[i].life > 0) {
            parts[i].life--;
            parts[i].x += parts[i].vx;
            parts[i].y += parts[i].vy;
            if (parts[i].kind == 0) {
                /* Kalpler hafif sallanarak yukari suzulur */
                if ((parts[i].life & 3) == 0) {
                    parts[i].vx = (s16)((parts[i].vx > 0) ? parts[i].vx - 1 : parts[i].vx + 1);
                }
            }
        }
    }
}

static void draw_pixel_heart(int cx, int cy, int big) {
    if (big) {
        static const u8 H7[6] = {
            0x36, /* .##.##. */
            0x7F, /* ####### */
            0x7F, /* ####### */
            0x3E, /* .#####. */
            0x1C, /* ..###.. */
            0x08  /* ...#... */
        };
        for (int r = 0; r < 6; r++) {
            for (int c = 0; c < 7; c++) {
                if (H7[r] & (0x40 >> c)) {
                    u8 col = C_HEART_RED;
                    if (r == 1 && c == 2) col = C_HEART_PINK;
                    else if (r >= 4 || c == 6) col = C_HEART_DARK;
                    px(cx - 3 + c, cy - 3 + r, col);
                }
            }
        }
    } else {
        static const u8 H5[4] = {
            0x0A, /* .#.#. */
            0x1F, /* ##### */
            0x0E, /* .###. */
            0x04  /* ..#.. */
        };
        for (int r = 0; r < 4; r++) {
            for (int c = 0; c < 5; c++) {
                if (H5[r] & (0x10 >> c)) {
                    px(cx - 2 + c, cy - 2 + r, (r == 0 && c == 1) ? C_HEART_PINK : C_HEART_RED);
                }
            }
        }
    }
}

static void draw_dog(void) {
    int sx = ROOM_X + (dog.x >> 4);
    int sy = ROOM_Y + (dog.y >> 4);
    int wag_speed = (dog.state == DOG_FLEE || dog.state == DOG_PET) ? 1 : 3;
    int wag = (((dog.wag_tick >> wag_speed) & 1) ? 2 : -2);
    int bob = (dog.state == DOG_FLEE) ? (int)((dog.wag_tick >> 1) & 1) : 0;

    /* Golge */
    rect_fill(sx - 5, sy + 2, 11, 4, C_SHADOW);

    if (dog.dx != 0) {
        /* Yatay gorunum */
        int dir = dog.dx;
        /* Govde */
        rect_fill(sx - 5, sy - 3 - bob, 11, 6, C_DOG_W);
        rect_fill(sx - 4, sy + 1 - bob, 9, 2, C_DOG_CREAM);
        /* Sirt siyah benegi */
        rect_fill(sx - 2, sy - 3 - bob, 4, 4, C_DOG_BLK);
        /* Kafa + kulaklar */
        int hx = sx + dir * 5;
        rect_fill(hx - 2, sy - 4 - bob, 5, 5, C_DOG_BLK);
        px(hx + dir, sy - 2 - bob, C_DOG_W);
        px(hx + dir * 2, sy - 1 - bob, C_DOG_NOSE);
        /* Sallanan kuyruk (siyah dip + beyaz uc!) */
        int tx = sx - dir * 6;
        px(tx, sy - 2 - bob, C_DOG_BLK);
        px(tx - dir, sy - 2 + wag - bob, C_DOG_W);
        px(tx - dir, sy - 3 + wag - bob, C_DOG_W);
    } else {
        /* Dikey gorunum */
        int dir = dog.dy;
        rect_fill(sx - 3, sy - 5 - bob, 7, 10, C_DOG_W);
        rect_fill(sx - 3, sy - 1 - bob, 7, 4, C_DOG_BLK);
        int hy = sy + dir * 5;
        rect_fill(sx - 3, hy - 2 - bob, 7, 5, C_DOG_BLK);
        px(sx, hy + dir * 2 - bob, C_DOG_NOSE);
        /* Sallanan kuyruk */
        int ty = sy - dir * 6;
        px(sx, ty - bob, C_DOG_BLK);
        px(sx + wag, ty - dir - bob, C_DOG_W);
    }

    /* Parcaciklar (kalpler + toz bulutu) */
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (parts[i].life > 0) {
            int px_x = ROOM_X + (parts[i].x >> 4);
            int px_y = ROOM_Y + (parts[i].y >> 4);
            if (parts[i].kind == 0) {
                draw_pixel_heart(px_x, px_y, parts[i].life > 22);
            } else {
                rect_fill(px_x - 1, px_y - 1, 3, 2, C_DUST);
            }
        }
    }
}

/* ================= YAN BILGI PANELLERI & IMLEC ================= */
static int cursor_x = 52;
static int cursor_y = 76;
static int held_id = -1;
static s16 save_x = 0, save_y = 0;
static u8  save_rot = 0;
static int hover_id = -1;
static int cycle_idx = 0;
static int mode_title = 1;

static void draw_panel_box(int x, int y, int w, int h) {
    rect_fill(x, y, w, h, C_PANEL_BG);
    rect_stroke(x, y, w, h, C_PANEL_BORDER);
    hline(x + 1, y + 1, w - 2, C_PANEL_HI);
}

static void draw_hud(void) {
    char buf[16];

    /* SOL PANEL (0..54) */
    draw_panel_box(2, 4, 52, 152);
    draw_text_center(28, 8, "EVİMİZ", C_GOLD, 1);
    hline(6, 19, 44, C_PANEL_BORDER);

    /* Pusula (K/G/D/B) */
    draw_text_center(28, 22, "K", C_ACCENT_MINT, 1);
    draw_text_center(28, 42, "G", C_TEXT_DIM, 1);
    draw_text(15, 32, "B", C_TEXT_DIM, 1);
    draw_text(38, 32, "D", C_TEXT_DIM, 1);
    rect_fill(27, 32, 3, 9, C_TEXT_DIM);
    rect_fill(24, 35, 9, 3, C_TEXT_DIM);
    rect_fill(27, 32, 3, 4, C_HEART_RED);

    hline(6, 54, 44, C_PANEL_BORDER);
    draw_text_center(28, 57, "SALON", C_TEXT_DIM, 1);
    draw_text_center(28, 67, "4×5m", C_WHITE, 1);

    hline(6, 80, 44, C_PANEL_BORDER);
    draw_text_center(28, 83, "KÖPEK", C_TEXT_DIM, 1);
    if (dog.state == DOG_FLEE) {
        draw_text_center(28, 94, "KAÇIYOR!", C_WARN_AMBER, 1);
    } else if (dog.state == DOG_PET) {
        draw_text_center(28, 94, "SEVİLDİ", C_HEART_RED, 1);
    } else if (dog.state == DOG_SNIFF) {
        draw_text_center(28, 94, "KOKLUYOR", C_ACCENT_MINT, 1);
    } else {
        draw_text_center(28, 94, "GEZİYOR", C_WHITE, 1);
    }

    /* Kalp sayaci */
    rect_fill(7, 108, 42, 13, C_PANEL_ALT);
    rect_stroke(7, 108, 42, 13, C_PANEL_BORDER);
    draw_text(11, 110, "♥", C_HEART_RED, 1);
    int_to_str(dog.hearts_given, buf);
    draw_text(21, 110, buf, C_WHITE, 1);

    /* Alt kisayol */
    hline(6, 127, 44, C_PANEL_BORDER);
    draw_text_center(28, 132, "SEL:SIFIR", C_TEXT_DIM, 1);
    draw_text_center(28, 142, "STR:MENÜ", C_TEXT_DIM, 1);

    /* SAG PANEL (174..238) */
    draw_panel_box(174, 4, 64, 152);
    int show_id = (held_id >= 0) ? held_id : hover_id;

    draw_text_center(206, 8, held_id >= 0 ? "TAŞINIYOR" : "SEÇİM", held_id >= 0 ? C_GOLD : C_ACCENT_MINT, 1);
    hline(178, 19, 56, C_PANEL_BORDER);

    if (show_id >= 0) {
        const Item* it = &items[show_id];
        int cw, ch;
        item_cur_size(it, &cw, &ch);
        int cm_w = (cw * 100) / PX_PER_M;
        int cm_h = (ch * 100) / PX_PER_M;

        draw_text_center(206, 24, it->line1, C_WHITE, 1);
        draw_text_center(206, 34, it->line2, C_TEXT_SOFT, 1);

        rect_fill(179, 48, 54, 24, C_PANEL_ALT);
        rect_stroke(179, 48, 54, 24, C_PANEL_BORDER);
        char wbuf[12], hbuf[12], dimbuf[28];
        int_to_str(cm_w, wbuf);
        int_to_str(cm_h, hbuf);
        int k = 0;
        for (int i = 0; wbuf[i]; i++) dimbuf[k++] = wbuf[i];
        dimbuf[k++] = (char)0xC3; dimbuf[k++] = (char)0x97; /* × UTF-8 */
        for (int i = 0; hbuf[i]; i++) dimbuf[k++] = hbuf[i];
        dimbuf[k] = 0;
        draw_text_center(206, 50, dimbuf, C_GOLD, 1);
        draw_text_center(206, 60, "CM", C_TEXT_DIM, 1);

        {
            char abuf[20];
            const char* pre = "A\xC3\x87I: ";
            int k = 0;
            for (int i = 0; pre[i]; i++) abuf[k++] = pre[i];
            int_to_str(it->rot * 90, buf);
            for (int i = 0; buf[i]; i++) abuf[k++] = buf[i];
            abuf[k++] = (char)0xC2; abuf[k++] = (char)0xB0; /* ° UTF-8 */
            abuf[k] = 0;
            draw_text_center(206, 77, abuf, C_WHITE, 1);
        }

        if (show_id == IT_TABLE_SET) {
            draw_text_center(206, 90, "1 BANK", C_ACCENT_MINT, 1);
            draw_text_center(206, 99, "4 SANDAL.", C_ACCENT_MINT, 1);
        }
    } else if (cursor_near_dog(cursor_x, cursor_y)) {
        draw_text_center(206, 30, "KÖPEĞİMİZ", C_WHITE, 1);
        draw_text_center(206, 44, "A: SEV ♥", C_HEART_RED, 1);
    } else {
        draw_text_center(206, 36, "BOŞ ALAN", C_TEXT_DIM, 1);
    }

    /* Kontrol ozeti */
    hline(178, 114, 56, C_PANEL_BORDER);
    draw_text(179, 118, "A:TUT/SEV", C_WHITE, 1);
    draw_text(179, 127, "L/R:DÖNDÜR", C_WHITE, 1);
    draw_text(179, 136, "B:SIRALA", C_TEXT_SOFT, 1);
    draw_text(179, 145, "+:HAREKET", C_TEXT_SOFT, 1);
}

static void draw_cursor(void) {
    int sx = ROOM_X + cursor_x;
    int sy = ROOM_Y + cursor_y;
    if (held_id >= 0) {
        const Item* it = &items[held_id];
        int cw, ch;
        item_cur_size(it, &cw, &ch);
        rect_stroke(ROOM_X + it->x - 1, ROOM_Y + it->y - 1, cw + 2, ch + 2, C_SEL_GOLD);
        rect_stroke(ROOM_X + it->x, ROOM_Y + it->y, cw, ch, C_SEL_WHITE);
        return;
    }
    if (cursor_near_dog(cursor_x, cursor_y)) {
        draw_pixel_heart(sx, sy - 7, 0);
    }
    u8 col = (hover_id >= 0) ? C_SEL_GOLD : C_SEL_WHITE;
    /* Keskin arti imleci */
    rect_fill(sx - 5, sy - 1, 4, 3, C_BLACK);
    rect_fill(sx + 2, sy - 1, 4, 3, C_BLACK);
    rect_fill(sx - 1, sy - 5, 3, 4, C_BLACK);
    rect_fill(sx - 1, sy + 2, 3, 4, C_BLACK);
    hline(sx - 4, sy, 3, col);
    hline(sx + 2, sy, 3, col);
    vline(sx, sy - 4, 3, col);
    vline(sx, sy + 2, 3, col);
    px(sx, sy, C_HEART_RED);
}

static void draw_title_overlay(void) {
    /* Sade giris menusu: sadece EVIMIZ ve OYUNU BASLAT */
    int bx = 54, by = 48, bw = 132, bh = 62;
    rect_fill(bx + 2, by + 2, bw, bh, C_BLACK);
    rect_fill(bx, by, bw, bh, C_PANEL_BG);
    rect_stroke(bx, by, bw, bh, C_GOLD);
    rect_stroke(bx + 2, by + 2, bw - 4, bh - 4, C_PANEL_BORDER);

    draw_text_center(120, by + 9, "EVİMİZ", C_BLACK, 2);
    draw_text_center(120, by + 8, "EVİMİZ", C_GOLD, 2);
    draw_text_center(120, by + 27, "♥", C_HEART_RED, 1);

    int blink = ((frame_tick >> 4) & 1);
    rect_fill(bx + 16, by + 39, bw - 32, 15, blink ? C_PANEL_ALT : C_PANEL_BG);
    rect_stroke(bx + 16, by + 39, bw - 32, 15, blink ? C_GOLD : C_ACCENT_MINT);
    draw_text_center(120, by + 42, "► OYUNU BAŞLAT", blink ? C_GOLD : C_WHITE, 1);
}

static void render_frame(void) {
    clear_screen(C_BG_DARK);
    draw_room_shell();

    for (int layer = 0; layer <= 2; layer++) {
        for (int i = 0; i < ITEM_COUNT; i++) {
            if (items[i].layer == layer) draw_item(i);
        }
    }

    draw_dog();
    draw_hud();

    if (mode_title) {
        draw_title_overlay();
    } else {
        draw_cursor();
    }
    flip_buffer();
}

/* ================= OYUN MANTIGI ================= */
static u16 prev_keys = 0;

static void rotate_item(int id, int delta) {
    Item* it = &items[id];
    int ow, oh;
    item_cur_size(it, &ow, &oh);
    int cx = it->x + ow / 2;
    int cy = it->y + oh / 2;
    it->rot = (u8)((it->rot + delta) & 3);
    int nw, nh;
    item_cur_size(it, &nw, &nh);
    it->x = (s16)(cx - nw / 2);
    it->y = (s16)(cy - nh / 2);
    item_clamp(it);
    sfx_rotate();
    dog_scare_from(id);
}

static void game_step(void) {
    u16 keys = (u16)((~REG_KEYINPUT) & 0x03FF);
    u16 down = (u16)(keys & ~prev_keys);
    prev_keys = keys;

    frame_tick++;
    sfx_update();
    dog_update();

    if (mode_title) {
        if (down & (BTN_START | BTN_A)) {
            mode_title = 0;
            sfx_start();
        }
        return;
    }

    if (down & BTN_START) {
        held_id = -1;
        mode_title = 1;
        sfx_drop();
        return;
    }
    if (down & BTN_SELECT) {
        held_id = -1;
        item_reset_all();
        dog_scare_from(IT_SOFA);
        sfx_reset();
        return;
    }

    int mvx = 0, mvy = 0;
    if (keys & BTN_LEFT)  mvx -= 1;
    if (keys & BTN_RIGHT) mvx += 1;
    if (keys & BTN_UP)    mvy -= 1;
    if (keys & BTN_DOWN)  mvy += 1;

    if (held_id >= 0) {
        Item* it = &items[held_id];
        if (mvx || mvy) {
            it->x = (s16)(it->x + mvx);
            it->y = (s16)(it->y + mvy);
            item_clamp(it);
            int cw, ch;
            item_cur_size(it, &cw, &ch);
            cursor_x = it->x + cw / 2;
            cursor_y = it->y + ch / 2;
            dog_scare_from(held_id);
        }
        if (down & BTN_L) rotate_item(held_id, 3);
        if (down & BTN_R) rotate_item(held_id, 1);
        if (down & BTN_A) {
            held_id = -1;
            sfx_drop();
        }
        if (down & BTN_B) {
            it->x = save_x;
            it->y = save_y;
            it->rot = save_rot;
            held_id = -1;
            sfx_drop();
        }
    } else {
        if (mvx || mvy) {
            cursor_x += mvx * 2;
            cursor_y += mvy * 2;
            if (cursor_x < 1) cursor_x = 1;
            if (cursor_x > ROOM_W - 2) cursor_x = ROOM_W - 2;
            if (cursor_y < 1) cursor_y = 1;
            if (cursor_y > ROOM_H - 2) cursor_y = ROOM_H - 2;
        }
        hover_id = find_top_item(cursor_x, cursor_y);

        if (down & BTN_B) {
            cycle_idx = (cycle_idx + 1) % ITEM_COUNT;
            int cw, ch;
            item_cur_size(&items[cycle_idx], &cw, &ch);
            cursor_x = items[cycle_idx].x + cw / 2;
            cursor_y = items[cycle_idx].y + ch / 2;
            hover_id = cycle_idx;
            sfx_rotate();
        }
        if (down & BTN_L) {
            if (hover_id >= 0) rotate_item(hover_id, 3);
        }
        if (down & BTN_R) {
            if (hover_id >= 0) rotate_item(hover_id, 1);
        }
        if (down & BTN_A) {
            if (cursor_near_dog(cursor_x, cursor_y)) {
                dog_pet_now();
            } else if (hover_id >= 0) {
                held_id = hover_id;
                save_x = items[held_id].x;
                save_y = items[held_id].y;
                save_rot = items[held_id].rot;
                sfx_pick();
                dog_scare_from(held_id);
            }
        }
    }
}

#ifndef HOST_TEST
int main(void) {
    /* Mode 4 (240x160 8-bit cift tamponlu) + BG2 acik */
    REG_DISPCNT = 0x0404;
    fb = VRAM_PAGE1;

    init_palette();
    sound_init();
    item_reset_all();
    dog_init();

    while (1) {
        game_step();
        render_frame();
    }
    return 0;
}
#else
#include <stdio.h>
static void dump_ppm(const char* path) {
    volatile u16* shown = (REG_DISPCNT & 0x0010) ? VRAM_PAGE1 : VRAM_PAGE0;
    FILE* f = fopen(path, "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", SCR_W, SCR_H);
    for (int y = 0; y < SCR_H; y++) {
        for (int x = 0; x < SCR_W; x++) {
            u16 pair = shown[(y * SCR_W + x) >> 1];
            u8 idx = (u8)((x & 1) ? (pair >> 8) : (pair & 0xFF));
            u16 c = host_pal[idx];
            u8 r = (u8)((c & 31) << 3);
            u8 g = (u8)(((c >> 5) & 31) << 3);
            u8 b = (u8)(((c >> 10) & 31) << 3);
            fputc(r, f); fputc(g, f); fputc(b, f);
        }
    }
    fclose(f);
}

int main(void) {
    REG_DISPCNT = 0x0404;
    fb = VRAM_PAGE1;
    init_palette();
    sound_init();
    item_reset_all();
    dog_init();
    game_step();

    /* Frame 1: Giris menusu */
    render_frame();
    dump_ppm("shot_title.ppm");

    /* Frame 2: Oyun ici (imlec yemek takiminda) */
    mode_title = 0;
    cursor_x = 68; cursor_y = 96;
    hover_id = find_top_item(cursor_x, cursor_y);
    render_frame();
    dump_ppm("shot_play.ppm");

    /* Frame 3: Kopegi sevme + kirmizi kalpler + yemek masasi donmus */
    rotate_item(IT_TABLE_SET, 1);
    dog.x = 42 << 4; dog.y = 86 << 4;
    dog_pet_now();
    for (int i = 0; i < 12; i++) { frame_tick++; dog_update(); }
    cursor_x = 42; cursor_y = 86; hover_id = -1;
    render_frame();
    dump_ppm("shot_pet.ppm");

    /* Frame 4: Berjer tasinirken kacan kopek + toz bulutlari */
    held_id = IT_GREEN_CHAIR;
    items[IT_GREEN_CHAIR].x = 28; items[IT_GREEN_CHAIR].y = 80;
    dog.state = DOG_FLEE; dog.timer = 80;
    for (int i = 0; i < 16; i++) { frame_tick++; dog_update(); }
    render_frame();
    dump_ppm("shot_flee.ppm");
    return 0;
}
#endif
