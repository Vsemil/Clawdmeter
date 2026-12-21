/*******************************************************************************
 * Size: 32 px
 * Bpp: 4
 * Opts: --font assets/GolosText-Regular.ttf -r 0x441 --size 32 --format lvgl --bpp 4 --no-compress -o firmware/src/font_golos_32_cyr.c --lv-include lvgl.h
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl.h"
#endif

#ifndef FONT_GOLOS_32_CYR
#define FONT_GOLOS_32_CYR 1
#endif

#if FONT_GOLOS_32_CYR

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* U+0441 "с" */
    0x0, 0x0, 0x28, 0xce, 0xfd, 0xa4, 0x0, 0x0,
    0x0, 0x7, 0xff, 0xff, 0xff, 0xff, 0xb1, 0x0,
    0x0, 0x9f, 0xff, 0xd9, 0x9b, 0xff, 0xfc, 0x0,
    0x6, 0xff, 0xe4, 0x0, 0x0, 0x2e, 0xff, 0x70,
    0xe, 0xff, 0x40, 0x0, 0x0, 0x2, 0xff, 0xe0,
    0x3f, 0xfc, 0x0, 0x0, 0x0, 0x0, 0x34, 0x40,
    0x7f, 0xf7, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x8f, 0xf5, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x8f, 0xf5, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x7f, 0xf6, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x6f, 0xf8, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x3f, 0xfd, 0x0, 0x0, 0x0, 0x0, 0x34, 0x40,
    0xd, 0xff, 0x50, 0x0, 0x0, 0x2, 0xff, 0xe0,
    0x6, 0xff, 0xf5, 0x0, 0x0, 0x2d, 0xff, 0x70,
    0x0, 0xbf, 0xff, 0xd9, 0x9b, 0xff, 0xfb, 0x0,
    0x0, 0x9, 0xff, 0xff, 0xff, 0xff, 0xa0, 0x0,
    0x0, 0x0, 0x39, 0xde, 0xfd, 0xa4, 0x0, 0x0
};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 279, .box_w = 16, .box_h = 17, .ofs_x = 1, .ofs_y = 0}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/



/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 1089, .range_length = 1, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

static const lv_font_fmt_txt_dsc_t font_dsc = {
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 1,
    .bpp = 4,
    .kern_classes = 0,
    .bitmap_format = 0
};

/*-----------------
 *  PUBLIC FONT
 *----------------*/

const lv_font_t font_golos_32_cyr = {
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,
    .release_glyph = NULL,
    .line_height = 17,
    .base_line = 0,
    .subpx = LV_FONT_SUBPX_NONE,
    .kerning = 0,
    .static_bitmap = 0,
    .underline_position = -2,
    .underline_thickness = 2,
    .dsc = &font_dsc,
    .fallback = NULL,
    .user_data = NULL,
};

#endif /*#if FONT_GOLOS_32_CYR*/
