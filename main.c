/*
 * EVİMİZ — 5x4m Salon Düzenleme Oyunu (Game Boy Advance)
 * Bağımsız / sıfır harici kütüphane gereksinimli saf C (devkitARM, Mode 4).
 *
 * Ekran: 240x160, 8-bit paletli çift tamponlu (page-flip) Mode 4.
 * Ölçek: 1 metre = 30 piksel (5.0m x 4.0m -> 150x120 piksel).
 *
 * Derleme (devkitARM):
 *   arm-none-eabi-gcc -mthumb -mthumb-interwork -specs=gba.specs -O2 \
 *       -Wall -Wextra main.c -o evimiz.elf
 *   arm-none-eabi-objcopy -O binary evimiz.elf evimiz.gba
 *   gbafix evimiz.gba
 */

#include <stdint.h>

/* ===================== GBA DONANIM KAYITLARI ===================== */
#define REG_DISPCNT   (*(volatile uint16_t *)0x04000000u)
#define REG_VCOUNT    (*(volatile uint16_t *)0x04000006u)
#define REG_KEYINPUT  (*(volatile uint16_t *)0x04000130u)

#define PAL_BG        ((volatile uint16_t *)0x05000000u)
#define VRAM_PAGE0    ((volatile uint16_t *)0x06000000u)
#define VRAM_PAGE1    ((volatile uint16_t *)0x0600A000u)

#define DCNT_MODE4    0x0004u
#define DCNT_BG2      0x0400u
#define DCNT_PAGE     0x0010u

#define KEY_A         (1u << 0)
#define KEY_B         (1u << 1)
#define KEY_SELECT    (1u << 2)
#define KEY_START     (1u << 3)
#define KEY_RIGHT     (1u << 4)
#define KEY_LEFT      (1u << 5)
#define KEY_UP        (1u << 6)
#define KEY_DOWN      (1u << 7)
#define KEY_R         (1u << 8)
#define KEY_L         (1u << 9)
#define KEY_MASK      0x03FFu

#define SCR_W         240
#define SCR_H         160
#define HALF_W        (SCR_W / 2)

#define RGB15(r, g, b) ((uint16_t)(((r) & 31) | (((g) & 31) << 5) | (((b) & 31) << 10)))
#define RGB24(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)

/* ===================== SALON ÖLÇÜLERİ (5x4m) ===================== */
#define ROOM_X        28
#define ROOM_Y        21
#define ROOM_W        150   /* 5.0 m * 30 px/m */
#define ROOM_H        120   /* 4.0 m * 30 px/m */

#define BALC_X0       86    /* oda-içi x: 86..132 (balkon çift kapı) */
#define BALC_W        46
#define WIN_Y0        27    /* oda-içi y: 27..87 (2.0 m pencere) */
#define WIN_H         60
#define DOOR_X0       112   /* oda-içi x: 112..136 (0.8 m giriş kapısı) */
#define DOOR_W        24

/* ===================== RENK PALETİ ===================== */
enum {
    C_BG = 0,
    C_HUD_BG,
    C_HUD_LINE,
    C_WHITE,
    C_MUTED,
    C_AMBER,
    C_OK,
    C_WARN,
    C_HUD_ALT,
    C_SHADOW_UI,

    /* Oda mimarisi */
    C_FLOOR_BASE = 10,
    C_FLOOR_LIGHT,
    C_FLOOR_SEAM,
    C_FLOOR_AO,
    C_MINT,
    C_MINT_DARK,
    C_MINT_LIGHT,
    C_WALL_PLASTER,
    C_WALL_OUT,
    C_GLASS_LIGHT,
    C_GLASS_SKY,
    C_FRAME_WHITE,
    C_BALC_TILE,
    C_DOOR_WOOD,
    C_DOORMAT,
    C_SUNBEAM,
    C_FLOOR_WARM,
    C_BALC_IRON,

    /* L-Köşe Koltuk (antrasit) */
    C_SOFA_DARK = 30,
    C_SOFA_MID,
    C_SOFA_LIGHT,
    C_SOFA_BACK,
    C_PILLOW_CREAM,
    C_PILLOW_TERRA,
    C_PILLOW_MINT,

    /* Yemek Takımı (meşe + keten minder) */
    C_WOOD_DARK = 40,
    C_WOOD_MID,
    C_WOOD_LIGHT,
    C_CUSHION_LINEN,
    C_VASE,
    C_RUNNER,

    /* Yeşil-Beyaz Çizgili Berjer */
    C_BERJ_GREEN = 50,
    C_BERJ_GDARK,
    C_BERJ_CREAM,
    C_BERJ_CSHADE,
    C_BERJ_WOOD,

    /* TV Ünitesi */
    C_TV_WHITE = 60,
    C_TV_SHADE,
    C_TV_BLACK,
    C_TV_SCREEN,
    C_TV_WOOD,

    /* Terracotta Halı */
    C_RUG_BASE = 70,
    C_RUG_DARK,
    C_RUG_CREAM,
    C_RUG_RUST,
    C_RUG_OLIVE,

    /* Bitkiler ve Yılbaşı Ağacı */
    C_LEAF_DARK = 80,
    C_LEAF_MID,
    C_LEAF_BRIGHT,
    C_POT,
    C_ORN_RED,
    C_ORN_GOLD,
    C_ORN_CYAN,
    C_TRUNK,

    /* Köpek (siyah-beyaz) */
    C_DOG_WHITE = 90,
    C_DOG_WSHADE,
    C_DOG_BLACK,
    C_DOG_NOSE,
    C_DOG_PINK,
    C_DOG_SPARK,

    /* Ek detaylar */
    C_CUP = 98,
    C_BOOK,
    C_PANEL_HI,
    C_SEL_CYAN,
    C_DARK_GLASS,
    C_FLOOR_DARK_OAK
};

/* ===================== VERİ YAPILARI ===================== */
enum {
    IT_RUG = 0,
    IT_SOFA,
    IT_DINING,
    IT_BERJER1,
    IT_BERJER2,
    IT_TV,
    IT_COFFEE,
    IT_TREE,
    IT_PLANT1,
    IT_PLANT2,
    NUM_ITEMS
};

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t base_w;
    uint8_t base_h;
    uint8_t cm_w;
    uint8_t cm_h;
    uint8_t rot;      /* 0..3 (0°, 90°, 180°, 270°) */
    uint8_t kind;
    uint8_t layer;    /* 0 = halı (çakışmaz), 1 = mobilya */
    uint8_t swatch;
    const char *line1;
    const char *line2;
} Item;

typedef struct {
    int16_t x;
    int16_t y;
    uint8_t w;
    uint8_t h;
} Rect;

typedef struct {
    int16_t x;
    int16_t y;
    int16_t tx;
    int16_t ty;
    int8_t dir_x;
    int8_t dir_y;
    uint8_t state;    /* 0=idle, 1=wander, 2=nap, 3=flee */
    uint16_t timer;
    uint8_t anim;
    uint8_t wag_phase;
} Dog;

typedef struct {
    uint8_t x;
    uint8_t y;
    uint8_t rot;
} PresetPos;

enum {
    DOG_IDLE = 0,
    DOG_WANDER,
    DOG_NAP,
    DOG_FLEE
};

enum {
    MENU_COUNT = 6
};

/* ===================== DURUM DEĞİŞKENLERİ ===================== */
static volatile uint16_t *back_buf = VRAM_PAGE1;
static uint8_t front_page = 0, in_title = 1, menu_open = 0, menu_idx = 0;

static uint8_t sel_idx = IT_SOFA;
static uint8_t grabbed = 0;
static uint8_t preset_idx = 0;
static uint8_t show_rug = 1;
static uint8_t toast_timer = 0;
static const char *toast_text = "";
static uint8_t toast_color = C_AMBER;

static uint16_t frame_count = 0;
static uint16_t prev_keys = 0;
static uint32_t rng_state = 0x5A31C9E7u;
static uint8_t conflict_flags[NUM_ITEMS];
static uint8_t placed_flash[NUM_ITEMS];

static Item items[NUM_ITEMS] = {
    { 10, 16, 66, 48, 220, 160, 0, IT_RUG,     0, C_RUG_BASE,   "TERRACOTTA", "HALI"     },
    {  4, 42, 72, 48, 240, 160, 2, IT_SOFA,    1, C_SOFA_MID,   "KÖŞE",       "KOLTUK"   },
    { 94, 30, 48, 42, 160, 140, 0, IT_DINING,  1, C_WOOD_MID,   "YEMEK",      "TAKIMI"   },
    {  6,  8, 22, 22,  75,  75, 0, IT_BERJER1, 1, C_BERJ_GREEN, "BERJER 1",   "ÇİZGİLİ"  },
    { 64, 94, 22, 22,  75,  75, 2, IT_BERJER2, 1, C_BERJ_GREEN, "BERJER 2",   "ÇİZGİLİ"  },
    { 30,  2, 48, 12, 160,  40, 0, IT_TV,      1, C_TV_WHITE,   "TV",         "ÜNİTESİ"  },
    { 18, 28, 30, 18, 100,  60, 0, IT_COFFEE,  1, C_WOOD_LIGHT, "ORTA",       "SEHPA"    },
    {124,  2, 24, 24,  80,  80, 0, IT_TREE,    1, C_LEAF_MID,   "YILBAŞI",    "AĞACI"    },
    { 76,  2, 12, 12,  40,  40, 0, IT_PLANT1,  1, C_LEAF_BRIGHT,"BİTKİ 1",    "SAKSI"    },
    {  4,104, 12, 12,  40,  40, 0, IT_PLANT2,  1, C_LEAF_BRIGHT,"BİTKİ 2",    "SAKSI"    }
};

/* 3 hazır salon düzeni (çakışmasız) */
static const PresetPos PRESETS[3][NUM_ITEMS] = {
    /* 0: KLASİK — TV mint duvarda, oturma pencere önünde, yemek balkona yakın */
    {
        {  8, 20, 0 }, /* HALI */
        {  6, 46, 2 }, /* KÖŞE KOLTUK */
        { 98, 34, 0 }, /* YEMEK TAKIMI */
        {  6, 98, 0 }, /* BERJER 1 (pencere köşesi) */
        { 84, 92, 3 }, /* BERJER 2 */
        { 26,  2, 0 }, /* TV ÜNİTESİ */
        { 22, 32, 0 }, /* ORTA SEHPA (L girintisinde!) */
        {126, 86, 0 }, /* YILBAŞI AĞACI (sağ alt değil, köşe boşluk) */
        { 80,  2, 0 }, /* BİTKİ 1 */
        {136,  2, 0 }  /* BİTKİ 2 */
    },
    /* 1: FERAH — L-koltuk pencere duvarına yaslı, orta koridor tamamen açık */
    {
        { 32, 30, 1 }, /* HALI */
        {  2, 26, 3 }, /* KÖŞE KOLTUK */
        { 98, 20, 0 }, /* YEMEK TAKIMI */
        { 58, 92, 0 }, /* BERJER 1 */
        { 84, 92, 0 }, /* BERJER 2 */
        { 24,  2, 0 }, /* TV ÜNİTESİ */
        { 36, 42, 1 }, /* ORTA SEHPA */
        {  2,  2, 0 }, /* YILBAŞI AĞACI */
        {136,  2, 0 }, /* BİTKİ 1 */
        { 82,  2, 0 }  /* BİTKİ 2 */
    },
    /* 2: YILBAŞI — Yılbaşı ağacı pencere önünde merkezde, samimi sohbet düzeni */
    {
        { 18, 24, 0 }, /* HALI */
        {  4, 48, 2 }, /* KÖŞE KOLTUK */
        {100, 18, 1 }, /* YEMEK TAKIMI */
        {  6, 18, 0 }, /* BERJER 1 */
        { 68, 16, 1 }, /* BERJER 2 */
        { 32,  2, 0 }, /* TV ÜNİTESİ */
        { 20, 34, 0 }, /* ORTA SEHPA */
        {120, 74, 0 }, /* YILBAŞI AĞACI */
        { 86,  2, 0 }, /* BİTKİ 1 */
        {  2,106, 0 }  /* BİTKİ 2 */
    }
};

static const char *const PRESET_NAMES[3] = {
    "KLASİK",
    "FERAH",
    "YILBAŞI"
};

static const char *const MENU_LABELS[MENU_COUNT] = {
    "DEVAM ET",
    "DÜZEN: KLASİK",
    "DÜZEN: FERAH",
    "DÜZEN: YILBAŞI",
    "HALI: AÇ/KAPA",
    "BAŞLANGIÇ EKRANI"
};

static Dog dog = {
    88, 66, 88, 66, 1, 0, DOG_IDLE, 60, 0, 0
};

/* ===================== YARDIMCI MATEMATİK ===================== */
static int abs_i(int v) {
    return (v < 0) ? -v : v;
}

static int clamp_i(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static uint32_t rng_next(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static int rng_range(int lo, int hi) {
    uint32_t span;
    if (hi <= lo) return lo;
    span = (uint32_t)(hi - lo + 1);
    return lo + (int)(rng_next() % span);
}

static void vsync(void) {
    while (REG_VCOUNT >= 160u) { }
    while (REG_VCOUNT < 160u) { }
}

static void flip_buffers(void) {
    vsync();
    front_page ^= 1u;
    if (front_page) {
        REG_DISPCNT = DCNT_MODE4 | DCNT_BG2 | DCNT_PAGE;
        back_buf = VRAM_PAGE0;
    } else {
        REG_DISPCNT = DCNT_MODE4 | DCNT_BG2;
        back_buf = VRAM_PAGE1;
    }
}

/* ===================== TEMEL ÇİZİM (MODE 4) ===================== */
static void vram_clear(uint8_t c) {
    uint16_t pair = (uint16_t)((uint16_t)c | ((uint16_t)c << 8));
    volatile uint16_t *p = back_buf;
    int i;
    for (i = 0; i < (HALF_W * SCR_H); i++) {
        p[i] = pair;
    }
}

static void pset(int x, int y, uint8_t c) {
    volatile uint16_t *p;
    if ((unsigned)x >= SCR_W || (unsigned)y >= SCR_H) return;
    p = &back_buf[y * HALF_W + (x >> 1)];
    if (x & 1) {
        *p = (uint16_t)((*p & 0x00FFu) | ((uint16_t)c << 8));
    } else {
        *p = (uint16_t)((*p & 0xFF00u) | c);
    }
}

static void hline(int x0, int x1, int y, uint8_t c) {
    int left, right, i;
    uint16_t pair;
    volatile uint16_t *row;

    if ((unsigned)y >= SCR_H) return;
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (x1 < 0 || x0 >= SCR_W) return;
    if (x0 < 0) x0 = 0;
    if (x1 >= SCR_W) x1 = SCR_W - 1;

    row = &back_buf[y * HALF_W];
    left = x0;
    right = x1;

    if (left & 1) {
        volatile uint16_t *p = &row[left >> 1];
        *p = (uint16_t)((*p & 0x00FFu) | ((uint16_t)c << 8));
        left++;
    }
    if ((right & 1) == 0 && right >= left) {
        volatile uint16_t *p = &row[right >> 1];
        *p = (uint16_t)((*p & 0xFF00u) | c);
        right--;
    }
    if (left <= right) {
        pair = (uint16_t)((uint16_t)c | ((uint16_t)c << 8));
        for (i = (left >> 1); i <= (right >> 1); i++) {
            row[i] = pair;
        }
    }
}

static void vline(int x, int y0, int y1, uint8_t c) {
    int y;
    if ((unsigned)x >= SCR_W) return;
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    if (y1 < 0 || y0 >= SCR_H) return;
    if (y0 < 0) y0 = 0;
    if (y1 >= SCR_H) y1 = SCR_H - 1;
    for (y = y0; y <= y1; y++) {
        pset(x, y, c);
    }
}

static void fill_rect(int x, int y, int w, int h, uint8_t c) {
    int yy, y1;
    if (w <= 0 || h <= 0) return;
    y1 = y + h - 1;
    if (y1 < 0 || y >= SCR_H) return;
    if (y < 0) y = 0;
    if (y1 >= SCR_H) y1 = SCR_H - 1;
    for (yy = y; yy <= y1; yy++) {
        hline(x, x + w - 1, yy, c);
    }
}

static void stroke_rect(int x, int y, int w, int h, uint8_t c) {
    if (w <= 0 || h <= 0) return;
    hline(x, x + w - 1, y, c);
    hline(x, x + w - 1, y + h - 1, c);
    vline(x, y, y + h - 1, c);
    vline(x + w - 1, y, y + h - 1, c);
}

static void fill_disc(int cx, int cy, int r, uint8_t c) {
    int dy, dx;
    int r2 = r * r;
    for (dy = -r; dy <= r; dy++) {
        int span = 0;
        for (dx = r; dx >= 0; dx--) {
            if (dx * dx + dy * dy <= r2) {
                span = dx;
                break;
            }
        }
        hline(cx - span, cx + span, cy + dy, c);
    }
}

/* Kesik köşeli seçim çerçevesi */
static void draw_brackets(int x, int y, int w, int h, uint8_t c) {
    int b = 4;
    if (w < 10 || h < 10) b = 2;
    /* Sol üst */
    hline(x, x + b, y, c);
    vline(x, y, y + b, c);
    /* Sağ üst */
    hline(x + w - 1 - b, x + w - 1, y, c);
    vline(x + w - 1, y, y + b, c);
    /* Sol alt */
    hline(x, x + b, y + h - 1, c);
    vline(x, y + h - 1 - b, y + h - 1, c);
    /* Sağ alt */
    hline(x + w - 1 - b, x + w - 1, y + h - 1, c);
    vline(x + w - 1, y + h - 1 - b, y + h - 1, c);
}

/* ===================== TÜRKÇE 4x6 BİT DİZİSİ FONT ===================== */
/* Her karakter 6 satır, her satırda üst 4 bit kullanılır (0x0..0xF). */
static const uint8_t *glyph_4x6(uint32_t cp) {
    static const uint8_t g_sp[6]  = {0,0,0,0,0,0};
    static const uint8_t g_0[6]   = {6,9,11,13,9,6};
    static const uint8_t g_1[6]   = {2,6,2,2,2,7};
    static const uint8_t g_2[6]   = {6,9,2,4,8,15};
    static const uint8_t g_3[6]   = {14,1,6,1,1,14};
    static const uint8_t g_4[6]   = {9,9,15,1,1,1};
    static const uint8_t g_5[6]   = {15,8,14,1,1,14};
    static const uint8_t g_6[6]   = {6,8,14,9,9,6};
    static const uint8_t g_7[6]   = {15,1,2,4,4,4};
    static const uint8_t g_8[6]   = {6,9,6,9,9,6};
    static const uint8_t g_9[6]   = {6,9,7,1,1,14};

    static const uint8_t g_A[6]   = {6,9,9,15,9,9};
    static const uint8_t g_B[6]   = {14,9,14,9,9,14};
    static const uint8_t g_C[6]   = {7,8,8,8,8,7};
    static const uint8_t g_CC[6]  = {7,8,8,8,7,2};   /* Ç */
    static const uint8_t g_D[6]   = {14,9,9,9,9,14};
    static const uint8_t g_E[6]   = {15,8,14,8,8,15};
    static const uint8_t g_F[6]   = {15,8,14,8,8,8};
    static const uint8_t g_G[6]   = {7,8,11,9,9,7};
    static const uint8_t g_GG[6]  = {6,0,7,9,9,7};   /* Ğ */
    static const uint8_t g_H[6]   = {9,9,15,9,9,9};
    static const uint8_t g_I[6]   = {14,4,4,4,4,14}; /* I */
    static const uint8_t g_II[6]  = {4,0,14,4,4,14}; /* İ */
    static const uint8_t g_J[6]   = {3,1,1,9,9,6};
    static const uint8_t g_K[6]   = {9,10,12,10,9,9};
    static const uint8_t g_L[6]   = {8,8,8,8,8,15};
    static const uint8_t g_M[6]   = {9,15,15,9,9,9};
    static const uint8_t g_N[6]   = {9,13,11,9,9,9};
    static const uint8_t g_O[6]   = {6,9,9,9,9,6};
    static const uint8_t g_OO[6]  = {10,0,6,9,9,6};  /* Ö */
    static const uint8_t g_P[6]   = {14,9,9,14,8,8};
    static const uint8_t g_Q[6]   = {6,9,9,11,10,5};
    static const uint8_t g_R[6]   = {14,9,14,10,9,9};
    static const uint8_t g_S[6]   = {7,8,6,1,1,14};
    static const uint8_t g_SS[6]  = {7,8,6,1,14,4};  /* Ş */
    static const uint8_t g_T[6]   = {15,4,4,4,4,4};
    static const uint8_t g_U[6]   = {9,9,9,9,9,6};
    static const uint8_t g_UU[6]  = {10,0,9,9,9,6};  /* Ü */
    static const uint8_t g_V[6]   = {9,9,9,9,6,6};
    static const uint8_t g_W[6]   = {9,9,9,15,15,9};
    static const uint8_t g_X[6]   = {9,9,6,6,9,9};
    static const uint8_t g_Y[6]   = {9,9,6,4,4,4};
    static const uint8_t g_Z[6]   = {15,1,2,4,8,15};

    static const uint8_t g_col[6] = {0,4,0,0,4,0};
    static const uint8_t g_dsh[6] = {0,0,14,0,0,0};
    static const uint8_t g_sls[6] = {1,2,2,4,4,8};
    static const uint8_t g_dot[6] = {0,0,0,0,0,4};
    static const uint8_t g_exc[6] = {4,4,4,4,0,4};
    static const uint8_t g_deg[6] = {6,6,0,0,0,0};
    static const uint8_t g_eq[6]  = {0,14,0,14,0,0};
    static const uint8_t g_mul[6] = {0,9,6,6,9,0};
    static const uint8_t g_arr[6] = {8,12,14,12,8,0}; /* > */
    static const uint8_t g_lb[6]  = {6,4,4,4,4,6};
    static const uint8_t g_rb[6]  = {6,2,2,2,2,6};

    switch (cp) {
        case '0': return g_0; case '1': return g_1; case '2': return g_2;
        case '3': return g_3; case '4': return g_4; case '5': return g_5;
        case '6': return g_6; case '7': return g_7; case '8': return g_8;
        case '9': return g_9;
        case 'A': case 'a': return g_A;
        case 'B': case 'b': return g_B;
        case 'C': case 'c': return g_C;
        case 0x00C7u: case 0x00E7u: return g_CC;
        case 'D': case 'd': return g_D;
        case 'E': case 'e': return g_E;
        case 'F': case 'f': return g_F;
        case 'G': case 'g': return g_G;
        case 0x011Eu: case 0x011Fu: return g_GG;
        case 'H': case 'h': return g_H;
        case 'I': case 0x0131u: return g_I;
        case 0x0130u: case 'i': return g_II;
        case 'J': case 'j': return g_J;
        case 'K': case 'k': return g_K;
        case 'L': case 'l': return g_L;
        case 'M': case 'm': return g_M;
        case 'N': case 'n': return g_N;
        case 'O': case 'o': return g_O;
        case 0x00D6u: case 0x00F6u: return g_OO;
        case 'P': case 'p': return g_P;
        case 'Q': case 'q': return g_Q;
        case 'R': case 'r': return g_R;
        case 'S': case 's': return g_S;
        case 0x015Eu: case 0x015Fu: return g_SS;
        case 'T': case 't': return g_T;
        case 'U': case 'u': return g_U;
        case 0x00DCu: case 0x00FCu: return g_UU;
        case 'V': case 'v': return g_V;
        case 'W': case 'w': return g_W;
        case 'X': return g_X;
        case 'x': return g_mul;
        case 'Y': case 'y': return g_Y;
        case 'Z': case 'z': return g_Z;
        case ':': return g_col;
        case '-': return g_dsh;
        case '/': return g_sls;
        case '.': return g_dot;
        case '!': return g_exc;
        case 0x00B0u: return g_deg;
        case '=': return g_eq;
        case '>': return g_arr;
        case '[': return g_lb;
        case ']': return g_rb;
        default:  return g_sp;
    }
}

static uint32_t next_utf8(const char **ps) {
    const uint8_t *s = (const uint8_t *)(*ps);
    uint32_t cp;
    if (*s == 0) return 0;
    if (*s < 0x80u) {
        cp = *s++;
    } else if ((*s & 0xE0u) == 0xC0u && (s[1] & 0xC0u) == 0x80u) {
        cp = (((uint32_t)(*s & 0x1Fu)) << 6) | (uint32_t)(s[1] & 0x3Fu);
        s += 2;
    } else {
        cp = '?';
        s++;
    }
    *ps = (const char *)s;
    return cp;
}

static void draw_text(int x, int y, const char *s, uint8_t color) {
    int cx = x;
    uint32_t cp;
    while ((cp = next_utf8(&s)) != 0) {
        const uint8_t *g = glyph_4x6(cp);
        int row, col;
        for (row = 0; row < 6; row++) {
            uint8_t bits = g[row];
            for (col = 0; col < 4; col++) {
                if (bits & (1u << (3 - col))) {
                    pset(cx + col, y + row, color);
                }
            }
        }
        cx += 5;
    }
}

static void draw_text_2x(int x, int y, const char *s, uint8_t color, uint8_t shadow) {
    int cx = x;
    uint32_t cp;
    while ((cp = next_utf8(&s)) != 0) {
        const uint8_t *g = glyph_4x6(cp);
        int row, col;
        for (row = 0; row < 6; row++) {
            uint8_t bits = g[row];
            for (col = 0; col < 4; col++) {
                if (bits & (1u << (3 - col))) {
                    if (shadow != color) {
                        fill_rect(cx + col * 2 + 1, y + row * 2 + 1, 2, 2, shadow);
                    }
                    fill_rect(cx + col * 2, y + row * 2, 2, 2, color);
                }
            }
        }
        cx += 10;
    }
}

static int text_width(const char *s) {
    int n = 0;
    while (next_utf8(&s) != 0) n++;
    return (n > 0) ? (n * 5 - 1) : 0;
}

static void format_u(char *dst, int val) {
    char tmp[8];
    int n = 0, i = 0;
    if (val < 0) val = 0;
    if (val == 0) {
        dst[0] = '0';
        dst[1] = '\0';
        return;
    }
    while (val > 0 && n < 7) {
        tmp[n++] = (char)('0' + (val % 10));
        val /= 10;
    }
    while (n > 0) {
        dst[i++] = tmp[--n];
    }
    dst[i] = '\0';
}

static void append_str(char *dst, int *pos, const char *src, int maxlen) {
    while (*src && *pos < maxlen - 1) {
        dst[(*pos)++] = *src++;
    }
    dst[*pos] = '\0';
}

/* ===================== EŞYA BOYUT VE ÇAKIŞMA ===================== */
static void item_size(const Item *it, int *w, int *h) {
    if (it->rot & 1u) {
        *w = it->base_h;
        *h = it->base_w;
    } else {
        *w = it->base_w;
        *h = it->base_h;
    }
}

static int item_rects(const Item *it, Rect out[2]) {
    int w, h;
    item_size(it, &w, &h);
    if (it->kind == IT_SOFA) {
        /* 72x48 (veya 48x72) L-şekli: 2 gerçek çarpışma kutusu */
        const int d = 22;
        const int wing = 24;
        switch (it->rot & 3u) {
            case 0:
                out[0].x = it->x; out[0].y = it->y; out[0].w = (uint8_t)w; out[0].h = d;
                out[1].x = it->x; out[1].y = (int16_t)(it->y + d); out[1].w = wing; out[1].h = (uint8_t)(h - d);
                return 2;
            case 1:
                out[0].x = (int16_t)(it->x + w - d); out[0].y = it->y; out[0].w = d; out[0].h = (uint8_t)h;
                out[1].x = it->x; out[1].y = it->y; out[1].w = (uint8_t)(w - d); out[1].h = wing;
                return 2;
            case 2:
                out[0].x = it->x; out[0].y = (int16_t)(it->y + h - d); out[0].w = (uint8_t)w; out[0].h = d;
                out[1].x = (int16_t)(it->x + w - wing); out[1].y = it->y; out[1].w = wing; out[1].h = (uint8_t)(h - d);
                return 2;
            default:
                out[0].x = it->x; out[0].y = it->y; out[0].w = d; out[0].h = (uint8_t)h;
                out[1].x = (int16_t)(it->x + d); out[1].y = (int16_t)(it->y + h - wing); out[1].w = (uint8_t)(w - d); out[1].h = wing;
                return 2;
        }
    }
    out[0].x = it->x;
    out[0].y = it->y;
    out[0].w = (uint8_t)w;
    out[0].h = (uint8_t)h;
    return 1;
}

static int rects_overlap(const Rect *a, const Rect *b, int pad) {
    if (a->x + a->w + pad <= b->x) return 0;
    if (b->x + b->w + pad <= a->x) return 0;
    if (a->y + a->h + pad <= b->y) return 0;
    if (b->y + b->h + pad <= a->y) return 0;
    return 1;
}

static int items_overlap(const Item *a, const Item *b) {
    Rect ra[2], rb[2];
    int na, nb, i, j;
    if (a->layer == 0 || b->layer == 0) return 0;
    na = item_rects(a, ra);
    nb = item_rects(b, rb);
    for (i = 0; i < na; i++) {
        for (j = 0; j < nb; j++) {
            if (rects_overlap(&ra[i], &rb[j], 0)) return 1;
        }
    }
    return 0;
}

static void clamp_item(Item *it) {
    int w, h;
    item_size(it, &w, &h);
    it->x = (int16_t)clamp_i(it->x, 0, ROOM_W - w);
    it->y = (int16_t)clamp_i(it->y, 0, ROOM_H - h);
}

static void recompute_conflicts(void) {
    int i, j;
    for (i = 0; i < NUM_ITEMS; i++) conflict_flags[i] = 0;
    for (i = 0; i < NUM_ITEMS; i++) {
        if (items[i].layer == 0) continue;
        for (j = i + 1; j < NUM_ITEMS; j++) {
            if (items[j].layer == 0) continue;
            if (items_overlap(&items[i], &items[j])) {
                conflict_flags[i] = 1;
                conflict_flags[j] = 1;
            }
        }
    }
}

static int point_hits_solid(int px, int py, int pad) {
    Rect pr;
    int i, j, nr;
    Rect rr[2];
    pr.x = (int16_t)px;
    pr.y = (int16_t)py;
    pr.w = 1;
    pr.h = 1;
    for (i = 0; i < NUM_ITEMS; i++) {
        if (items[i].layer == 0) continue;
        nr = item_rects(&items[i], rr);
        for (j = 0; j < nr; j++) {
            if (rects_overlap(&pr, &rr[j], pad)) return 1;
        }
    }
    return 0;
}

/* ===================== KÖPEK YAPAY ZEKASI ===================== */
static void show_toast(const char *msg, uint8_t color, uint8_t frames) {
    toast_text = msg;
    toast_color = color;
    toast_timer = frames;
}

static void dog_pick_spot(int avoid_x, int avoid_y, int far_mode) {
    int best_x = dog.x, best_y = dog.y;
    int best_score = -1;
    int k;
    for (k = 0; k < 18; k++) {
        int cx = rng_range(8, ROOM_W - 10);
        int cy = rng_range(8, ROOM_H - 10);
        int dx, dy, dist;
        if (point_hits_solid(cx, cy, 5)) continue;
        if (!far_mode) {
            dog.tx = (int16_t)cx;
            dog.ty = (int16_t)cy;
            return;
        }
        dx = cx - avoid_x;
        dy = cy - avoid_y;
        dist = dx * dx + dy * dy;
        if (dist > best_score) {
            best_score = dist;
            best_x = cx;
            best_y = cy;
        }
    }
    dog.tx = (int16_t)best_x;
    dog.ty = (int16_t)best_y;
}

static void dog_scare_from(const Item *it) {
    int w, h, cx, cy;
    item_size(it, &w, &h);
    cx = it->x + (w >> 1);
    cy = it->y + (h >> 1);
    dog_pick_spot(cx, cy, 1);
    dog.state = DOG_FLEE;
    dog.timer = 110;
}

static void update_dog(void) {
    int dx, dy, step_x, step_y;
    int nx, ny;

    if (dog.state == DOG_FLEE) {
        dog.wag_phase = (uint8_t)(dog.wag_phase + 2);
    } else if (dog.state == DOG_WANDER) {
        if ((frame_count & 1u) == 0) dog.wag_phase++;
    } else if (dog.state == DOG_IDLE) {
        if ((frame_count & 3u) == 0) dog.wag_phase++;
    }

    if (dog.timer > 0) dog.timer--;

    if (dog.state == DOG_IDLE || dog.state == DOG_NAP) {
        /* Köpeğin üzerine eşya konduysa hemen kaçsın */
        if (point_hits_solid(dog.x, dog.y, 2)) {
            dog_pick_spot(dog.x, dog.y, 1);
            dog.state = DOG_FLEE;
            dog.timer = 90;
            return;
        }
        if (dog.timer == 0) {
            if (dog.state == DOG_IDLE && (rng_next() & 3u) == 0) {
                dog.state = DOG_NAP;
                dog.timer = (uint16_t)rng_range(140, 260);
            } else {
                dog_pick_spot(dog.x, dog.y, 0);
                dog.state = DOG_WANDER;
                dog.timer = (uint16_t)rng_range(120, 220);
            }
        }
        return;
    }

    dx = dog.tx - dog.x;
    dy = dog.ty - dog.y;
    if (abs_i(dx) <= 2 && abs_i(dy) <= 2) {
        dog.state = DOG_IDLE;
        dog.timer = (uint16_t)rng_range(80, 170);
        return;
    }

    if (dog.state == DOG_FLEE) {
        step_x = (dx > 1) ? 2 : (dx < -1) ? -2 : dx;
        step_y = (dy > 1) ? 2 : (dy < -1) ? -2 : dy;
        dog.anim++;
    } else {
        if ((frame_count & 1u) != 0) return;
        step_x = (dx > 0) ? 1 : (dx < 0) ? -1 : 0;
        step_y = (dy > 0) ? 1 : (dy < 0) ? -1 : 0;
        dog.anim++;
    }

    if (step_x != 0) dog.dir_x = (int8_t)((step_x > 0) ? 1 : -1);
    if (step_y != 0) dog.dir_y = (int8_t)((step_y > 0) ? 1 : -1);

    nx = clamp_i(dog.x + step_x, 7, ROOM_W - 8);
    ny = clamp_i(dog.y + step_y, 7, ROOM_H - 8);

    if (dog.state == DOG_FLEE || !point_hits_solid(nx, ny, 3)) {
        dog.x = (int16_t)nx;
        dog.y = (int16_t)ny;
    } else if (!point_hits_solid(nx, dog.y, 3)) {
        dog.x = (int16_t)nx;
    } else if (!point_hits_solid(dog.x, ny, 3)) {
        dog.y = (int16_t)ny;
    } else {
        dog.state = DOG_IDLE;
        dog.timer = 40;
    }

    if (dog.timer == 0) {
        dog.state = DOG_IDLE;
        dog.timer = (uint16_t)rng_range(60, 130);
    }
}

/* ===================== PALET KURULUMU ===================== */
static void init_palette(void) {
    PAL_BG[C_BG]             = RGB24(23, 28, 36);
    PAL_BG[C_HUD_BG]         = RGB24(34, 43, 54);
    PAL_BG[C_HUD_LINE]       = RGB24(64, 82, 100);
    PAL_BG[C_WHITE]          = RGB24(247, 245, 240);
    PAL_BG[C_MUTED]          = RGB24(165, 178, 190);
    PAL_BG[C_AMBER]          = RGB24(244, 186, 74);
    PAL_BG[C_OK]             = RGB24(82, 192, 126);
    PAL_BG[C_WARN]           = RGB24(230, 88, 86);
    PAL_BG[C_HUD_ALT]        = RGB24(44, 56, 70);
    PAL_BG[C_SHADOW_UI]      = RGB24(12, 16, 22);

    PAL_BG[C_FLOOR_BASE]     = RGB24(210, 170, 124);
    PAL_BG[C_FLOOR_LIGHT]    = RGB24(222, 185, 140);
    PAL_BG[C_FLOOR_SEAM]     = RGB24(186, 146, 102);
    PAL_BG[C_FLOOR_AO]       = RGB24(148, 114, 78);
    PAL_BG[C_MINT]           = RGB24(142, 209, 184);
    PAL_BG[C_MINT_DARK]      = RGB24(102, 172, 148);
    PAL_BG[C_MINT_LIGHT]     = RGB24(182, 232, 212);
    PAL_BG[C_WALL_PLASTER]   = RGB24(234, 227, 213);
    PAL_BG[C_WALL_OUT]       = RGB24(70, 82, 76);
    PAL_BG[C_GLASS_LIGHT]    = RGB24(188, 229, 246);
    PAL_BG[C_GLASS_SKY]      = RGB24(114, 186, 224);
    PAL_BG[C_FRAME_WHITE]    = RGB24(244, 242, 236);
    PAL_BG[C_BALC_TILE]      = RGB24(202, 211, 206);
    PAL_BG[C_DOOR_WOOD]      = RGB24(164, 110, 68);
    PAL_BG[C_DOORMAT]        = RGB24(142, 92, 60);
    PAL_BG[C_SUNBEAM]        = RGB24(238, 210, 168);
    PAL_BG[C_FLOOR_WARM]     = RGB24(228, 196, 152);
    PAL_BG[C_BALC_IRON]      = RGB24(74, 88, 98);

    PAL_BG[C_SOFA_DARK]      = RGB24(44, 50, 58);
    PAL_BG[C_SOFA_MID]       = RGB24(72, 80, 90);
    PAL_BG[C_SOFA_LIGHT]     = RGB24(96, 106, 118);
    PAL_BG[C_SOFA_BACK]      = RGB24(56, 64, 74);
    PAL_BG[C_PILLOW_CREAM]   = RGB24(238, 228, 210);
    PAL_BG[C_PILLOW_TERRA]   = RGB24(212, 116, 80);
    PAL_BG[C_PILLOW_MINT]    = RGB24(122, 196, 170);

    PAL_BG[C_WOOD_DARK]      = RGB24(104, 68, 42);
    PAL_BG[C_WOOD_MID]       = RGB24(148, 98, 60);
    PAL_BG[C_WOOD_LIGHT]     = RGB24(186, 130, 86);
    PAL_BG[C_CUSHION_LINEN]  = RGB24(224, 212, 192);
    PAL_BG[C_VASE]           = RGB24(242, 238, 230);
    PAL_BG[C_RUNNER]         = RGB24(126, 186, 164);

    PAL_BG[C_BERJ_GREEN]     = RGB24(44, 126, 88);
    PAL_BG[C_BERJ_GDARK]     = RGB24(30, 88, 62);
    PAL_BG[C_BERJ_CREAM]     = RGB24(244, 240, 230);
    PAL_BG[C_BERJ_CSHADE]    = RGB24(216, 210, 196);
    PAL_BG[C_BERJ_WOOD]      = RGB24(132, 86, 52);

    PAL_BG[C_TV_WHITE]       = RGB24(246, 245, 240);
    PAL_BG[C_TV_SHADE]       = RGB24(212, 208, 200);
    PAL_BG[C_TV_BLACK]       = RGB24(26, 30, 36);
    PAL_BG[C_TV_SCREEN]      = RGB24(48, 76, 96);
    PAL_BG[C_TV_WOOD]        = RGB24(194, 150, 108);

    PAL_BG[C_RUG_BASE]       = RGB24(198, 100, 70);
    PAL_BG[C_RUG_DARK]       = RGB24(152, 68, 46);
    PAL_BG[C_RUG_CREAM]      = RGB24(238, 224, 200);
    PAL_BG[C_RUG_RUST]       = RGB24(222, 138, 92);
    PAL_BG[C_RUG_OLIVE]      = RGB24(110, 146, 114);

    PAL_BG[C_LEAF_DARK]      = RGB24(34, 88, 52);
    PAL_BG[C_LEAF_MID]       = RGB24(56, 132, 76);
    PAL_BG[C_LEAF_BRIGHT]    = RGB24(102, 178, 106);
    PAL_BG[C_POT]            = RGB24(186, 92, 58);
    PAL_BG[C_ORN_RED]        = RGB24(226, 72, 72);
    PAL_BG[C_ORN_GOLD]       = RGB24(246, 200, 76);
    PAL_BG[C_ORN_CYAN]       = RGB24(92, 204, 234);
    PAL_BG[C_TRUNK]          = RGB24(92, 58, 36);

    PAL_BG[C_DOG_WHITE]      = RGB24(250, 248, 242);
    PAL_BG[C_DOG_WSHADE]     = RGB24(218, 212, 200);
    PAL_BG[C_DOG_BLACK]      = RGB24(30, 32, 38);
    PAL_BG[C_DOG_NOSE]       = RGB24(16, 18, 22);
    PAL_BG[C_DOG_PINK]       = RGB24(232, 126, 142);
    PAL_BG[C_DOG_SPARK]      = RGB24(246, 194, 82);

    PAL_BG[C_CUP]            = RGB24(244, 236, 224);
    PAL_BG[C_BOOK]           = RGB24(62, 128, 140);
    PAL_BG[C_PANEL_HI]       = RGB24(54, 72, 88);
    PAL_BG[C_SEL_CYAN]       = RGB24(108, 218, 196);
    PAL_BG[C_DARK_GLASS]     = RGB24(28, 38, 48);
    PAL_BG[C_FLOOR_DARK_OAK] = RGB24(174, 134, 92);
}

/* ===================== ODA VE MİMARİ ÇİZİMİ ===================== */
static void draw_room_shell(void) {
    int y, x, i;

    /* Parke zemin (yatay şeritler + derzler) */
    for (y = 0; y < ROOM_H; y++) {
        int plank = y / 6;
        uint8_t base = (plank & 1) ? C_FLOOR_BASE : C_FLOOR_LIGHT;
        int sy = ROOM_Y + y;
        hline(ROOM_X, ROOM_X + ROOM_W - 1, sy, base);
        if ((y % 6) == 0) {
            hline(ROOM_X, ROOM_X + ROOM_W - 1, sy, C_FLOOR_SEAM);
        }
        /* Dikey parke ek yerleri */
        for (x = ((plank * 19) % 24); x < ROOM_W; x += 24) {
            pset(ROOM_X + x, sy, C_FLOOR_SEAM);
        }
    }

    /* Sol pencereden süzülen yumuşak gün ışığı */
    for (y = 0; y < WIN_H; y++) {
        int sy = ROOM_Y + WIN_Y0 + y;
        int ray_len = 30 - abs_i(y - (WIN_H >> 1)) / 2;
        if (ray_len < 12) ray_len = 12;
        for (x = 0; x < ray_len; x++) {
            if (((x + y) & 1) == 0 && (y % 6) != 0) {
                pset(ROOM_X + x, sy, C_SUNBEAM);
            } else if (x < 18 && (y % 6) != 0) {
                pset(ROOM_X + x, sy, C_FLOOR_WARM);
            }
        }
    }

    /* Üst balkon kapısından gelen serin gün ışığı */
    for (y = 0; y < 12; y++) {
        for (x = 2; x < BALC_W - 2; x++) {
            if (((x + y) & 3) == 0 && (y % 6) != 0) {
                pset(ROOM_X + BALC_X0 + x, ROOM_Y + y, C_FLOOR_WARM);
            }
        }
    }

    /* Kapı paspası & açılış yayı (sağ alt giriş) */
    fill_rect(ROOM_X + DOOR_X0 + 2, ROOM_Y + ROOM_H - 7, DOOR_W - 4, 6, C_DOORMAT);
    stroke_rect(ROOM_X + DOOR_X0 + 2, ROOM_Y + ROOM_H - 7, DOOR_W - 4, 6, C_WOOD_DARK);
    for (i = 0; i < 12; i++) {
        int ax = ROOM_X + DOOR_X0 + i;
        int ay = ROOM_Y + ROOM_H - 1 - (18 - (i * i) / 10);
        if ((i & 1) == 0) pset(ax, ay, C_FLOOR_DARK_OAK);
    }

    /* Duvarlar (Üstte mint yeşili vurgu duvarı) */
    /* Üst duvar: dış çerçeve + mint yeşili boya */
    fill_rect(ROOM_X - 6, ROOM_Y - 8, ROOM_W + 12, 8, C_MINT);
    fill_rect(ROOM_X - 6, ROOM_Y - 8, ROOM_W + 12, 2, C_MINT_DARK);
    hline(ROOM_X, ROOM_X + ROOM_W - 1, ROOM_Y - 1, C_MINT_LIGHT);
    hline(ROOM_X - 6, ROOM_X + ROOM_W + 5, ROOM_Y - 8, C_WALL_OUT);

    /* Balkon dış cephe + sürgülü çift cam kapı */
    fill_rect(ROOM_X + BALC_X0 - 2, ROOM_Y - 8, BALC_W + 4, 8, C_FRAME_WHITE);
    fill_rect(ROOM_X + BALC_X0, ROOM_Y - 8, BALC_W, 4, C_GLASS_SKY);
    fill_rect(ROOM_X + BALC_X0, ROOM_Y - 4, BALC_W, 2, C_BALC_TILE);
    hline(ROOM_X + BALC_X0, ROOM_X + BALC_X0 + BALC_W - 1, ROOM_Y - 6, C_BALC_IRON);
    /* Balkon cam kanatları */
    fill_rect(ROOM_X + BALC_X0 + 1, ROOM_Y - 2, BALC_W / 2 - 2, 2, C_GLASS_LIGHT);
    fill_rect(ROOM_X + BALC_X0 + BALC_W / 2 + 1, ROOM_Y - 2, BALC_W / 2 - 2, 2, C_GLASS_LIGHT);
    vline(ROOM_X + BALC_X0 + BALC_W / 2, ROOM_Y - 7, ROOM_Y - 1, C_FRAME_WHITE);
    /* Küçük balkon saksı detayı */
    fill_rect(ROOM_X + BALC_X0 + 3, ROOM_Y - 5, 4, 2, C_LEAF_MID);
    fill_rect(ROOM_X + BALC_X0 + BALC_W - 7, ROOM_Y - 5, 4, 2, C_LEAF_BRIGHT);

    /* Sol duvar (krem/mint) + Pencere */
    fill_rect(ROOM_X - 6, ROOM_Y, 6, ROOM_H, C_WALL_PLASTER);
    vline(ROOM_X - 6, ROOM_Y - 8, ROOM_Y + ROOM_H + 5, C_WALL_OUT);
    vline(ROOM_X - 1, ROOM_Y, ROOM_Y + ROOM_H - 1, C_MINT_DARK);
    /* Pencere camı & kayıtları */
    fill_rect(ROOM_X - 5, ROOM_Y + WIN_Y0, 5, WIN_H, C_FRAME_WHITE);
    fill_rect(ROOM_X - 4, ROOM_Y + WIN_Y0 + 1, 3, WIN_H - 2, C_GLASS_LIGHT);
    fill_rect(ROOM_X - 4, ROOM_Y + WIN_Y0 + 1, 1, WIN_H - 2, C_GLASS_SKY);
    hline(ROOM_X - 5, ROOM_X - 1, ROOM_Y + WIN_Y0 + WIN_H / 3, C_FRAME_WHITE);
    hline(ROOM_X - 5, ROOM_X - 1, ROOM_Y + WIN_Y0 + (WIN_H * 2) / 3, C_FRAME_WHITE);

    /* Sağ duvar */
    fill_rect(ROOM_X + ROOM_W, ROOM_Y, 6, ROOM_H, C_WALL_PLASTER);
    vline(ROOM_X + ROOM_W, ROOM_Y, ROOM_Y + ROOM_H - 1, C_MINT_DARK);
    vline(ROOM_X + ROOM_W + 5, ROOM_Y - 8, ROOM_Y + ROOM_H + 5, C_WALL_OUT);

    /* Alt duvar + Giriş Kapısı */
    fill_rect(ROOM_X - 6, ROOM_Y + ROOM_H, ROOM_W + 12, 6, C_WALL_PLASTER);
    hline(ROOM_X, ROOM_X + ROOM_W - 1, ROOM_Y + ROOM_H, C_MINT_DARK);
    hline(ROOM_X - 6, ROOM_X + ROOM_W + 5, ROOM_Y + ROOM_H + 5, C_WALL_OUT);
    /* Kapı eşiği */
    fill_rect(ROOM_X + DOOR_X0, ROOM_Y + ROOM_H, DOOR_W, 5, C_DOOR_WOOD);
    hline(ROOM_X + DOOR_X0, ROOM_X + DOOR_X0 + DOOR_W - 1, ROOM_Y + ROOM_H + 2, C_WOOD_LIGHT);

    /* Sol kenar 4m cetvel & 1m çentikler */
    vline(16, ROOM_Y, ROOM_Y + ROOM_H, C_HUD_LINE);
    for (i = 0; i <= 4; i++) {
        int ty = ROOM_Y + i * 30;
        hline(14, 18, ty, C_MUTED);
    }
    draw_text(2, ROOM_Y + 56, "4m", C_MUTED);

    /* Üst küçük etiketler: Balkon / Pencere */
    draw_text(ROOM_X + BALC_X0 + 8, ROOM_Y - 15, "BALKON", C_GLASS_LIGHT);
}

/* ===================== EŞYA ÇİZİM FONKSİYONLARI ===================== */

/* Terracotta desenli halı */
static void draw_rug(int sx, int sy, int w, int h, uint8_t hi) {
    int i, j;
    fill_rect(sx, sy, w, h, C_RUG_BASE);
    stroke_rect(sx, sy, w, h, C_RUG_DARK);
    stroke_rect(sx + 2, sy + 2, w - 4, h - 4, C_RUG_CREAM);
    stroke_rect(sx + 4, sy + 4, w - 8, h - 8, C_RUG_RUST);

    /* Geometrik kilim baklava motifi */
    for (j = 10; j < h - 10; j += 12) {
        for (i = 10; i < w - 10; i += 14) {
            int cx = sx + i;
            int cy = sy + j;
            pset(cx, cy - 3, C_RUG_CREAM);
            hline(cx - 1, cx + 1, cy - 2, C_RUG_CREAM);
            hline(cx - 2, cx + 2, cy - 1, C_RUG_CREAM);
            hline(cx - 3, cx + 3, cy,     C_RUG_CREAM);
            hline(cx - 2, cx + 2, cy + 1, C_RUG_CREAM);
            hline(cx - 1, cx + 1, cy + 2, C_RUG_CREAM);
            pset(cx, cy + 3, C_RUG_CREAM);
            pset(cx, cy, C_RUG_OLIVE);
            pset(cx - 1, cy, C_RUG_RUST);
            pset(cx + 1, cy, C_RUG_RUST);
        }
    }

    /* Kısa kenar saçakları */
    if (w >= h) {
        for (j = 2; j < h - 2; j += 3) {
            pset(sx - 1, sy + j, C_RUG_CREAM);
            pset(sx + w, sy + j, C_RUG_CREAM);
        }
    } else {
        for (i = 2; i < w - 2; i += 3) {
            pset(sx + i, sy - 1, C_RUG_CREAM);
            pset(sx + i, sy + h, C_RUG_CREAM);
        }
    }

    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/*
 * Yeşil-beyaz çizgili berjer koltuk çizimi.
 * rot: 0=sırt üstte, 1=sağda, 2=altta, 3=solda
 * hi : vurgu rengi (0=yok)
 */
static void draw_chair(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
    int i, j;
    uint8_t r = (uint8_t)(rot & 3u);
    int inner_x, inner_y, inner_w, inner_h;

    /* Hafif zemin gölgesi */
    fill_rect(sx + 2, sy + 2, w - 1, h - 1, C_FLOOR_AO);

    /* Ahşap kolçaklar / gövde çerçevesi */
    fill_rect(sx, sy, w, h, C_BERJ_WOOD);
    stroke_rect(sx, sy, w, h, C_SOFA_DARK);

    /* Oturma minderi alanı */
    inner_x = sx + 2;
    inner_y = sy + 2;
    inner_w = w - 4;
    inner_h = h - 4;

    /* Yeşil-beyaz dikey veya yatay çizgili döşeme */
    for (j = 0; j < inner_h; j++) {
        for (i = 0; i < inner_w; i++) {
            int stripe = ((r & 1u) ? (j / 2) : (i / 2)) & 1;
            uint8_t col = stripe ? C_BERJ_CREAM : C_BERJ_GREEN;
            if (j == inner_h - 1 || i == inner_w - 1) {
                col = stripe ? C_BERJ_CSHADE : C_BERJ_GDARK;
            }
            pset(inner_x + i, inner_y + j, col);
        }
    }

    /* Sırtlık şeridi (rot yönüne göre) */
    switch (r) {
        case 0:
            fill_rect(sx + 1, sy + 1, w - 2, 5, C_BERJ_GDARK);
            for (i = 2; i < w - 2; i += 4) {
                fill_rect(sx + i, sy + 1, 2, 5, C_BERJ_CREAM);
            }
            hline(sx + 2, sx + w - 3, sy + 6, C_BERJ_WOOD);
            /* Ön kırlent detayı */
            fill_rect(sx + w / 2 - 3, sy + h / 2 - 2, 6, 5, C_BERJ_CSHADE);
            fill_rect(sx + w / 2 - 2, sy + h / 2 - 1, 4, 3, C_BERJ_CREAM);
            break;
        case 1:
            fill_rect(sx + w - 6, sy + 1, 5, h - 2, C_BERJ_GDARK);
            for (j = 2; j < h - 2; j += 4) {
                fill_rect(sx + w - 6, sy + j, 5, 2, C_BERJ_CREAM);
            }
            vline(sx + w - 7, sy + 2, sy + h - 3, C_BERJ_WOOD);
            fill_rect(sx + w / 2 - 3, sy + h / 2 - 2, 6, 5, C_BERJ_CSHADE);
            fill_rect(sx + w / 2 - 2, sy + h / 2 - 1, 4, 3, C_BERJ_CREAM);
            break;
        case 2:
            fill_rect(sx + 1, sy + h - 6, w - 2, 5, C_BERJ_GDARK);
            for (i = 2; i < w - 2; i += 4) {
                fill_rect(sx + i, sy + h - 6, 2, 5, C_BERJ_CREAM);
            }
            hline(sx + 2, sx + w - 3, sy + h - 7, C_BERJ_WOOD);
            fill_rect(sx + w / 2 - 3, sy + h / 2 - 2, 6, 5, C_BERJ_CSHADE);
            fill_rect(sx + w / 2 - 2, sy + h / 2 - 1, 4, 3, C_BERJ_CREAM);
            break;
        default:
            fill_rect(sx + 1, sy + 1, 5, h - 2, C_BERJ_GDARK);
            for (j = 2; j < h - 2; j += 4) {
                fill_rect(sx + 1, sy + j, 5, 2, C_BERJ_CREAM);
            }
            vline(sx + 6, sy + 2, sy + h - 3, C_BERJ_WOOD);
            fill_rect(sx + w / 2 - 3, sy + h / 2 - 2, 6, 5, C_BERJ_CSHADE);
            fill_rect(sx + w / 2 - 2, sy + h / 2 - 1, 4, 3, C_BERJ_CREAM);
            break;
    }

    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/* L-Köşe Koltuk (antrasit + renkli kırlentler) */
static void draw_sofa(const Item *it, uint8_t hi) {
    Rect r[2];
    int i;
    int sx = ROOM_X + it->x;
    int sy = ROOM_Y + it->y;
    int w, h;
    uint8_t rot = (uint8_t)(it->rot & 3u);

    item_size(it, &w, &h);
    item_rects(it, r);

    /* Gölgeler */
    for (i = 0; i < 2; i++) {
        fill_rect(ROOM_X + r[i].x + 2, ROOM_Y + r[i].y + 2, r[i].w, r[i].h, C_FLOOR_AO);
    }
    /* Ana gövde */
    for (i = 0; i < 2; i++) {
        fill_rect(ROOM_X + r[i].x, ROOM_Y + r[i].y, r[i].w, r[i].h, C_SOFA_MID);
        stroke_rect(ROOM_X + r[i].x, ROOM_Y + r[i].y, r[i].w, r[i].h, C_SOFA_DARK);
    }

    /* Sırtlık, oturma dikişleri ve kırlentler */
    switch (rot) {
        case 0:
            fill_rect(sx + 1, sy + 1, w - 2, 6, C_SOFA_BACK);
            fill_rect(sx + 1, sy + 1, 5, h - 2, C_SOFA_BACK);
            fill_rect(sx + 6, sy + 8, w - 10, 11, C_SOFA_LIGHT);
            vline(sx + 26, sy + 8, sy + 19, C_SOFA_DARK);
            vline(sx + 48, sy + 8, sy + 19, C_SOFA_DARK);
            fill_rect(sx + 7, sy + 21, 15, h - 24, C_SOFA_LIGHT);
            /* Kırlentler */
            fill_rect(sx + 9, sy + 8, 6, 5, C_PILLOW_TERRA);
            fill_rect(sx + 29, sy + 8, 6, 5, C_PILLOW_CREAM);
            fill_rect(sx + 56, sy + 8, 6, 5, C_PILLOW_MINT);
            break;
        case 1:
            fill_rect(sx + w - 7, sy + 1, 6, h - 2, C_SOFA_BACK);
            fill_rect(sx + 1, sy + 1, w - 2, 5, C_SOFA_BACK);
            fill_rect(sx + w - 20, sy + 7, 12, h - 10, C_SOFA_LIGHT);
            hline(sx + w - 20, sx + w - 8, sy + 26, C_SOFA_DARK);
            hline(sx + w - 20, sx + w - 8, sy + 48, C_SOFA_DARK);
            fill_rect(sx + 3, sy + 7, w - 24, 15, C_SOFA_LIGHT);
            fill_rect(sx + w - 14, sy + 9, 5, 6, C_PILLOW_TERRA);
            fill_rect(sx + w - 14, sy + 29, 5, 6, C_PILLOW_CREAM);
            fill_rect(sx + w - 14, sy + 56, 5, 6, C_PILLOW_MINT);
            break;
        case 2:
            fill_rect(sx + 1, sy + h - 7, w - 2, 6, C_SOFA_BACK);
            fill_rect(sx + w - 6, sy + 1, 5, h - 2, C_SOFA_BACK);
            fill_rect(sx + 4, sy + h - 19, w - 10, 11, C_SOFA_LIGHT);
            vline(sx + 24, sy + h - 20, sy + h - 8, C_SOFA_DARK);
            vline(sx + 46, sy + h - 20, sy + h - 8, C_SOFA_DARK);
            fill_rect(sx + w - 22, sy + 3, 15, h - 23, C_SOFA_LIGHT);
            fill_rect(sx + 8, sy + h - 14, 6, 5, C_PILLOW_MINT);
            fill_rect(sx + 32, sy + h - 14, 6, 5, C_PILLOW_CREAM);
            fill_rect(sx + w - 16, sy + h - 14, 6, 5, C_PILLOW_TERRA);
            break;
        default:
            fill_rect(sx + 1, sy + 1, 6, h - 2, C_SOFA_BACK);
            fill_rect(sx + 1, sy + h - 6, w - 2, 5, C_SOFA_BACK);
            fill_rect(sx + 8, sy + 3, 12, h - 10, C_SOFA_LIGHT);
            hline(sx + 8, sx + 20, sy + 24, C_SOFA_DARK);
            hline(sx + 8, sx + 20, sy + 46, C_SOFA_DARK);
            fill_rect(sx + 21, sy + h - 22, w - 24, 15, C_SOFA_LIGHT);
            fill_rect(sx + 9, sy + 8, 5, 6, C_PILLOW_TERRA);
            fill_rect(sx + 9, sy + 30, 5, 6, C_PILLOW_CREAM);
            fill_rect(sx + 9, sy + h - 16, 5, 6, C_PILLOW_MINT);
            break;
    }

    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/* Yemek takımı: 1 masa + 1 bank + 4 sandalye (tek parça hareket eder) */
static void draw_dining_chair_mini(int x, int y, int w, int h, uint8_t orient) {
    fill_rect(x + 1, y + 1, w, h, C_FLOOR_AO);
    fill_rect(x, y, w, h, C_WOOD_DARK);
    fill_rect(x + 1, y + 1, w - 2, h - 2, C_CUSHION_LINEN);
    if (orient == 0) hline(x, x + w - 1, y, C_WOOD_MID);           /* üst arkalık */
    else if (orient == 1) vline(x + w - 1, y, y + h - 1, C_WOOD_MID); /* sağ arkalık */
    else if (orient == 2) hline(x, x + w - 1, y + h - 1, C_WOOD_MID); /* alt arkalık */
    else vline(x, y, y + h - 1, C_WOOD_MID);                          /* sol arkalık */
}

static void draw_dining_set(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
    uint8_t r = (uint8_t)(rot & 3u);
    int tx, ty, tw, th;

    if ((r & 1u) == 0) {
        /* Yatay masa (160x85 cm ölçekli) */
        tw = w - 14;
        th = h - 18;
        tx = sx + 7;
        ty = sy + 9;

        if (r == 0) {
            /* Üstte 2 sandalye, altta 1 bank, sağ/sol uçta 1'er sandalye */
            draw_dining_chair_mini(tx + 4, ty - 8, 8, 7, 0);
            draw_dining_chair_mini(tx + tw - 12, ty - 8, 8, 7, 0);
            /* Bank */
            fill_rect(tx + 4, ty + th + 3, tw - 6, 6, C_FLOOR_AO);
            fill_rect(tx + 3, ty + th + 2, tw - 6, 6, C_WOOD_DARK);
            fill_rect(tx + 4, ty + th + 3, tw - 8, 4, C_CUSHION_LINEN);
        } else {
            /* Altta 2 sandalye, üstte 1 bank */
            draw_dining_chair_mini(tx + 4, ty + th + 1, 8, 7, 2);
            draw_dining_chair_mini(tx + tw - 12, ty + th + 1, 8, 7, 2);
            fill_rect(tx + 4, ty - 7, tw - 6, 6, C_FLOOR_AO);
            fill_rect(tx + 3, ty - 8, tw - 6, 6, C_WOOD_DARK);
            fill_rect(tx + 4, ty - 7, tw - 8, 4, C_CUSHION_LINEN);
        }
        draw_dining_chair_mini(tx - 7, ty + th / 2 - 4, 7, 8, 3);
        draw_dining_chair_mini(tx + tw, ty + th / 2 - 4, 7, 8, 1);

        /* Masa gölgesi + ahşap yüzey */
        fill_rect(tx + 2, ty + 2, tw, th, C_FLOOR_AO);
        fill_rect(tx, ty, tw, th, C_WOOD_MID);
        stroke_rect(tx, ty, tw, th, C_WOOD_DARK);
        hline(tx + 2, tx + tw - 3, ty + 3, C_WOOD_LIGHT);
        hline(tx + 2, tx + tw - 3, ty + th - 4, C_WOOD_LIGHT);
        /* Mint runner + seramik vazo */
        fill_rect(tx + 3, ty + th / 2 - 3, tw - 6, 6, C_RUNNER);
        fill_disc(tx + tw / 2, ty + th / 2, 3, C_VASE);
        pset(tx + tw / 2, ty + th / 2, C_LEAF_BRIGHT);
    } else {
        /* Dikey masa */
        tw = w - 18;
        th = h - 14;
        tx = sx + 9;
        ty = sy + 7;

        if (r == 1) {
            draw_dining_chair_mini(tx + tw + 1, ty + 4, 7, 8, 1);
            draw_dining_chair_mini(tx + tw + 1, ty + th - 12, 7, 8, 1);
            fill_rect(tx - 7, ty + 4, 6, th - 6, C_FLOOR_AO);
            fill_rect(tx - 8, ty + 3, 6, th - 6, C_WOOD_DARK);
            fill_rect(tx - 7, ty + 4, 4, th - 8, C_CUSHION_LINEN);
        } else {
            draw_dining_chair_mini(tx - 8, ty + 4, 7, 8, 3);
            draw_dining_chair_mini(tx - 8, ty + th - 12, 7, 8, 3);
            fill_rect(tx + tw + 3, ty + 4, 6, th - 6, C_FLOOR_AO);
            fill_rect(tx + tw + 2, ty + 3, 6, th - 6, C_WOOD_DARK);
            fill_rect(tx + tw + 3, ty + 4, 4, th - 8, C_CUSHION_LINEN);
        }
        draw_dining_chair_mini(tx + tw / 2 - 4, ty - 7, 8, 7, 0);
        draw_dining_chair_mini(tx + tw / 2 - 4, ty + th, 8, 7, 2);

        fill_rect(tx + 2, ty + 2, tw, th, C_FLOOR_AO);
        fill_rect(tx, ty, tw, th, C_WOOD_MID);
        stroke_rect(tx, ty, tw, th, C_WOOD_DARK);
        vline(tx + 3, ty + 2, ty + th - 3, C_WOOD_LIGHT);
        vline(tx + tw - 4, ty + 2, ty + th - 3, C_WOOD_LIGHT);
        fill_rect(tx + tw / 2 - 3, ty + 3, 6, th - 6, C_RUNNER);
        fill_disc(tx + tw / 2, ty + th / 2, 3, C_VASE);
        pset(tx + tw / 2, ty + th / 2, C_LEAF_BRIGHT);
    }

    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/* Beyaz TV Ünitesi + düz ekran TV */
static void draw_tv_unit(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
    uint8_t r = (uint8_t)(rot & 3u);
    fill_rect(sx + 2, sy + 2, w, h, C_FLOOR_AO);
    fill_rect(sx, sy, w, h, C_TV_WHITE);
    stroke_rect(sx, sy, w, h, C_SOFA_DARK);

    if ((r & 1u) == 0) {
        /* Ahşap kapak çıtaları */
        vline(sx + w / 3, sy + 1, sy + h - 2, C_TV_WOOD);
        vline(sx + (w * 2) / 3, sy + 1, sy + h - 2, C_TV_WOOD);
        hline(sx + 1, sx + w - 2, (r == 0) ? sy + h - 2 : sy + 1, C_TV_SHADE);
        /* TV paneli */
        fill_rect(sx + 8, sy + h / 2 - 2, w - 16, 4, C_TV_BLACK);
        hline(sx + 10, sx + w - 12, sy + h / 2 - 1, C_TV_SCREEN);
        pset(sx + w - 10, (r == 0) ? sy + h - 3 : sy + 2, C_OK);
    } else {
        hline(sx + 1, sx + w - 2, sy + h / 3, C_TV_WOOD);
        hline(sx + 1, sx + w - 2, sy + (h * 2) / 3, C_TV_WOOD);
        vline((r == 1) ? sx + 1 : sx + w - 2, sy + 1, sy + h - 2, C_TV_SHADE);
        fill_rect(sx + w / 2 - 2, sy + 8, 4, h - 16, C_TV_BLACK);
        vline(sx + w / 2 - 1, sy + 10, sy + h - 12, C_TV_SCREEN);
        pset((r == 1) ? sx + 2 : sx + w - 3, sy + h - 10, C_OK);
    }

    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/* Orta sehpa (kahve fincanı & kitap detayı) */
static void draw_coffee_table(int sx, int sy, int w, int h, uint8_t hi) {
    fill_rect(sx + 2, sy + 2, w, h, C_FLOOR_AO);
    fill_rect(sx, sy, w, h, C_WOOD_LIGHT);
    stroke_rect(sx, sy, w, h, C_WOOD_DARK);
    hline(sx + 2, sx + w - 3, sy + 2, C_WOOD_MID);
    hline(sx + 2, sx + w - 3, sy + h - 3, C_WOOD_MID);
    /* Kitap */
    fill_rect(sx + 4, sy + 4, (w >= h) ? 7 : 6, (w >= h) ? 6 : 8, C_BOOK);
    hline(sx + 5, sx + 8, sy + 6, C_WHITE);
    /* Kahve fincanı */
    fill_disc(sx + w - 6, sy + h / 2, 2, C_CUP);
    pset(sx + w - 6, sy + h / 2, C_WOOD_DARK);
    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/* Yılbaşı ağacı (yanıp sönen süsler!) */
static void draw_tree(int sx, int sy, int w, int h, uint8_t hi) {
    int cx = sx + w / 2;
    int cy = sy + h / 2;
    int phase = (frame_count >> 4) & 3u;
    uint8_t c1 = (phase == 0) ? C_ORN_GOLD : C_ORN_RED;
    uint8_t c2 = (phase == 1) ? C_ORN_CYAN : C_ORN_GOLD;
    uint8_t c3 = (phase == 2) ? C_WHITE    : C_ORN_CYAN;

    fill_disc(cx + 2, cy + 2, 10, C_FLOOR_AO);
    fill_disc(cx, cy, 11, C_LEAF_DARK);
    fill_disc(cx, cy, 8, C_LEAF_MID);
    fill_disc(cx, cy, 5, C_LEAF_BRIGHT);

    /* Çam dalı uçları */
    fill_rect(cx - 12, cy - 1, 24, 2, C_LEAF_DARK);
    fill_rect(cx - 1, cy - 12, 2, 24, C_LEAF_DARK);
    pset(cx - 9, cy - 8, C_LEAF_MID);
    pset(cx + 9, cy - 8, C_LEAF_MID);
    pset(cx - 9, cy + 8, C_LEAF_MID);
    pset(cx + 9, cy + 8, C_LEAF_MID);

    /* Süs topları */
    fill_rect(cx - 6, cy - 5, 2, 2, c1);
    fill_rect(cx + 4, cy - 4, 2, 2, c2);
    fill_rect(cx - 5, cy + 4, 2, 2, c3);
    fill_rect(cx + 4, cy + 5, 2, 2, C_ORN_RED);
    fill_rect(cx - 1, cy - 8, 2, 2, C_ORN_GOLD);
    fill_rect(cx + 1, cy + 7, 2, 2, c2);

    /* Altın yıldız */
    hline(cx - 2, cx + 2, cy, C_ORN_GOLD);
    vline(cx, cy - 2, cy + 2, C_ORN_GOLD);
    pset(cx, cy, C_WHITE);

    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

/* Saksı bitkisi */
static void draw_plant(int sx, int sy, int w, int h, uint8_t hi) {
    int cx = sx + w / 2;
    int cy = sy + h / 2;
    fill_disc(cx + 1, cy + 1, 5, C_FLOOR_AO);
    fill_disc(cx, cy, 4, C_POT);
    fill_disc(cx, cy, 3, C_TRUNK);
    /* Yaprak kümesi */
    fill_disc(cx - 3, cy - 2, 2, C_LEAF_DARK);
    fill_disc(cx + 3, cy - 1, 2, C_LEAF_MID);
    fill_disc(cx - 1, cy + 3, 2, C_LEAF_MID);
    fill_disc(cx + 2, cy + 2, 2, C_LEAF_DARK);
    fill_disc(cx, cy - 1, 2, C_LEAF_BRIGHT);
    pset(cx - 3, cy - 3, C_LEAF_BRIGHT);
    pset(cx + 3, cy - 2, C_LEAF_BRIGHT);
    if (hi) draw_brackets(sx - 1, sy - 1, w + 2, h + 2, hi);
}

static void draw_item(int idx) {
    const Item *it = &items[idx];
    int sx = ROOM_X + it->x;
    int sy = ROOM_Y + it->y;
    int w, h;
    uint8_t hi = 0;

    if (idx == IT_RUG && !show_rug) return;

    item_size(it, &w, &h);
    if (conflict_flags[idx]) {
        hi = C_WARN;
    } else if (placed_flash[idx] > 0) {
        hi = C_OK;
    } else if (idx == sel_idx && !in_title) {
        hi = grabbed ? C_AMBER : ((frame_count & 16u) ? C_SEL_CYAN : C_WHITE);
    }

    switch (it->kind) {
        case IT_RUG:
            draw_rug(sx, sy, w, h, hi);
            break;
        case IT_SOFA:
            draw_sofa(it, hi);
            break;
        case IT_DINING:
            draw_dining_set(sx, sy, w, h, it->rot, hi);
            break;
        case IT_BERJER1:
        case IT_BERJER2:
            draw_chair(sx, sy, w, h, it->rot, hi);
            break;
        case IT_TV:
            draw_tv_unit(sx, sy, w, h, it->rot, hi);
            break;
        case IT_COFFEE:
            draw_coffee_table(sx, sy, w, h, hi);
            break;
        case IT_TREE:
            draw_tree(sx, sy, w, h, hi);
            break;
        case IT_PLANT1:
        case IT_PLANT2:
            draw_plant(sx, sy, w, h, hi);
            break;
        default:
            break;
    }
}

/* ===================== SİYAH-BEYAZ KÖPEK ===================== */
static void draw_dog(void) {
    int cx = ROOM_X + dog.x;
    int cy = ROOM_Y + dog.y;
    int flip = (dog.dir_x < 0) ? -1 : 1;
    int wag = ((dog.wag_phase & 3u) == 0) ? -2 : ((dog.wag_phase & 3u) == 2) ? 2 : 0;
    int step = ((dog.anim >> 2) & 1) ? 1 : -1;

    /* Gölge */
    fill_rect(cx - 4, cy + 2, 9, 3, C_FLOOR_AO);

    if (dog.state == DOG_NAP) {
        /* Kıvrılmış uyuyan siyah-beyaz köpek */
        fill_disc(cx, cy, 4, C_DOG_WHITE);
        fill_rect(cx - 3, cy - 2, 4, 3, C_DOG_BLACK);
        fill_rect(cx + 1, cy, 3, 2, C_DOG_BLACK);
        pset(cx + 2, cy - 2, C_DOG_NOSE);
        if ((frame_count & 32u) == 0) {
            draw_text(cx + 5, cy - 8, "Z", C_WHITE);
        } else {
            draw_text(cx + 6, cy - 10, "Z", C_MUTED);
        }
        return;
    }

    /* Patiler (yürürken sallanır) */
    if (dog.state == DOG_WANDER || dog.state == DOG_FLEE) {
        pset(cx - 3, cy + 3 + (step > 0 ? 1 : 0), C_DOG_BLACK);
        pset(cx + 3, cy + 3 + (step < 0 ? 1 : 0), C_DOG_WHITE);
        pset(cx - 2, cy - 3 + (step < 0 ? -1 : 0), C_DOG_WHITE);
        pset(cx + 2, cy - 3 + (step > 0 ? -1 : 0), C_DOG_BLACK);
    }

    /* Kuyruk (eşya taşınınca hızla sallanır!) */
    pset(cx - flip * 5, cy + wag / 2, C_DOG_BLACK);
    pset(cx - flip * 6, cy + wag, C_DOG_WHITE);

    /* Gövde: beyaz kürk + siyah sırt benekleri */
    fill_rect(cx - 4, cy - 2, 8, 5, C_DOG_WHITE);
    hline(cx - 3, cx + 3, cy + 3, C_DOG_WSHADE);
    fill_rect(cx - 3, cy - 2, 3, 3, C_DOG_BLACK);
    pset(cx + 1, cy + 1, C_DOG_BLACK);

    /* Pembe tasma */
    vline(cx + flip * 2, cy - 2, cy + 2, C_DOG_PINK);

    /* Kafa + sarkık siyah kulaklar + burun */
    fill_rect(cx + flip * 3 - 1, cy - 3, 4, 5, C_DOG_WHITE);
    pset(cx + flip * 3, cy - 3, C_DOG_BLACK);
    pset(cx + flip * 3, cy + 2, C_DOG_BLACK);
    pset(cx + flip * 5, cy, C_DOG_NOSE);
    pset(cx + flip * 4, cy - 1, C_DOG_NOSE);

    /* Kaçarken sevinç / heyecan çizgisi ve dil */
    if (dog.state == DOG_FLEE) {
        pset(cx + flip * 6, cy + 1, C_DOG_PINK);
        if ((frame_count & 8u) < 4u) {
            pset(cx, cy - 7, C_DOG_SPARK);
            pset(cx - 2, cy - 6, C_DOG_SPARK);
            pset(cx + 2, cy - 6, C_DOG_SPARK);
        }
    }
}

/* ===================== ARAYÜZ (HUD & MENÜ & BAŞLIK) ===================== */
static void draw_hud(void) {
    const Item *it = &items[sel_idx];
    int dw, dh, pos;
    char buf[24];
    int conflict_any = 0, i;
    const char *dog_str;
    uint8_t dog_col;

    for (i = 0; i < NUM_ITEMS; i++) {
        if (conflict_flags[i]) conflict_any = 1;
    }

    /* Üst bar */
    fill_rect(0, 0, SCR_W, 12, C_HUD_BG);
    hline(0, SCR_W - 1, 11, C_HUD_LINE);
    draw_text(5, 3, "EVİMİZ", C_MINT_LIGHT);
    draw_text(40, 3, "5x4m", C_MUTED);
    draw_text(ROOM_X + BALC_X0 + 8, 3, "BALKON", C_GLASS_LIGHT);

    /* Sağ üst: aktif düzen veya toast mesajı */
    if (toast_timer > 0) {
        int tw = text_width(toast_text);
        fill_rect(SCR_W - tw - 8, 1, tw + 6, 9, C_SHADOW_UI);
        draw_text(SCR_W - tw - 5, 3, toast_text, toast_color);
    } else {
        const char *pn = PRESET_NAMES[preset_idx];
        int pw = text_width(pn);
        draw_text(SCR_W - pw - 5, 3, pn, C_AMBER);
    }

    /* Sağ yan bilgi paneli */
    fill_rect(186, 13, 52, 133, C_HUD_BG);
    stroke_rect(186, 13, 52, 133, C_HUD_LINE);

    /* Sıra numarası (örn: 2/10) */
    pos = 0;
    {
        char nbuf[8];
        format_u(nbuf, sel_idx + 1);
        append_str(buf, &pos, nbuf, 24);
        append_str(buf, &pos, "/", 24);
        format_u(nbuf, NUM_ITEMS);
        append_str(buf, &pos, nbuf, 24);
    }
    draw_text(190, 17, buf, C_AMBER);

    /* Renk örneği */
    fill_rect(226, 17, 7, 6, it->swatch);
    stroke_rect(226, 17, 7, 6, C_WHITE);

    hline(188, 235, 25, C_HUD_LINE);

    /* Seçili eşya adı */
    draw_text(190, 29, it->line1, C_WHITE);
    draw_text(190, 37, it->line2, C_MUTED);

    /* Ölçü (cm, döndürülünce yer değiştirir) */
    dw = (it->rot & 1u) ? it->cm_h : it->cm_w;
    dh = (it->rot & 1u) ? it->cm_w : it->cm_h;
    pos = 0;
    {
        char nbuf[8];
        format_u(nbuf, dw);
        append_str(buf, &pos, nbuf, 24);
        append_str(buf, &pos, "x", 24);
        format_u(nbuf, dh);
        append_str(buf, &pos, nbuf, 24);
    }
    draw_text(190, 48, buf, C_MINT_LIGHT);
    draw_text(190, 56, "CM", C_MUTED);

    /* Açı */
    pos = 0;
    {
        char nbuf[8];
        format_u(nbuf, (it->rot & 3u) * 90);
        append_str(buf, &pos, nbuf, 24);
        append_str(buf, &pos, "\xC2\xB0", 24);
    }
    draw_text(212, 56, buf, C_WHITE);

    /* Durum rozeti */
    fill_rect(190, 67, 44, 10, conflict_flags[sel_idx] ? C_WARN : (grabbed ? C_AMBER : C_OK));
    if (conflict_flags[sel_idx]) {
        draw_text(193, 69, "ÇAKIŞMA", C_SHADOW_UI);
    } else if (grabbed) {
        draw_text(194, 69, "TAŞINIYO", C_SHADOW_UI);
    } else {
        draw_text(197, 69, "SERBEST", C_SHADOW_UI);
    }

    hline(188, 235, 81, C_HUD_LINE);

    /* Kısa kontroller */
    draw_text(190, 86, "A:TUT", C_WHITE);
    draw_text(190, 94, "B:DÖNDÜR", C_WHITE);
    draw_text(190, 102, "LR:GEÇ", C_MUTED);
    draw_text(190, 110, "SL:DÜZEN", C_MUTED);
    draw_text(190, 118, "ST:MENÜ", C_MUTED);

    hline(188, 235, 128, C_HUD_LINE);
    if (conflict_any) {
        draw_text(190, 133, "! ÇAKIŞ", C_WARN);
    } else {
        draw_text(190, 133, "DÜZEN OK", C_OK);
    }

    /* Alt durum çubuğu */
    fill_rect(0, 148, SCR_W, 12, C_HUD_BG);
    hline(0, SCR_W - 1, 148, C_HUD_LINE);
    if (grabbed) {
        draw_text(5, 151, "OK:TAŞI  A:BIRAK  B:DÖNDÜR", C_AMBER);
    } else {
        draw_text(5, 151, "OK:SEÇ  A:TUT  B:DÖN  ST:MENÜ", C_WHITE);
    }

    if (dog.state == DOG_FLEE) {
        dog_str = "KÖPEK:KAÇ";
        dog_col = C_DOG_PINK;
    } else if (dog.state == DOG_NAP) {
        dog_str = "KÖPEK:ZZZ";
        dog_col = C_MUTED;
    } else {
        dog_str = "KÖPEK:GEZ";
        dog_col = C_MINT_LIGHT;
    }
    draw_text(188, 151, dog_str, dog_col);
}

static void draw_menu_overlay(void) {
    int mx = 54, my = 32, mw = 132, mh = 96, i;
    fill_rect(mx + 3, my + 3, mw, mh, C_SHADOW_UI);
    fill_rect(mx, my, mw, mh, C_HUD_BG);
    stroke_rect(mx, my, mw, mh, C_MINT_LIGHT);
    hline(mx + 2, mx + mw - 3, my + 16, C_HUD_LINE);
    draw_text(mx + 36, my + 6, "MENÜ", C_AMBER);

    for (i = 0; i < MENU_COUNT; i++) {
        int ly = my + 22 + i * 11;
        if (i == menu_idx) {
            fill_rect(mx + 6, ly - 2, mw - 12, 10, C_PANEL_HI);
            draw_text(mx + 10, ly, ">", C_AMBER);
        }
        draw_text(mx + 18, ly, MENU_LABELS[i], (i == menu_idx) ? C_WHITE : C_MUTED);
    }
}

static void draw_title_overlay(void) {
    int bx = 42, by = 38, bw = 156, bh = 84;
    fill_rect(bx + 4, by + 4, bw, bh, C_SHADOW_UI);
    fill_rect(bx, by, bw, bh, C_HUD_BG);
    stroke_rect(bx, by, bw, bh, C_MINT_LIGHT);
    stroke_rect(bx + 3, by + 3, bw - 6, bh - 6, C_HUD_LINE);

    draw_text_2x(bx + 48, by + 15, "EVİMİZ", C_MINT_LIGHT, C_SHADOW_UI);
    draw_text(bx + 26, by + 36, "5x4m SALON DÜZENLEME", C_WHITE);
    hline(bx + 18, bx + bw - 19, by + 47, C_HUD_LINE);
    draw_text(bx + 18, by + 54, "MİNT DUVAR  TERRACOTTA", C_MUTED);
    if ((frame_count & 31u) < 22u) {
        draw_text(bx + 28, by + 67, "[START / A] BAŞLA", C_AMBER);
    }
}

/* ===================== HAZIR DÜZEN YÜKLEME ===================== */
static void apply_preset(uint8_t idx) {
    int i;
    preset_idx = (uint8_t)(idx % 3u);
    for (i = 0; i < NUM_ITEMS; i++) {
        items[i].x = PRESETS[preset_idx][i].x;
        items[i].y = PRESETS[preset_idx][i].y;
        items[i].rot = PRESETS[preset_idx][i].rot;
        clamp_item(&items[i]);
    }
    grabbed = 0;
    recompute_conflicts();
    dog_scare_from(&items[IT_SOFA]);
    show_toast(PRESET_NAMES[preset_idx], C_AMBER, 90);
}

/* D-Pad ile belirtilen yöndeki en yakın eşyayı seç */
static void select_nearest(int dir_x, int dir_y) {
    int cur_w, cur_h, cur_cx, cur_cy;
    int best = -1, best_score = 0x7FFFFFFF;
    int i;

    item_size(&items[sel_idx], &cur_w, &cur_h);
    cur_cx = items[sel_idx].x + (cur_w >> 1);
    cur_cy = items[sel_idx].y + (cur_h >> 1);

    for (i = 0; i < NUM_ITEMS; i++) {
        int iw, ih, icx, icy, dx, dy, primary, cross, score;
        if (i == sel_idx) continue;
        if (i == IT_RUG && !show_rug) continue;
        item_size(&items[i], &iw, &ih);
        icx = items[i].x + (iw >> 1);
        icy = items[i].y + (ih >> 1);
        dx = icx - cur_cx;
        dy = icy - cur_cy;
        primary = dx * dir_x + dy * dir_y;
        if (primary <= 0) continue;
        cross = abs_i(dx * dir_y - dy * dir_x);
        score = primary + cross * 2;
        if (score < best_score) {
            best_score = score;
            best = i;
        }
    }
    if (best >= 0) {
        sel_idx = (uint8_t)best;
    } else {
        int step = (dir_x + dir_y >= 0) ? 1 : -1;
        sel_idx = (uint8_t)((sel_idx + step + NUM_ITEMS) % NUM_ITEMS);
        if (sel_idx == IT_RUG && !show_rug) {
            sel_idx = (uint8_t)((sel_idx + step + NUM_ITEMS) % NUM_ITEMS);
        }
    }
}

/* ===================== GİRİŞ İŞLEME ===================== */
static void handle_input(void) {
    uint16_t cur = (uint16_t)((~REG_KEYINPUT) & KEY_MASK);
    uint16_t pressed = (uint16_t)(cur & ~prev_keys);
    prev_keys = cur;

    if (in_title) {
        if (pressed & (KEY_START | KEY_A)) {
            in_title = 0;
            show_toast("HOŞ GELDİN", C_MINT_LIGHT, 80);
        }
        return;
    }

    if (menu_open) {
        if (pressed & (KEY_START | KEY_B)) {
            menu_open = 0;
            return;
        }
        if (pressed & KEY_UP) {
            menu_idx = (uint8_t)((menu_idx + MENU_COUNT - 1) % MENU_COUNT);
        } else if (pressed & KEY_DOWN) {
            menu_idx = (uint8_t)((menu_idx + 1) % MENU_COUNT);
        } else if (pressed & KEY_A) {
            switch (menu_idx) {
                case 0:
                    menu_open = 0;
                    break;
                case 1:
                    apply_preset(0);
                    menu_open = 0;
                    break;
                case 2:
                    apply_preset(1);
                    menu_open = 0;
                    break;
                case 3:
                    apply_preset(2);
                    menu_open = 0;
                    break;
                case 4:
                    show_rug ^= 1u;
                    if (!show_rug && sel_idx == IT_RUG) sel_idx = IT_SOFA;
                    show_toast(show_rug ? "HALI AÇIK" : "HALI GİZLİ", C_MINT_LIGHT, 70);
                    menu_open = 0;
                    break;
                case 5:
                    menu_open = 0;
                    in_title = 1;
                    break;
                default:
                    menu_open = 0;
                    break;
            }
        }
        return;
    }

    if (pressed & KEY_START) {
        menu_open = 1;
        menu_idx = 0;
        return;
    }

    if (pressed & KEY_SELECT) {
        apply_preset((uint8_t)(preset_idx + 1u));
        return;
    }

    if (pressed & KEY_R) {
        grabbed = 0;
        sel_idx = (uint8_t)((sel_idx + 1u) % NUM_ITEMS);
        if (sel_idx == IT_RUG && !show_rug) {
            sel_idx = (uint8_t)((sel_idx + 1u) % NUM_ITEMS);
        }
    } else if (pressed & KEY_L) {
        grabbed = 0;
        sel_idx = (uint8_t)((sel_idx + NUM_ITEMS - 1u) % NUM_ITEMS);
        if (sel_idx == IT_RUG && !show_rug) {
            sel_idx = (uint8_t)((sel_idx + NUM_ITEMS - 1u) % NUM_ITEMS);
        }
    }

    if (pressed & KEY_A) {
        grabbed ^= 1u;
        if (!grabbed) {
            placed_flash[sel_idx] = 20;
            recompute_conflicts();
            dog_scare_from(&items[sel_idx]);
        }
    }

    if (pressed & KEY_B) {
        items[sel_idx].rot = (uint8_t)((items[sel_idx].rot + 1u) & 3u);
        clamp_item(&items[sel_idx]);
        recompute_conflicts();
        dog_scare_from(&items[sel_idx]);
        show_toast("DÖNDÜRÜLDÜ", C_AMBER, 40);
    }

    if (grabbed) {
        int moved = 0;
        int spd = 1;
        if ((cur & KEY_LEFT)  && items[sel_idx].x > 0)       { items[sel_idx].x = (int16_t)(items[sel_idx].x - spd); moved = 1; }
        if ((cur & KEY_RIGHT))                               { items[sel_idx].x = (int16_t)(items[sel_idx].x + spd); moved = 1; }
        if ((cur & KEY_UP)    && items[sel_idx].y > 0)       { items[sel_idx].y = (int16_t)(items[sel_idx].y - spd); moved = 1; }
        if ((cur & KEY_DOWN))                                { items[sel_idx].y = (int16_t)(items[sel_idx].y + spd); moved = 1; }
        if (moved) {
            clamp_item(&items[sel_idx]);
            recompute_conflicts();
            if (dog.state != DOG_FLEE || (frame_count & 15u) == 0) {
                dog_scare_from(&items[sel_idx]);
            }
        }
    } else {
        if (pressed & KEY_LEFT)       select_nearest(-1,  0);
        else if (pressed & KEY_RIGHT) select_nearest( 1,  0);
        else if (pressed & KEY_UP)    select_nearest( 0, -1);
        else if (pressed & KEY_DOWN)  select_nearest( 0,  1);
    }
}

/* ===================== KARE ÇİZİMİ ===================== */
static void render_frame(void) {
    int i;

    vram_clear(C_BG);
    draw_room_shell();

    /* Alt katman: Terracotta halı */
    draw_item(IT_RUG);

    /* Üst katman: mobilyalar */
    for (i = 1; i < NUM_ITEMS; i++) {
        draw_item(i);
    }

    /* Köpek */
    draw_dog();

    /* Arayüz */
    draw_hud();

    if (in_title) {
        draw_title_overlay();
    } else if (menu_open) {
        draw_menu_overlay();
    }
}

/* ===================== ANA DÖNGÜ ===================== */
int main(void) {
    int i;

    init_palette();
    REG_DISPCNT = DCNT_MODE4 | DCNT_BG2;
    front_page = 0;

    /* İki tamponu temizle */
    back_buf = VRAM_PAGE0;
    vram_clear(C_BG);
    back_buf = VRAM_PAGE1;
    vram_clear(C_BG);

    apply_preset(0);
    dog.x = 84;
    dog.y = 78;
    dog.state = DOG_IDLE;
    dog.timer = 90;

    for (;;) {
        frame_count++;
        if (toast_timer > 0) toast_timer--;
        for (i = 0; i < NUM_ITEMS; i++) {
            if (placed_flash[i] > 0) placed_flash[i]--;
        }

        handle_input();
        if (!menu_open) {
            update_dog();
        }
        render_frame();
        flip_buffers();
    }

    return 0;
}
