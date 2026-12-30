#include <stdint.h>

#define SCREEN_W 240
#define SCREEN_H 160

#define REG_DISPCNT  (*(volatile uint16_t *)0x04000000u)
#define REG_VCOUNT   (*(volatile uint16_t *)0x04000006u)
#define REG_KEYINPUT (*(volatile uint16_t *)0x04000130u)
#define BG_PALETTE   ((volatile uint16_t *)0x05000000u)
#define VRAM_P0      ((volatile uint16_t *)0x06000000u)
#define VRAM_P1      ((volatile uint16_t *)0x0600A000u)

#define KEY_A      (1u << 0)
#define KEY_B      (1u << 1)
#define KEY_SELECT (1u << 2)
#define KEY_START  (1u << 3)
#define KEY_RIGHT  (1u << 4)
#define KEY_LEFT   (1u << 5)
#define KEY_UP     (1u << 6)
#define KEY_DOWN   (1u << 7)
#define KEY_R      (1u << 8)
#define KEY_L      (1u << 9)

#define RGB15(r, g, b) ((uint16_t)(((r) & 31u) | (((g) & 31u) << 5) | (((b) & 31u) << 10)))

enum {
    C_BG = 0, C_HUD, C_MINT, C_MINT_DK, C_FLOOR1, C_FLOOR2,
    C_WALL, C_WALL_DK, C_GLASS, C_GLASS_HI, C_SOFA, C_SOFA_DK,
    C_WOOD, C_WOOD_LT, C_WHITE, C_BLACK, C_RED, C_PINK,
    C_YELLOW, C_ORANGE, C_GREEN, C_GREEN_LT, C_RUG1, C_RUG2,
    C_BLUE, C_ARM, C_TEXT_DIM, C_TERRA
};

#define ROOM_X 40
#define ROOM_Y 16
#define ROOM_W 160
#define ROOM_H 128

#define ITEM_COUNT 14
#define MAX_HEARTS 8

static volatile uint16_t *back_fb = VRAM_P1;
static uint8_t cur_page = 0;
static uint32_t rng_state = 0x13579BDFu;
static uint32_t frame_cnt = 0;

static const uint8_t FONT_5X9[53][9] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x00,0x00,0x0E,0x11,0x11,0x1F,0x11,0x11,0x00}, /* A */
    {0x00,0x00,0x1E,0x11,0x1E,0x11,0x11,0x1E,0x00}, /* B */
    {0x00,0x00,0x0E,0x11,0x10,0x10,0x11,0x0E,0x00}, /* C */
    {0x00,0x00,0x0E,0x11,0x10,0x10,0x11,0x0E,0x04}, /* Ç */
    {0x00,0x00,0x1C,0x12,0x11,0x11,0x12,0x1C,0x00}, /* D */
    {0x00,0x00,0x1F,0x10,0x1E,0x10,0x10,0x1F,0x00}, /* E */
    {0x00,0x00,0x1F,0x10,0x1E,0x10,0x10,0x10,0x00}, /* F */
    {0x00,0x00,0x0E,0x11,0x10,0x17,0x11,0x0E,0x00}, /* G */
    {0x0A,0x04,0x0E,0x11,0x10,0x17,0x11,0x0E,0x00}, /* Ğ */
    {0x00,0x00,0x11,0x11,0x1F,0x11,0x11,0x11,0x00}, /* H */
    {0x00,0x00,0x0E,0x04,0x04,0x04,0x04,0x0E,0x00}, /* I */
    {0x04,0x00,0x0E,0x04,0x04,0x04,0x04,0x0E,0x00}, /* İ */
    {0x00,0x00,0x07,0x02,0x02,0x02,0x12,0x0C,0x00}, /* J */
    {0x00,0x00,0x11,0x12,0x1C,0x12,0x11,0x11,0x00}, /* K */
    {0x00,0x00,0x10,0x10,0x10,0x10,0x10,0x1F,0x00}, /* L */
    {0x00,0x00,0x11,0x1B,0x15,0x11,0x11,0x11,0x00}, /* M */
    {0x00,0x00,0x11,0x19,0x15,0x13,0x11,0x11,0x00}, /* N */
    {0x00,0x00,0x0E,0x11,0x11,0x11,0x11,0x0E,0x00}, /* O */
    {0x0A,0x00,0x0E,0x11,0x11,0x11,0x11,0x0E,0x00}, /* Ö */
    {0x00,0x00,0x1E,0x11,0x11,0x1E,0x10,0x10,0x00}, /* P */
    {0x00,0x00,0x1E,0x11,0x1E,0x14,0x12,0x11,0x00}, /* R */
    {0x00,0x00,0x0F,0x10,0x0E,0x01,0x01,0x1E,0x00}, /* S */
    {0x00,0x00,0x0F,0x10,0x0E,0x01,0x01,0x1E,0x04}, /* Ş */
    {0x00,0x00,0x1F,0x04,0x04,0x04,0x04,0x04,0x00}, /* T */
    {0x00,0x00,0x11,0x11,0x11,0x11,0x11,0x0E,0x00}, /* U */
    {0x0A,0x00,0x11,0x11,0x11,0x11,0x11,0x0E,0x00}, /* Ü */
    {0x00,0x00,0x11,0x11,0x11,0x11,0x0A,0x04,0x00}, /* V */
    {0x00,0x00,0x11,0x11,0x0A,0x04,0x04,0x04,0x00}, /* Y */
    {0x00,0x00,0x1F,0x02,0x04,0x08,0x10,0x1F,0x00}, /* Z */
    {0x00,0x00,0x0E,0x11,0x11,0x15,0x12,0x0D,0x00}, /* Q */
    {0x00,0x00,0x11,0x11,0x11,0x15,0x1B,0x11,0x00}, /* W */
    {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11,0x11,0x00}, /* X */
    {0x00,0x00,0x0E,0x13,0x15,0x19,0x11,0x0E,0x00}, /* 0 */
    {0x00,0x00,0x04,0x0C,0x04,0x04,0x04,0x0E,0x00}, /* 1 */
    {0x00,0x00,0x0E,0x11,0x02,0x04,0x08,0x1F,0x00}, /* 2 */
    {0x00,0x00,0x1E,0x01,0x0E,0x01,0x01,0x1E,0x00}, /* 3 */
    {0x00,0x00,0x02,0x06,0x0A,0x1F,0x02,0x02,0x00}, /* 4 */
    {0x00,0x00,0x1F,0x10,0x1E,0x01,0x01,0x1E,0x00}, /* 5 */
    {0x00,0x00,0x0E,0x10,0x1E,0x11,0x11,0x0E,0x00}, /* 6 */
    {0x00,0x00,0x1F,0x01,0x02,0x04,0x08,0x08,0x00}, /* 7 */
    {0x00,0x00,0x0E,0x11,0x0E,0x11,0x11,0x0E,0x00}, /* 8 */
    {0x00,0x00,0x0E,0x11,0x0F,0x01,0x01,0x0E,0x00}, /* 9 */
    {0x00,0x00,0x00,0x00,0x0E,0x00,0x00,0x00,0x00}, /* - */
    {0x00,0x00,0x00,0x04,0x00,0x00,0x04,0x00,0x00}, /* : */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x00}, /* . */
    {0x00,0x00,0x04,0x04,0x04,0x04,0x00,0x04,0x00}, /* ! */
    {0x00,0x00,0x01,0x02,0x04,0x04,0x08,0x10,0x00}, /* / */
    {0x00,0x00,0x0E,0x08,0x08,0x08,0x08,0x0E,0x00}, /* [ */
    {0x00,0x00,0x0E,0x02,0x02,0x02,0x02,0x0E,0x00}, /* ] */
    {0x00,0x00,0x02,0x04,0x08,0x04,0x02,0x00,0x00}, /* < */
    {0x00,0x00,0x08,0x04,0x02,0x04,0x08,0x00,0x00}, /* > */
    {0x00,0x00,0x00,0x04,0x0E,0x04,0x00,0x00,0x00}  /* + */
};

static const uint8_t HEART_BMP[6] = { 0x36, 0x7F, 0x7F, 0x3E, 0x1C, 0x08 };

typedef struct {
    uint8_t id;
    const char *name;
    int16_t x, y;
    uint8_t base_w, base_h;
    uint8_t rot;
} Item;

typedef struct {
    int16_t x, y;
    int16_t tx, ty;
    int8_t dir;
    uint8_t flee_timer;
    uint8_t happy_timer;
    uint8_t pause_timer;
} Dog;

typedef struct {
    uint8_t active;
    int16_t x, y;
    uint8_t life;
} Heart;

static Item items[ITEM_COUNT];
static Dog dog;
static Heart hearts[MAX_HEARTS];

static uint8_t in_title = 1;
static int16_t cur_x = 88, cur_y = 70;
static int8_t held_id = -1;
static int16_t orig_x = 0, orig_y = 0;
static uint8_t orig_rot = 0;
static int8_t cycle_idx = 0;
static uint16_t love_count = 0;

static uint32_t rng_next(void) {
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static int iabs(int v) { return v < 0 ? -v : v; }

static void init_palette(void) {
    BG_PALETTE[C_BG]       = RGB15(5, 6, 7);
    BG_PALETTE[C_HUD]      = RGB15(3, 4, 5);
    BG_PALETTE[C_MINT]     = RGB15(15, 25, 20);
    BG_PALETTE[C_MINT_DK]  = RGB15(9, 17, 13);
    BG_PALETTE[C_FLOOR1]   = RGB15(24, 19, 13);
    BG_PALETTE[C_FLOOR2]   = RGB15(22, 17, 11);
    BG_PALETTE[C_WALL]     = RGB15(28, 27, 24);
    BG_PALETTE[C_WALL_DK]  = RGB15(12, 11, 10);
    BG_PALETTE[C_GLASS]    = RGB15(14, 24, 30);
    BG_PALETTE[C_GLASS_HI] = RGB15(24, 30, 31);
    BG_PALETTE[C_SOFA]     = RGB15(21, 19, 16);
    BG_PALETTE[C_SOFA_DK]  = RGB15(14, 12, 10);
    BG_PALETTE[C_WOOD]     = RGB15(16, 9, 4);
    BG_PALETTE[C_WOOD_LT]  = RGB15(22, 14, 7);
    BG_PALETTE[C_WHITE]    = RGB15(31, 31, 30);
    BG_PALETTE[C_BLACK]    = RGB15(3, 3, 4);
    BG_PALETTE[C_RED]      = RGB15(30, 5, 7);
    BG_PALETTE[C_PINK]     = RGB15(31, 16, 18);
    BG_PALETTE[C_YELLOW]   = RGB15(31, 27, 10);
    BG_PALETTE[C_ORANGE]   = RGB15(31, 16, 4);
    BG_PALETTE[C_GREEN]    = RGB15(7, 20, 8);
    BG_PALETTE[C_GREEN_LT] = RGB15(12, 25, 11);
    BG_PALETTE[C_RUG1]     = RGB15(28, 26, 22);
    BG_PALETTE[C_RUG2]     = RGB15(14, 21, 18);
    BG_PALETTE[C_BLUE]     = RGB15(8, 15, 26);
    BG_PALETTE[C_ARM]      = RGB15(11, 20, 16);
    BG_PALETTE[C_TEXT_DIM] = RGB15(21, 21, 20);
    BG_PALETTE[C_TERRA]    = RGB15(22, 11, 6);
}

static inline void put_px(int x, int y, uint8_t c) {
    if ((unsigned)x >= SCREEN_W || (unsigned)y >= SCREEN_H) return;
    volatile uint16_t *p = &back_fb[y * 120 + (x >> 1)];
    uint16_t v = *p;
    if (x & 1) *p = (uint16_t)((v & 0x00FFu) | ((uint16_t)c << 8));
    else       *p = (uint16_t)((v & 0xFF00u) | (uint16_t)c);
}

static void fill_rect(int x, int y, int w, int h, uint8_t c) {
    int x0 = x, y0 = y, x1 = x + w, y1 = y + h;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > SCREEN_W) x1 = SCREEN_W;
    if (y1 > SCREEN_H) y1 = SCREEN_H;
    if (x0 >= x1 || y0 >= y1) return;
    uint16_t pair = (uint16_t)(((uint16_t)c << 8) | c);
    for (int ry = y0; ry < y1; ry++) {
        int rx = x0;
        if (rx & 1) { put_px(rx, ry, c); rx++; }
        while (rx + 1 < x1) { back_fb[ry * 120 + (rx >> 1)] = pair; rx += 2; }
        if (rx < x1) put_px(rx, ry, c);
    }
}

static void clear_screen(uint8_t c) {
    uint16_t pair = (uint16_t)(((uint16_t)c << 8) | c);
    for (int i = 0; i < 120 * SCREEN_H; i++) back_fb[i] = pair;
}

static void draw_border(int x, int y, int w, int h, uint8_t c) {
    fill_rect(x, y, w, 1, c);
    fill_rect(x, y + h - 1, w, 1, c);
    fill_rect(x, y, 1, h, c);
    fill_rect(x + w - 1, y, 1, h, c);
}

static void vsync_and_flip(void) {
    while (REG_VCOUNT >= 160u) { }
    while (REG_VCOUNT < 160u) { }
    cur_page ^= 1u;
    if (cur_page == 0) {
        REG_DISPCNT = 0x0404u;
        back_fb = VRAM_P1;
    } else {
        REG_DISPCNT = 0x0414u;
        back_fb = VRAM_P0;
    }
}

static int next_glyph(const char **p) {
    uint8_t b0 = (uint8_t)(*(*p));
    if (b0 == 0) return -1;
    (*p)++;
    if ((b0 == 0xC3u || b0 == 0xC4u || b0 == 0xC5u) && (*(*p) != 0)) {
        uint8_t b1 = (uint8_t)(*(*p)++);
        if (b0 == 0xC3u && (b1 == 0x87u || b1 == 0xA7u)) return 4;  /* Ç ç */
        if (b0 == 0xC4u && (b1 == 0x9Eu || b1 == 0x9Fu)) return 9;  /* Ğ ğ */
        if (b0 == 0xC4u && b1 == 0xB0u) return 12;                  /* İ */
        if (b0 == 0xC4u && b1 == 0xB1u) return 11;                  /* ı */
        if (b0 == 0xC3u && (b1 == 0x96u || b1 == 0xB6u)) return 19; /* Ö ö */
        if (b0 == 0xC5u && (b1 == 0x9Eu || b1 == 0x9Fu)) return 23; /* Ş ş */
        if (b0 == 0xC3u && (b1 == 0x9Cu || b1 == 0xBCu)) return 26; /* Ü ü */
        return 0;
    }
    switch (b0) {
        case 'A': case 'a': return 1;
        case 'B': case 'b': return 2;
        case 'C': case 'c': return 3;
        case 'D': case 'd': return 5;
        case 'E': case 'e': return 6;
        case 'F': case 'f': return 7;
        case 'G': case 'g': return 8;
        case 'H': case 'h': return 10;
        case 'I':           return 11;
        case 'i':           return 12;
        case 'J': case 'j': return 13;
        case 'K': case 'k': return 14;
        case 'L': case 'l': return 15;
        case 'M': case 'm': return 16;
        case 'N': case 'n': return 17;
        case 'O': case 'o': return 18;
        case 'P': case 'p': return 20;
        case 'R': case 'r': return 21;
        case 'S': case 's': return 22;
        case 'T': case 't': return 24;
        case 'U': case 'u': return 25;
        case 'V': case 'v': return 27;
        case 'Y': case 'y': return 28;
        case 'Z': case 'z': return 29;
        case 'Q': case 'q': return 30;
        case 'W': case 'w': return 31;
        case 'X': case 'x': return 32;
        case '-': return 43; case ':': return 44; case '.': return 45;
        case '!': return 46; case '/': return 47; case '[': return 48;
        case ']': return 49; case '<': return 50; case '>': return 51;
        case '+': return 52;
        default:
            if (b0 >= '0' && b0 <= '9') return 33 + (b0 - '0');
            return 0;
    }
}

static int text_width(const char *s, int scale) {
    int count = 0;
    const char *p = s;
    while (next_glyph(&p) >= 0) count++;
    if (count == 0) return 0;
    return count * 6 * scale - scale;
}

static void draw_text(int x, int y, const char *s, uint8_t c, int scale) {
    const char *p = s;
    int cx = x;
    int g;
    while ((g = next_glyph(&p)) >= 0) {
        const uint8_t *rows = FONT_5X9[g];
        for (int r = 0; r < 9; r++) {
            uint8_t bits = rows[r];
            for (int col = 0; col < 5; col++) {
                if (bits & (1u << (4 - col))) {
                    if (scale == 1) put_px(cx + col, y + r, c);
                    else fill_rect(cx + col * scale, y + r * scale, scale, scale, c);
                }
            }
        }
        cx += 6 * scale;
    }
}

static void draw_uint(int x, int y, uint16_t val, uint8_t c) {
    char buf[6];
    int n = 0;
    if (val == 0) { buf[n++] = '0'; }
    else {
        char tmp[6]; int tn = 0;
        while (val > 0 && tn < 5) { tmp[tn++] = (char)('0' + (val % 10u)); val /= 10u; }
        while (tn > 0) buf[n++] = tmp[--tn];
    }
    buf[n] = '\0';
    draw_text(x, y, buf, c, 1);
}

static void draw_heart(int x, int y, uint8_t col_main, uint8_t col_hi) {
    for (int r = 0; r < 6; r++) {
        uint8_t b = HEART_BMP[r];
        for (int c = 0; c < 7; c++) {
            if (b & (1u << (6 - c))) {
                put_px(x + c, y + r, (r == 1 && c == 2) ? col_hi : col_main);
            }
        }
    }
}

static void item_size(const Item *it, int *w, int *h) {
    if (it->rot & 1u) { *w = it->base_h; *h = it->base_w; }
    else              { *w = it->base_w; *h = it->base_h; }
}

static void init_layout(void) {
    items[0]  = (Item){ 0,  "HALI",         18, 42, 62, 44, 0 };
    items[1]  = (Item){ 1,  "L-KOLTUK",     14, 12, 58, 38, 0 };
    items[2]  = (Item){ 2,  "ORTA SEHPA",   28, 58, 28, 16, 0 };
    items[3]  = (Item){ 3,  "TEKLİ KOLTUK", 68, 60, 18, 18, 0 };
    items[4]  = (Item){ 4,  "YAN SEHPA",    75, 14, 14, 14, 0 };
    items[5]  = (Item){ 5,  "TV ÜNİTESİ",   24,112, 48, 12, 0 };
    items[6]  = (Item){ 6,  "YEMEK MASASI",104, 40, 44, 24, 0 };
    items[7]  = (Item){ 7,  "BANK",        108, 68, 36, 10, 0 };
    items[8]  = (Item){ 8,  "SANDALYE 1",  106, 26, 11, 11, 0 };
    items[9]  = (Item){ 9,  "SANDALYE 2",  121, 26, 11, 11, 0 };
    items[10] = (Item){ 10, "SANDALYE 3",  136, 26, 11, 11, 0 };
    items[11] = (Item){ 11, "KİTAPLIK",    108,  3, 32, 10, 0 };
    items[12] = (Item){ 12, "LAMBADER",      2,  2, 10, 10, 0 };
    items[13] = (Item){ 13, "BİTKİ",       144,110, 13, 13, 0 };

    dog.x = 86; dog.y = 88;
    dog.tx = 120; dog.ty = 96;
    dog.dir = 1;
    dog.flee_timer = 0;
    dog.happy_timer = 0;
    dog.pause_timer = 0;
    held_id = -1;
    for (int i = 0; i < MAX_HEARTS; i++) hearts[i].active = 0;
}

static int item_hit(const Item *it, int rx, int ry) {
    int w, h;
    item_size(it, &w, &h);
    if (rx < it->x || rx >= it->x + w || ry < it->y || ry >= it->y + h) return 0;
    if (it->id != 1) return 1;
    int lx = rx - it->x, ly = ry - it->y;
    switch (it->rot & 3u) {
        case 0: return (ly < 16) || (lx < 18);
        case 1: return (ly < 18) || (lx >= w - 16);
        case 2: return (ly >= h - 16) || (lx >= w - 18);
        default:return (ly >= h - 18) || (lx < 16);
    }
}

static int dog_collides_items(int nx, int ny) {
    if (nx < 2 || ny < 2 || nx + 12 > ROOM_W - 2 || ny + 10 > ROOM_H - 2) return 1;
    for (int i = 1; i < ITEM_COUNT; i++) {
        int w, h;
        item_size(&items[i], &w, &h);
        if (nx < items[i].x + w && nx + 12 > items[i].x &&
            ny < items[i].y + h && ny + 10 > items[i].y) {
            if (items[i].id == 1) {
                if (item_hit(&items[i], nx + 6, ny + 5)) return 1;
            } else {
                return 1;
            }
        }
    }
    return 0;
}

static void spawn_heart(int sx, int sy) {
    for (int i = 0; i < MAX_HEARTS; i++) {
        if (!hearts[i].active) {
            hearts[i].active = 1;
            hearts[i].x = (int16_t)(sx + (int)(rng_next() % 9u) - 4);
            hearts[i].y = (int16_t)sy;
            hearts[i].life = 46;
            return;
        }
    }
}

static void update_hearts(void) {
    for (int i = 0; i < MAX_HEARTS; i++) {
        if (!hearts[i].active) continue;
        if (hearts[i].life == 0) { hearts[i].active = 0; continue; }
        hearts[i].life--;
        if ((hearts[i].life & 3u) == 0) hearts[i].y--;
        if ((hearts[i].life & 7u) == 0) hearts[i].x += (hearts[i].life & 8u) ? 1 : -1;
    }
}

static void update_dog(void) {
    int dcx = dog.x + 6, dcy = dog.y + 5;
    int dist_x = dcx - cur_x;
    int dist_y = dcy - cur_y;
    int dist = iabs(dist_x) + iabs(dist_y);

    if (dog.happy_timer > 0) {
        dog.happy_timer--;
        return;
    }

    if (dist < 22 && held_id < 0) {
        dog.flee_timer = 26;
        dog.pause_timer = 0;
        int fx = dcx + (dist_x >= 0 ? 36 : -36);
        int fy = dcy + (dist_y >= 0 ? 28 : -28);
        if (fx < 6) fx = 6;
        if (fx > ROOM_W - 18) fx = ROOM_W - 18;
        if (fy < 6) fy = 6;
        if (fy > ROOM_H - 16) fy = ROOM_H - 16;
        dog.tx = (int16_t)fx;
        dog.ty = (int16_t)fy;
    }

    if (dog.pause_timer > 0) {
        dog.pause_timer--;
        return;
    }

    uint32_t speed_mask = (dog.flee_timer > 0) ? 1u : 3u;
    if (dog.flee_timer > 0) dog.flee_timer--;
    if ((frame_cnt & speed_mask) != 0) return;

    int dx = dog.tx - dog.x;
    int dy = dog.ty - dog.y;
    if (iabs(dx) <= 2 && iabs(dy) <= 2) {
        dog.tx = (int16_t)(8 + (rng_next() % (ROOM_W - 24)));
        dog.ty = (int16_t)(8 + (rng_next() % (ROOM_H - 22)));
        dog.pause_timer = (uint8_t)(20 + (rng_next() % 50));
        return;
    }

    int sx = (dx > 0) ? 1 : (dx < 0 ? -1 : 0);
    int sy = (dy > 0) ? 1 : (dy < 0 ? -1 : 0);
    if (sx != 0) dog.dir = (int8_t)sx;

    int nx = dog.x + sx;
    int ny = dog.y + sy;
    if (!dog_collides_items(nx, ny)) {
        dog.x = (int16_t)nx;
        dog.y = (int16_t)ny;
    } else if (!dog_collides_items(nx, dog.y)) {
        dog.x = (int16_t)nx;
    } else if (!dog_collides_items(dog.x, ny)) {
        dog.y = (int16_t)ny;
    } else {
        dog.tx = (int16_t)(8 + (rng_next() % (ROOM_W - 24)));
        dog.ty = (int16_t)(8 + (rng_next() % (ROOM_H - 22)));
    }
}

static void draw_room_bg(void) {
    /* Top HUD strip */
    fill_rect(0, 0, SCREEN_W, 11, C_HUD);
    draw_text(4, 1, "EVİMİZ", C_WHITE, 1);
    draw_text(48, 1, "5X4M", C_MINT, 1);
    draw_heart(198, 2, C_RED, C_PINK);
    draw_uint(208, 1, love_count, C_WHITE);

    /* Mint-green accent north wall */
    fill_rect(ROOM_X - 6, ROOM_Y - 5, ROOM_W + 12, 5, C_MINT);
    fill_rect(ROOM_X - 6, ROOM_Y - 5, ROOM_W + 12, 1, C_MINT_DK);

    /* West window wall (sky panes) */
    fill_rect(ROOM_X - 6, ROOM_Y, 6, ROOM_H, C_WALL_DK);
    fill_rect(ROOM_X - 5, ROOM_Y + 18, 4, 34, C_GLASS);
    fill_rect(ROOM_X - 4, ROOM_Y + 20, 1, 20, C_GLASS_HI);
    fill_rect(ROOM_X - 5, ROOM_Y + 72, 4, 34, C_GLASS);
    fill_rect(ROOM_X - 4, ROOM_Y + 74, 1, 20, C_GLASS_HI);
    /* Window label hint */
    draw_text(6, ROOM_Y + 32, "CAM", C_TEXT_DIM, 1);

    /* East balcony door & tiny balcony deck */
    fill_rect(ROOM_X + ROOM_W, ROOM_Y, 6, ROOM_H, C_WALL_DK);
    fill_rect(ROOM_X + ROOM_W + 1, ROOM_Y + 32, 4, 64, C_GLASS);
    fill_rect(ROOM_X + ROOM_W + 2, ROOM_Y + 36, 1, 30, C_GLASS_HI);
    fill_rect(ROOM_X + ROOM_W + 6, ROOM_Y + 22, 18, 84, C_FLOOR2);
    draw_border(ROOM_X + ROOM_W + 6, ROOM_Y + 22, 18, 84, C_WALL_DK);
    fill_rect(ROOM_X + ROOM_W + 14, ROOM_Y + 32, 6, 6, C_GREEN);
    fill_rect(ROOM_X + ROOM_W + 14, ROOM_Y + 86, 6, 6, C_GREEN_LT);

    /* South wall */
    fill_rect(ROOM_X - 6, ROOM_Y + ROOM_H, ROOM_W + 12, 2, C_WALL_DK);

    /* Warm oak plank floor */
    for (int ry = 0; ry < ROOM_H; ry += 8) {
        uint8_t fc = ((ry >> 3) & 1) ? C_FLOOR1 : C_FLOOR2;
        fill_rect(ROOM_X, ROOM_Y + ry, ROOM_W, 8, fc);
        for (int rx = ((ry >> 3) & 1) ? 16 : 0; rx < ROOM_W; rx += 32) {
            fill_rect(ROOM_X + rx, ROOM_Y + ry, 1, 8, C_FLOOR2);
        }
    }
}

static void draw_l_sofa(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
    uint8_t c_main = hi ? C_WHITE : C_SOFA;
    uint8_t c_back = hi ? C_ORANGE : C_SOFA_DK;
    switch (rot & 3u) {
        case 0:
            fill_rect(sx, sy, w, 16, c_main);
            fill_rect(sx, sy, 18, h, c_main);
            fill_rect(sx, sy, w, 4, c_back);
            fill_rect(sx, sy, 4, h, c_back);
            fill_rect(sx + 20, sy + 5, 1, 10, c_back);
            fill_rect(sx + 38, sy + 5, 1, 10, c_back);
            fill_rect(sx + 5, sy + 20, 12, 1, c_back);
            break;
        case 1:
            fill_rect(sx, sy, w, 18, c_main);
            fill_rect(sx + w - 16, sy, 16, h, c_main);
            fill_rect(sx, sy, w, 4, c_back);
            fill_rect(sx + w - 4, sy, 4, h, c_back);
            fill_rect(sx + w - 15, sy + 22, 10, 1, c_back);
            fill_rect(sx + w - 15, sy + 40, 10, 1, c_back);
            break;
        case 2:
            fill_rect(sx, sy + h - 16, w, 16, c_main);
            fill_rect(sx + w - 18, sy, 18, h, c_main);
            fill_rect(sx, sy + h - 4, w, 4, c_back);
            fill_rect(sx + w - 4, sy, 4, h, c_back);
  '/': return 38;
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
