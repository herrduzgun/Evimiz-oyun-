/*
 * EVIMIZ - 5m x 4m Salon Yerlesim Oyunu (GBA / devkitARM)
 * Saf C99, harici kutuphane gerektirmez (Mode 4, cift tampon + DMA3).
 */
#include <stdint.h>

#define REG_DISPCNT  (*(volatile uint16_t *)0x04000000u)
#define REG_VCOUNT   (*(volatile uint16_t *)0x04000006u)
#define REG_DMA3SAD  (*(volatile uint32_t *)0x040000D4u)
#define REG_DMA3DAD  (*(volatile uint32_t *)0x040000D8u)
#define REG_DMA3CNT  (*(volatile uint32_t *)0x040000DCu)
#define REG_KEYINPUT (*(volatile uint16_t *)0x04000130u)

#define PAL_BG     ((volatile uint16_t *)0x05000000u)
#define FB_ADDR    0x02000000u
#define VRAM0_ADDR 0x06000000u
#define VRAM1_ADDR 0x0600A000u
#define FB         ((uint8_t *)FB_ADDR)

#define SW 240
#define SH 160
#define FB_WORDS ((SW * SH) / 4u)

#define KEY_A      0x0001u
#define KEY_B      0x0002u
#define KEY_SELECT 0x0004u
#define KEY_START  0x0008u
#define KEY_RIGHT  0x0010u
#define KEY_LEFT   0x0020u
#define KEY_UP     0x0040u
#define KEY_DOWN   0x0080u
#define KEY_R      0x0100u
#define KEY_L      0x0200u

#define RGB15(r,g,b) ((uint16_t)(((r)&31u)|(((g)&31u)<<5)|(((b)&31u)<<10)))
#define RGB8(r,g,b)  RGB15(((uint16_t)(r)>>3),((uint16_t)(g)>>3),((uint16_t)(b)>>3))

/* Oda olculeri: 30 px = 1.0 m, 3 px = 10 cm */
#define ROOM_X 8
#define ROOM_Y 20
#define ROOM_W 150
#define ROOM_H 120
#define SOFA_ARM 24
#define SB_X 167
#define SB_W 71
#define MAX_ITEMS 13

enum {
  C_BG, C_WALL_D, C_WALL_C, C_ACC, C_ACC_L, C_ACC_D,
  C_FL_A, C_FL_B, C_FL_S, C_GRID, C_GL_L, C_GL_M, C_WFRM,
  C_BALC_S, C_BALC_R, C_SF_D, C_SF, C_SF_M, C_SF_L,
  C_P_TER, C_P_MUS, C_P_CRM, C_WD_D, C_WD_M, C_WD_L,
  C_CH_L, C_CH_S, C_TV_D, C_TV_G, C_RUG, C_RUG_B, C_RUG_A, C_RUG_F,
  C_POT, C_POT_D, C_LF_D, C_LF_M, C_LF_L, C_DOG_R, C_DOG_P, C_DOG_A,
  C_LMP, C_LMP_G, C_BK_R, C_BK_B, C_BK_G, C_BK_Y,
  C_UI_BG, C_UI_BD, C_UI_TX, C_UI_MU, C_UI_MN, C_UI_GD, C_UI_RD, C_UI_GR,
  C_SHD, C_WHT, C_BLK, C_CUR, C_CUR_D, C_ART1, C_ART2
};

enum {
  T_RUG, T_LSOFA, T_COFFEE, T_TV, T_DINING, T_SHELF,
  T_CHAIR, T_PLANT, T_DOGBED, T_LAMP, T_SIDE
};

typedef struct {
  const char *name;
  uint8_t type, layer, bw, bh;
  int16_t x, y;
  uint8_t rot, active;
} Item;

typedef struct { int16_t x, y, w, h; } Rect;

static Item items[MAX_ITEMS];
static uint8_t front_page = 0, in_title = 1, menu_open = 0, menu_idx = 0;
static uint8_t moving = 0, sel = 1, show_grid = 1, snap_10cm = 1;
static uint8_t wall_theme = 0, extras_on = 0, orig_rot = 0, hold_t = 0;
static int16_t orig_x = 0, orig_y = 0, cur_x = 40, cur_y = 75;
static uint16_t keys_prev = 0, keys_now = 0, keys_hit = 0, frame_cnt = 0;

static void apply_wall_theme(uint8_t t) {
  static const uint16_t th[4][3] = {
    { RGB8(116,182,162), RGB8(154,210,192), RGB8(74,134,118) },  /* Nane */
    { RGB8(224,210,184), RGB8(242,232,212), RGB8(178,160,132) }, /* Krem */
    { RGB8(136,166,138), RGB8(170,198,170), RGB8(94,124,96) },   /* Adacayi */
    { RGB8(132,170,194), RGB8(168,200,220), RGB8(88,122,146) }   /* Mavi */
  };
  PAL_BG[C_ACC]   = th[t & 3u][0];
  PAL_BG[C_ACC_L] = th[t & 3u][1];
  PAL_BG[C_ACC_D] = th[t & 3u][2];
}

static void init_palette(void) {
  static const uint16_t pal[] = {
    RGB8(28,37,46),   RGB8(42,54,66),   RGB8(236,230,216),
    RGB8(116,182,162),RGB8(154,210,192),RGB8(74,134,118),
    RGB8(216,186,146),RGB8(204,172,132),RGB8(184,150,110),RGB8(192,160,120),
    RGB8(182,228,246),RGB8(120,186,216),RGB8(246,246,240),
    RGB8(196,198,200),RGB8(72,82,92),
    RGB8(42,62,76),   RGB8(76,108,126), RGB8(94,128,146), RGB8(120,152,170),
    RGB8(216,108,80), RGB8(228,182,76), RGB8(242,234,220),
    RGB8(88,60,40),   RGB8(126,86,58),  RGB8(158,114,78),
    RGB8(218,208,192),RGB8(176,164,146),RGB8(26,32,38),   RGB8(64,78,92),
    RGB8(204,182,156),RGB8(158,128,102),RGB8(102,146,138),RGB8(236,228,214),
    RGB8(184,92,66),  RGB8(136,62,42),  RGB8(50,106,64),  RGB8(78,144,86), RGB8(124,184,108),
    RGB8(140,104,80), RGB8(232,220,198),RGB8(198,92,74),
    RGB8(246,224,156),RGB8(232,212,166),
    RGB8(202,74,74),  RGB8(74,116,168), RGB8(78,144,98),  RGB8(226,178,68),
    RGB8(22,32,42),   RGB8(60,82,100),  RGB8(244,246,248),RGB8(152,170,186),
    RGB8(120,212,184),RGB8(246,202,82), RGB8(234,88,88),  RGB8(88,204,124),
    RGB8(168,136,100),RGB8(255,255,255),RGB8(14,18,22),
    RGB8(236,232,220),RGB8(198,190,174),RGB8(226,148,110),RGB8(236,200,114)
  };
  int i;
  for (i = 0; i < (int)(sizeof(pal) / sizeof(pal[0])); i++) PAL_BG[i] = pal[i];
  apply_wall_theme(wall_theme);
}

static void put_px(int x, int y, uint8_t c) {
  if (x >= 0 && x < SW && y >= 0 && y < SH) FB[y * SW + x] = c;
}

static void fill_rect(int x, int y, int w, int h, uint8_t c) {
  int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
  int x1 = x + w > SW ? SW : x + w, y1 = y + h > SH ? SH : y + h;
  int py, px;
  for (py = y0; py < y1; py++) {
    uint8_t *row = FB + py * SW;
    for (px = x0; px < x1; px++) row[px] = c;
  }
}

static void draw_rect(int x, int y, int w, int h, uint8_t c) {
  fill_rect(x, y, w, 1, c);
  fill_rect(x, y + h - 1, w, 1, c);
  fill_rect(x, y, 1, h, c);
  fill_rect(x + w - 1, y, 1, h, c);
}

static void draw_dashed(int x, int y, int w, int h, uint8_t c, uint8_t ph) {
  int i;
  for (i = 0; i < w; i++) if (((i + ph) & 3) < 2) { put_px(x + i, y, c); put_px(x + i, y + h - 1, c); }
  for (i = 0; i < h; i++) if (((i + ph) & 3) < 2) { put_px(x, y + i, c); put_px(x + w - 1, y + i, c); }
}

static void fill_circle(int cx, int cy, int r, uint8_t c) {
  int dy, dx;
  for (dy = -r; dy <= r; dy++)
    for (dx = -r; dx <= r; dx++)
      if (dx * dx + dy * dy <= r * r) put_px(cx + dx, cy + dy, c);
}

/* 4x5 Piksel Font + Turkce Karakterler (UTF-8) */
static const uint8_t FONT4X5[47][5] = {
  {0x0,0x0,0x0,0x0,0x0},{0x6,0x9,0xF,0x9,0x9},{0xE,0x9,0xE,0x9,0xE},{0x7,0x8,0x8,0x8,0x7},
  {0xE,0x9,0x9,0x9,0xE},{0xF,0x8,0xE,0x8,0xF},{0xF,0x8,0xE,0x8,0x8},{0x7,0x8,0xB,0x9,0x7},
  {0x9,0x9,0xF,0x9,0x9},{0xE,0x4,0x4,0x4,0xE},{0x7,0x2,0x2,0xA,0x4},{0x9,0xA,0xC,0xA,0x9},
  {0x8,0x8,0x8,0x8,0xF},{0x9,0xF,0xF,0x9,0x9},{0x9,0xD,0xB,0x9,0x9},{0x6,0x9,0x9,0x9,0x6},
  {0xE,0x9,0xE,0x8,0x8},{0x6,0x9,0x9,0xB,0x7},{0xE,0x9,0xE,0xA,0x9},{0x7,0x8,0x6,0x1,0xE},
  {0xF,0x4,0x4,0x4,0x4},{0x9,0x9,0x9,0x9,0x6},{0x9,0x9,0x9,0x6,0x6},{0x9,0x9,0xF,0xF,0x9},
  {0x9,0x6,0x6,0x6,0x9},{0x9,0x9,0x6,0x4,0x4},{0xF,0x2,0x4,0x8,0xF},{0x6,0x9,0xB,0xD,0x6},
  {0x4,0xC,0x4,0x4,0xE},{0xE,0x1,0x6,0x8,0xF},{0xE,0x1,0x6,0x1,0xE},{0x9,0x9,0xF,0x1,0x1},
  {0xF,0x8,0xE,0x1,0xE},{0x7,0x8,0xE,0x9,0x6},{0xF,0x1,0x2,0x4,0x4},{0x6,0x9,0x6,0x9,0x6},
  {0x6,0x9,0x7,0x1,0xE},{0x0,0x4,0x0,0x4,0x0},{0x1,0x2,0x4,0x8,0x0},{0x0,0x0,0xE,0x0,0x0},
  {0x4,0x4,0x4,0x0,0x4},{0x0,0x0,0x0,0x0,0x4},{0x0,0x0,0x0,0x4,0x8},{0x0,0x4,0xE,0x4,0x0},
  {0x2,0x4,0x4,0x4,0x2},{0x8,0x4,0x4,0x4,0x8},{0xE,0x1,0x6,0x0,0x4}
};

static uint8_t char_idx(unsigned char c) {
  if (c >= 'a' && c <= 'z') c = (unsigned char)(c - 32);
  if (c >= 'A' && c <= 'Z') return (uint8_t)(1u + (c - 'A'));
  if (c >= '0' && c <= '9') return (uint8_t)(27u + (c - '0'));
  switch (c) {
    case ':': return 37; case '/': return 38; case '-': return 39;
    case '!': return 40; case '.': return 41; case ',': return 42;
    case '+': return 43; case '(': return 44; case ')': return 45;
    case '?': return 46; default:  return 0;
  }
}

static uint8_t next_glyph(const unsigned char **sp, uint8_t *dia) {
  unsigned char c = **sp;
  *dia = 0;
  if (!c) return 0;
  (*sp)++;
  if (c == 0xC3 && **sp) {
    unsigned char b = *(*sp)++;
    if (b == 0x87 || b == 0xA7) { *dia = 4; return 3; }
    if (b == 0x96 || b == 0xB6) { *dia = 2; return 15; }
    if (b == 0x9C || b == 0xBC) { *dia = 2; return 21; }
    return 0;
  }
  if (c == 0xC4 && **sp) {
    unsigned char b = *(*sp)++;
    if (b == 0x9E || b == 0x9F) { *dia = 3; return 7; }
    if (b == 0xB0)              { *dia = 1; return 9; }
    if (b == 0xB1)              { return 9; }
    return 0;
  }
  if (c == 0xC5 && **sp) {
    unsigned char b = *(*sp)++;
    if (b == 0x9E || b == 0x9F) { *dia = 4; return 19; }
    return 0;
  }
  return char_idx(c);
}

static void draw_text_s(int x, int y, const char *s, uint8_t col, int sc) {
  const unsigned char *p = (const unsigned char *)s;
  int cx = x, r, c;
  while (*p) {
    uint8_t dia = 0, idx = next_glyph(&p, &dia);
    if (idx) {
      for (r = 0; r < 5; r++)
        for (c = 0; c < 4; c++)
          if (FONT4X5[idx][r] & (1u << (3 - c)))
            fill_rect(cx + c * sc, y + r * sc, sc, sc, col);
      if (dia == 1) fill_rect(cx + sc, y - 2 * sc, sc, sc, col);
      else if (dia == 2) { fill_rect(cx, y - 2 * sc, sc, sc, col); fill_rect(cx + 3 * sc, y - 2 * sc, sc, sc, col); }
      else if (dia == 3) fill_rect(cx + sc, y - 2 * sc, 2 * sc, sc, col);
      else if (dia == 4) fill_rect(cx + sc, y + 5 * sc, sc, sc, col);
    }
    cx += 5 * sc;
  }
}

static void draw_text(int x, int y, const char *s, uint8_t col) { draw_text_s(x, y, s, col, 1); }

static int text_w(const char *s, int sc) {
  const unsigned char *p = (const unsigned char *)s;
  int n = 0;
  while (*p) { uint8_t d = 0; (void)next_glyph(&p, &d); n++; }
  return n > 0 ? n * 5 * sc - sc : 0;
}

static void draw_center(int y, const char *s, uint8_t col, int sc) {
  draw_text_s((SW - text_w(s, sc)) / 2, y, s, col, sc);
}

static void fmt_dm_pair(char *b, int a, int c, char sep, const char *sfx) {
  int i = 0;
  if (a >= 100) b[i++] = (char)('0' + (a / 100));
  b[i++] = (char)('0' + ((a / 10) % 10)); b[i++] = '.'; b[i++] = (char)('0' + (a % 10));
  b[i++] = sep;
  if (c >= 100) b[i++] = (char)('0' + (c / 100));
  b[i++] = (char)('0' + ((c / 10) % 10)); b[i++] = '.'; b[i++] = (char)('0' + (c % 10));
  while (*sfx) b[i++] = *sfx++;
  b[i] = '\0';
}

static void fmt_uint(char *b, int v) {
  char t[8]; int n = 0, i = 0;
  if (v <= 0) { b[0] = '0'; b[1] = '\0'; return; }
  while (v > 0 && n < 7) { t[n++] = (char)('0' + (v % 10)); v /= 10; }
  while (n > 0) b[i++] = t[--n];
  b[i] = '\0';
}

/* ---------------- Olcu ve Cakisma ---------------- */
static void item_size(const Item *it, int *w, int *h) {
  *w = (it->rot & 1u) ? it->bh : it->bw;
  *h = (it->rot & 1u) ? it->bw : it->bh;
}

static void clamp_item(Item *it) {
  int w, h;
  item_size(it, &w, &h);
  if (it->x < 0) it->x = 0;
  if (it->y < 0) it->y = 0;
  if (it->x + w > ROOM_W) it->x = (int16_t)(ROOM_W - w);
  if (it->y + h > ROOM_H) it->y = (int16_t)(ROOM_H - h);
}

static int item_rects(const Item *it, Rect out[2]) {
  int w, h, a = SOFA_ARM;
  item_size(it, &w, &h);
  if (it->type == T_LSOFA) {
    switch (it->rot & 3u) {
      case 0:
        out[0] = (Rect){it->x, it->y, (int16_t)w, (int16_t)a};
        out[1] = (Rect){(int16_t)(it->x + w - a), it->y, (int16_t)a, (int16_t)h};
        return 2;
      case 1:
        out[0] = (Rect){(int16_t)(it->x + w - a), it->y, (int16_t)a, (int16_t)h};
        out[1] = (Rect){it->x, (int16_t)(it->y + h - a), (int16_t)w, (int16_t)a};
        return 2;
      case 2:
        out[0] = (Rect){it->x, (int16_t)(it->y + h - a), (int16_t)w, (int16_t)a};
        out[1] = (Rect){it->x, it->y, (int16_t)a, (int16_t)h};
        return 2;
      default:
        out[0] = (Rect){it->x, it->y, (int16_t)a, (int16_t)h};
        out[1] = (Rect){it->x, it->y, (int16_t)w, (int16_t)a};
        return 2;
    }
  }
  out[0] = (Rect){it->x, it->y, (int16_t)w, (int16_t)h};
  return 1;
}

static int rects_ov(Rect a, Rect b) {
  return (a.x < b.x + b.w && a.x + a.w > b.x && a.y < b.y + b.h && a.y + a.h > b.y);
}

static int items_ov(const Item *a, const Item *b) {
  Rect ra[2], rb[2];
  int na, nb, i, j;
  if (!a->active || !b->active || !a->layer || !b->layer) return 0;
  na = item_rects(a, ra); nb = item_rects(b, rb);
  for (i = 0; i < na; i++)
    for (j = 0; j < nb; j++)
      if (rects_ov(ra[i], rb[j])) return 1;
  return 0;
}

static int item_collides(int idx) {
  int i;
  if (!items[idx].active || !items[idx].layer) return 0;
  for (i = 0; i < MAX_ITEMS; i++)
    if (i != idx && items_ov(&items[idx], &items[i])) return 1;
  return 0;
}

static int any_collision(void) {
  int i, j;
  for (i = 0; i < MAX_ITEMS; i++)
    for (j = i + 1; j < MAX_ITEMS; j++)
      if (items_ov(&items[i], &items[j])) return 1;
  return 0;
}

/* ---------------- Esya Cizimleri ---------------- */
static void draw_rug(int sx, int sy, int w, int h, uint8_t hi) {
  int i;
  fill_rect(sx, sy, w, h, C_RUG);
  draw_rect(sx, sy, w, h, C_RUG_B);
  draw_rect(sx + 3, sy + 3, w - 6, h - 6, C_RUG_A);
  draw_rect(sx + 4, sy + 4, w - 8, h - 8, C_RUG_B);
  for (i = 0; i < 6; i++) {
    fill_rect(sx + w / 2 - i, sy + h / 2 - (6 - i), i * 2 + 1, 1, C_RUG_A);
    fill_rect(sx + w / 2 - i, sy + h / 2 + (6 - i), i * 2 + 1, 1, C_RUG_A);
  }
  for (i = 2; i < h - 2; i += 4) {
    fill_rect(sx - 2, sy + i, 2, 1, C_RUG_F);
    fill_rect(sx + w, sy + i, 2, 1, C_RUG_F);
  }
  if (hi) draw_dashed(sx, sy, w, h, hi, (uint8_t)(frame_cnt >> 2));
}

static void draw_l_sofa(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
  int a = SOFA_ARM;
  uint8_t r = (uint8_t)(rot & 3u), ph = (uint8_t)(frame_cnt >> 2);
  if (r == 0) {
    fill_rect(sx + 2, sy + 2, w, a, C_SHD); fill_rect(sx + w - a + 2, sy + 2, a, h, C_SHD);
    fill_rect(sx, sy, w, a, C_SF_D); fill_rect(sx + w - a, sy, a, h, C_SF_D);
    fill_rect(sx + 4, sy + 6, w - 8, a - 8, C_SF_M); fill_rect(sx + w - a + 2, sy + 6, a - 8, h - 10, C_SF_M);
    fill_rect(sx + 26, sy + 6, 1, a - 8, C_SF_D); fill_rect(sx + w - a + 2, sy + 28, a - 8, 1, C_SF_D);
    fill_rect(sx + 1, sy + 1, w - 2, 5, C_SF_L); fill_rect(sx + w - 6, sy + 1, 5, h - 2, C_SF_L);
    fill_rect(sx + 1, sy + 1, 4, a - 2, C_SF_L); fill_rect(sx + w - a + 1, sy + h - 5, a - 2, 4, C_SF_L);
    fill_rect(sx + 8, sy + 7, 7, 6, C_P_TER); fill_rect(sx + w - 15, sy + 7, 7, 7, C_P_MUS);
    fill_rect(sx + w - 14, sy + 32, 6, 7, C_P_CRM);
    if (hi) { draw_dashed(sx, sy, w, a, hi, ph); draw_dashed(sx + w - a, sy, a, h, hi, ph); }
  } else if (r == 1) {
    fill_rect(sx + w - a + 2, sy + 2, a, h, C_SHD); fill_rect(sx + 2, sy + h - a + 2, w, a, C_SHD);
    fill_rect(sx + w - a, sy, a, h, C_SF_D); fill_rect(sx, sy + h - a, w, a, C_SF_D);
    fill_rect(sx + w - a + 2, sy + 4, a - 8, h - 8, C_SF_M); fill_rect(sx + 4, sy + h - a + 2, w - 10, a - 8, C_SF_M);
    fill_rect(sx + w - a + 2, sy + 26, a - 8, 1, C_SF_D); fill_rect(sx + 22, sy + h - a + 2, 1, a - 8, C_SF_D);
    fill_rect(sx + w - 6, sy + 1, 5, h - 2, C_SF_L); fill_rect(sx + 1, sy + h - 6, w - 2, 5, C_SF_L);
    fill_rect(sx + w - a + 1, sy + 1, a - 2, 4, C_SF_L); fill_rect(sx + 1, sy + h - a + 1, 4, a - 2, C_SF_L);
    fill_rect(sx + w - 15, sy + 8, 7, 7, C_P_TER); fill_rect(sx + w - 15, sy + h - 16, 7, 7, C_P_MUS);
    fill_rect(sx + 8, sy + h - 14, 7, 6, C_P_CRM);
    if (hi) { draw_dashed(sx + w - a, sy, a, h, hi, ph); draw_dashed(sx, sy + h - a, w, a, hi, ph); }
  } else if (r == 2) {
    fill_rect(sx + 2, sy + h - a + 2, w, a, C_SHD); fill_rect(sx + 2, sy + 2, a, h, C_SHD);
    fill_rect(sx, sy + h - a, w, a, C_SF_D); fill_rect(sx, sy, a, h, C_SF_D);
    fill_rect(sx + 6, sy + h - a + 2, w - 10, a - 8, C_SF_M); fill_rect(sx + 6, sy + 4, a - 8, h - 10, C_SF_M);
    fill_rect(sx + 48, sy + h - a + 2, 1, a - 8, C_SF_D); fill_rect(sx + 6, sy + 22, a - 8, 1, C_SF_D);
    fill_rect(sx + 1, sy + h - 6, w - 2, 5, C_SF_L); fill_rect(sx + 1, sy + 1, 5, h - 2, C_SF_L);
    fill_rect(sx + w - 5, sy + h - a + 1, 4, a - 2, C_SF_L); fill_rect(sx + 1, sy + 1, a - 2, 4, C_SF_L);
    fill_rect(sx + w - 15, sy + h - 15, 7, 6, C_P_TER); fill_rect(sx + 8, sy + h - 15, 7, 7, C_P_MUS);
    fill_rect(sx + 8, sy + 9, 6, 7, C_P_CRM);
    if (hi) { draw_dashed(sx, sy + h - a, w, a, hi, ph); draw_dashed(sx, sy, a, h, hi, ph); }
  } else {
    fill_rect(sx + 2, sy + 2, a, h, C_SHD); fill_rect(sx + 2, sy + 2, w, a, C_SHD);
    fill_rect(sx, sy, a, h, C_SF_D); fill_rect(sx, sy, w, a, C_SF_D);
    fill_rect(sx + 6, sy + 6, a - 8, h - 10, C_SF_M); fill_rect(sx + 6, sy + 6, w - 10, a - 8, C_SF_M);
    fill_rect(sx + 6, sy + 48, a - 8, 1, C_SF_D); fill_rect(sx + 22, sy + 6, 1, a - 8, C_SF_D);
    fill_rect(sx + 1, sy + 1, 5, h - 2, C_SF_L); fill_rect(sx + 1, sy + 1, w - 2, 5, C_SF_L);
    fill_rect(sx + 1, sy + h - 5, a - 2, 4, C_SF_L); fill_rect(sx + w - 5, sy + 1, 4, a - 2, C_SF_L);
    fill_rect(sx + 8, sy + h - 15, 7, 7, C_P_TER); fill_rect(sx + 8, sy + 8, 7, 7, C_P_MUS);
    fill_rect(sx + 28, sy + 8, 7, 6, C_P_CRM);
    if (hi) { draw_dashed(sx, sy, a, h, hi, ph); draw_dashed(sx, sy, w, a, hi, ph); }
  }
}

static void draw_dining(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
  int i;
  fill_rect(sx + 2, sy + 2, w, h, C_SHD);
  if ((rot & 1u) == 0) {
    for (i = 0; i < 3; i++) {
      int cx = sx + 5 + i * 17;
      fill_rect(cx, sy, 10, 9, C_CH_S); fill_rect(cx + 1, sy + 2, 8, 6, C_CH_L); fill_rect(cx + 1, sy, 8, 2, C_WD_D);
      fill_rect(cx, sy + h - 9, 10, 9, C_CH_S); fill_rect(cx + 1, sy + h - 8, 8, 6, C_CH_L); fill_rect(cx + 1, sy + h - 2, 8, 2, C_WD_D);
    }
    fill_rect(sx, sy + 8, w, h - 16, C_WD_D);
    fill_rect(sx + 2, sy + 10, w - 4, h - 20, C_WD_M);
    fill_rect(sx + 2, sy + 14, w - 4, 2, C_WD_L); fill_rect(sx + 2, sy + h - 16, w - 4, 2, C_WD_L);
    fill_rect(sx + 2, sy + h / 2 - 2, w - 4, 5, C_P_CRM);
  } else {
    for (i = 0; i < 3; i++) {
      int cy = sy + 5 + i * 17;
      fill_rect(sx, cy, 9, 10, C_CH_S); fill_rect(sx + 2, cy + 1, 6, 8, C_CH_L); fill_rect(sx, cy + 1, 2, 8, C_WD_D);
      fill_rect(sx + w - 9, cy, 9, 10, C_CH_S); fill_rect(sx + w - 8, cy + 1, 6, 8, C_CH_L); fill_rect(sx + w - 2, cy + 1, 2, 8, C_WD_D);
    }
    fill_rect(sx + 8, sy, w - 16, h, C_WD_D);
    fill_rect(sx + 10, sy + 2, w - 20, h - 4, C_WD_M);
    fill_rect(sx + 14, sy + 2, 2, h - 4, C_WD_L); fill_rect(sx + w - 16, sy + 2, 2, h - 4, C_WD_L);
    fill_rect(sx + w / 2 - 2, sy + 2, 5, h - 4, C_P_CRM);
  }
  fill_circle(sx + w / 2, sy + h / 2, 3, C_LF_M);
  put_px(sx + w / 2, sy + h / 2, C_P_MUS);
  if (hi) draw_dashed(sx, sy, w, h, hi, (uint8_t)(frame_cnt >> 2));
}

static void draw_coffee(int sx, int sy, int w, int h, uint8_t hi) {
  fill_rect(sx + 2, sy + 2, w, h, C_SHD);
  fill_rect(sx, sy, w, h, C_WD_D);
  fill_rect(sx + 2, sy + 2, w - 4, h - 4, C_WD_L);
  fill_rect(sx + 2, sy + h / 2, w - 4, 1, C_WD_M);
  fill_rect(sx + 5, sy + 4, 7, 5, C_BK_B); fill_rect(sx + 6, sy + 5, 5, 3, C_P_CRM);
  fill_circle(sx + w - 7, sy + h - 6, 2, C_WHT); put_px(sx + w - 7, sy + h - 6, C_WD_D);
  if (hi) draw_dashed(sx, sy, w, h, hi, (uint8_t)(frame_cnt >> 2));
}

static void draw_tv(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
  fill_rect(sx + 1, sy + 2, w, h, C_SHD);
  fill_rect(sx, sy, w, h, C_WD_D);
  fill_rect(sx + 1, sy + 1, w - 2, h - 2, C_WD_L);
  if ((rot & 1u) == 0) { fill_rect(sx + 6, sy + 4, w - 12, 4, C_TV_D); fill_rect(sx + 8, sy + 5, w / 3, 1, C_TV_G); }
  else { fill_rect(sx + 4, sy + 6, 4, h - 12, C_TV_D); fill_rect(sx + 5, sy + 8, 1, h / 3, C_TV_G); }
  if (hi) draw_dashed(sx, sy, w, h, hi, (uint8_t)(frame_cnt >> 2));
}

static void draw_shelf(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
  static const uint8_t bc[4] = {C_BK_R, C_BK_B, C_BK_G, C_BK_Y};
  int i;
  fill_rect(sx + 1, sy + 1, w, h, C_SHD);
  fill_rect(sx, sy, w, h, C_WD_D);
  fill_rect(sx + 1, sy + 1, w - 2, h - 2, C_WD_M);
  if ((rot & 1u) == 0) { for (i = 2; i < w - 5; i += 4) fill_rect(sx + i, sy + 2, 3, h - 4, bc[(i >> 2) & 3]); }
  else { for (i = 2; i < h - 5; i += 4) fill_rect(sx + 2, sy + i, w - 4, 3, bc[(i >> 2) & 3]); }
  if (hi) draw_dashed(sx, sy, w, h, hi, (uint8_t)(frame_cnt >> 2));
}

static void draw_chair(int sx, int sy, int w, int h, uint8_t rot, uint8_t hi) {
  fill_rect(sx + 2, sy + 2, w, h, C_SHD);
  fill_rect(sx, sy, w, h, C_SF_D);
  fill_rect(sx + 3, sy + 3, w - 6, h - 6, C_CH_L);
  switch (rot & 3u) {
    case 0: fill_rect(sx + 1, sy + 1, w - 2, 5, C_P_TER); break;
    case 1: fill_rect(sx + w - 6, sy + 1, 5, h - 2, C_P_TER); break;
    case 2: fill_rect(sx + 1, sy + h - 6, w - 2, 5, C_P_TER); break;
    default: fill_rect(sx + 1, sy + 1, 5, h - 2, C_P_TER); break;
  }
  fill_rect(sx + w / 2 - 3, sy + h / 2 - 2, 6, 5,
