/* Run from sim/: make out/brandtest && ./out/brandtest */
#include <assert.h>
#include <stdio.h>
#include "../fos.h"

void sim_fonts(void);

enum { WIDTH = 320, HEIGHT = 72, BASE = 54 };
static uint8_t pixels[HEIGHT][WIDTH], expected[HEIGHT][WIDTH];

static void check_font(const struct fos_font *font, int legacy)
{
    struct fos_canvas cv;
    fos_canvas_init(&cv, pixels[0], WIDTH, WIDTH, HEIGHT);
    fcol ink = FC(RAMP_GRAY, 240);
    uint8_t map[16];
    for (int i = 0; i < 16; i++) map[i] = i;

    /* In this copy only, hide the new slot to exercise the v1 font fallback. */
    struct fos_font f = *font;
    uint8_t lut[256];
    memcpy(lut, f.lut, sizeof(lut));
    assert(lut[FOS_GLYPH_E_DIAERESIS] != 0xff);
    if (legacy) lut[FOS_GLYPH_E_DIAERESIS] = 0xff;
    f.lut = lut;
    const char *reference = legacy ? "FilmwerkEOS" : "Filmw" "\x8a" "rkEOS";
    int w = fos_text_w(&f, FOS_NAME, 0);
    assert(w > 0 && w < WIDTH && w == fos_text_w(&f, reference, 0));
    memset(pixels, 0, sizeof(pixels));
    assert(fos_text(&cv, &f, 0, BASE, reference, ink, OPAQUE, 0) == w);
    memcpy(expected, pixels, sizeof(expected));
    memset(pixels, 0, sizeof(pixels));
    assert(fos_text(&cv, &f, 0, BASE, FOS_NAME, ink, OPAQUE, 0) == w);
    assert(memcmp(expected, pixels, sizeof(expected)) == 0);

    /* The diaeresis must deposit ink above an ordinary e on both renderers. */
    int e_top = BASE + f.glyphs[lut['e']].oy;
    memset(pixels, 0, sizeof(pixels));
    fos_text(&cv, &f, 0, BASE, "ë", ink, OPAQUE, 0);
    int ui_accent = 0, hud_accent = 0;
    for (int y = 0; y < e_top; y++)
        for (int x = 0; x < WIDTH; x++) ui_accent |= pixels[y][x];
    memset(pixels, 0, sizeof(pixels));
    assert(fos_text_map(pixels[0], WIDTH, WIDTH, HEIGHT, &f, 0, BASE, "ë", map, 0)
           == fos_text_w(&f, "ë", 0));
    for (int y = 0; y < e_top; y++)
        for (int x = 0; x < WIDTH; x++) hud_accent |= pixels[y][x];
    assert(!!ui_accent == !legacy && !!hud_accent == !legacy);

    /* Truncated input and fitting a word at either side of its UTF-8 glyph. */
    assert(fos_text_w(&f, "e" "\xc3", 0) == fos_text_w(&f, "e", 0));
    assert(fos_text_fit(&cv, &f, 0, BASE, "ërk", ink, OPAQUE, 0, 0) == 0);
    for (int limit = 0; limit <= w; limit++)
        assert(fos_text_fit(&cv, &f, -2, BASE, FOS_NAME, ink, OPAQUE, 0, limit) <= limit);
}

int main(void)
{
    fos_gfx_init();
    sim_fonts();
    const struct fos_font *fonts[] = {
        &fos_font_xs, &fos_font_sm, &fos_font_md, &fos_font_mdb, &fos_font_lg, &fos_font_xl
    };
    for (unsigned i = 0; i < sizeof(fonts) / sizeof(fonts[0]); i++)
    {
        check_font(fonts[i], 0);
        check_font(fonts[i], 1);
    }
    puts("brandtest: six faces, canvas and HUD, UTF-8, fitting and legacy fallback passed");
    return 0;
}
