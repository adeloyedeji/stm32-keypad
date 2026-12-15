/*
 * oled.c - SSD1306 128x64 OLED over I2C (SSD1306 datasheet Rev 1.1, §8.1.5
 * I2C interface, §10 commands, application note init sequence).
 *
 * Each I2C transfer starts with a control byte: 0x00 = commands follow,
 * 0x40 = display RAM data follows. Page addressing mode is used
 * (B0..B7 + column address), which also works on SH1106-based modules when
 * OLED_COL_OFFSET is set to 2 in config.h.
 *
 * A 1 KB frame buffer is drawn in RAM; oled_flush() compares it with a copy
 * of what the panel already shows and only sends the 8-pixel pages that
 * differ (a once-a-second clock update is ~4 pages, ~12 ms at 400 kHz).
 */
#include <string.h>
#include "oled.h"
#include "i2c.h"
#include "board.h"
#include "config.h"

extern const uint8_t FONT5X7[59][5];   /* ' '..'Z' */

static uint8_t addr;
static uint8_t fb[OLED_PAGES][OLED_W];
static uint8_t shown[OLED_PAGES][OLED_W];   /* what the panel RAM holds */
static uint8_t force;                       /* send every page next flush */

static int cmds(const uint8_t *c, uint32_t n)
{
    uint8_t buf[1 + 32];
    buf[0] = 0x00;                     /* Co=0, D/C#=0: command stream */
    memcpy(buf + 1, c, n);
    return i2c_write(I2C_BUS_OLED, addr, buf, n + 1);
}

uint8_t oled_address(void) { return addr; }

static uint8_t find(void)
{
    if (i2c_probe(I2C_BUS_OLED, 0x3C)) return 0x3C;
    if (i2c_probe(I2C_BUS_OLED, 0x3D)) return 0x3D;
    return 0;
}

static char *app_s(char *p, char *end, const char *s)
{
    while (*s && p < end - 1) *p++ = *s++;
    *p = 0;
    return p;
}
static char *app_hex(char *p, char *end, uint8_t v)
{
    static const char hx[] = "0123456789ABCDEF";
    char t[6] = { ' ', '0', 'x', hx[v >> 4], hx[v & 15], 0 };
    return app_s(p, end, t);
}

static char *scan(char *p, char *end, i2c_bus_t bus)
{
    int n = 0;
    for (uint8_t a = 0x08; a <= 0x77; a++)
        if (i2c_probe(bus, a)) { p = app_hex(p, end, a); n++; }
    if (!n) p = app_s(p, end, " none");
    return p;
}

void oled_diagnose(char *out, unsigned size)
{
    char *p = out, *end = out + size;
    int l = i2c_lines(I2C_BUS_OLED);
    p = app_s(p, end, "[oled] D7/D5 idle: SCL ");
    p = app_s(p, end, (l & 1) ? "high" : "LOW");
    p = app_s(p, end, ", SDA ");
    p = app_s(p, end, (l & 2) ? "high" : "LOW");
    p = app_s(p, end, ". Answering on D7/D5:");
    p = scan(p, end, I2C_BUS_OLED);
    p = app_s(p, end, ". On LCD bus D14/D15:");
    p = scan(p, end, I2C_BUS_LCD);
    app_s(p, end, "\n");
}

uint8_t oled_begin(void)
{
    i2c_init(I2C_BUS_OLED);
    addr = find();
    if (!addr) {                       /* long wires / weak pull-ups: try 100 kHz */
        i2c_set_hz(I2C_BUS_OLED, 100000u);
        addr = find();
        if (!addr) i2c_set_hz(I2C_BUS_OLED, 400000u);
    }
    if (!addr) return 0;

    static const uint8_t init[] = {
        0xAE,             /* display off                              */
        0xD5, 0x80,       /* clock divide / oscillator (reset value)  */
        0xA8, 0x3F,       /* multiplex ratio: 64 rows                 */
        0xD3, 0x00,       /* display offset 0                         */
        0x40,             /* start line 0                             */
        0x8D, 0x14,       /* charge pump on (no external 7-15 V)      */
        0x20, 0x02,       /* page addressing mode                     */
        0xA1,             /* segment remap: column 127 -> SEG0        */
        0xC8,             /* COM scan direction: remapped             */
        0xDA, 0x12,       /* COM pins: alternative, no L/R remap      */
        0x81, 0xCF,       /* contrast                                 */
        0xD9, 0xF1,       /* pre-charge period (internal charge pump) */
        0xDB, 0x40,       /* VCOMH deselect level                     */
        0xA4,             /* display follows RAM                      */
        0xA6,             /* normal (not inverted)                    */
    };
    if (cmds(init, sizeof init) != 0) { addr = 0; return 0; }
    oled_clear();
    force = 1;
    oled_flush();                      /* blank RAM while the panel is off */
    return addr;
}

void oled_power(int on)
{
    if (!addr) return;
    uint8_t c = on ? 0xAF : 0xAE;
    cmds(&c, 1);
}

void oled_clear(void)
{
    memset(fb, 0, sizeof fb);
}

static void set_pixel(int x, int y)
{
    if (x < 0 || x >= OLED_W || y < 0 || y >= OLED_H) return;
    fb[y >> 3][x] |= (uint8_t)(1u << (y & 7));
}

int oled_text_width(const char *s, int scale)
{
    int n = (int)strlen(s);
    return n ? n * 6 * scale - scale : 0;     /* 5 px + 1 px gap, no trailing gap */
}

/* Draws text with its top edge on the given 8-pixel page.
 * scale 1 = 5x7, 2 = 10x14, 3 = 15x21. */
void oled_text(int x, int page, const char *s, int scale)
{
    int y0 = page * 8;
    for (; *s; s++, x += 6 * scale) {
        char c = *s;
        if (c >= 'a' && c <= 'z') c = (char)(c - 32);
        if (c < ' ' || c > 'Z') c = '?';
        const uint8_t *g = FONT5X7[c - ' '];
        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 7; row++)
                if (g[col] & (1u << row))
                    for (int dx = 0; dx < scale; dx++)
                        for (int dy = 0; dy < scale; dy++)
                            set_pixel(x + col * scale + dx, y0 + row * scale + dy);
    }
}

void oled_hline(int x0, int x1, int y)
{
    for (int x = x0; x <= x1; x++) set_pixel(x, y);
}

void oled_flush(void)
{
    if (!addr) return;
    for (int p = 0; p < OLED_PAGES; p++) {
        if (!force && memcmp(fb[p], shown[p], OLED_W) == 0) continue;
        uint8_t pos[3] = {
            (uint8_t)(0xB0 | p),                               /* page      */
            (uint8_t)(0x00 | (OLED_COL_OFFSET & 0x0F)),        /* col low   */
            (uint8_t)(0x10 | (OLED_COL_OFFSET >> 4)),          /* col high  */
        };
        if (cmds(pos, 3) != 0) return;     /* retried on the next flush */
        uint8_t buf[1 + OLED_W];
        buf[0] = 0x40;                     /* Co=0, D/C#=1: data stream */
        memcpy(buf + 1, fb[p], OLED_W);
        if (i2c_write(I2C_BUS_OLED, addr, buf, sizeof buf) != 0) return;
        memcpy(shown[p], fb[p], OLED_W);
    }
    force = 0;
}
