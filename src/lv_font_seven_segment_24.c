/*******************************************************************************
 * Size: 24 px
 * Bpp: 1
 * Opts: --font data/fonts/Seven Segment.ttf --size 24 --bpp 1 --format lvgl --output src/lv_font_seven_segment_24.c --range 0x20-0xFF
 ******************************************************************************/

#ifdef LV_LVGL_H_INCLUDE_SIMPLE
#include "lvgl.h"
#else
#include "lvgl/lvgl.h"
#endif

#ifndef LV_FONT_SEVEN_SEGMENT_24
#define LV_FONT_SEVEN_SEGMENT_24 1
#endif

#if LV_FONT_SEVEN_SEGMENT_24

/*-----------------
 *    BITMAPS
 *----------------*/

/*Store the image of the glyphs*/
static LV_ATTRIBUTE_LARGE_CONST const uint8_t glyph_bitmap[] = {
    /* Shared glyph bitmaps: scripts/compact_fonts.py */
    /* U+0020 " " */
    0x0,

    /* U+0021 "!" */
    0xff, 0xff, 0xff, 0xf3, 0xc0,

    /* U+0022 "\"" */
    0xff,

    /* U+0023 "#" */
    0x4, 0x80, 0x90, 0x36, 0x7f, 0xf1, 0xb0, 0x36,
    0x6, 0xc7, 0xff, 0x36, 0x4, 0x80, 0x90, 0x0,

    /* U+0024 "$" */
    0xc, 0x3, 0x3, 0xfb, 0x0, 0xc0, 0x30, 0xc,
    0x3, 0x0, 0xc0, 0x30, 0x3, 0xf8, 0x3, 0x0,
    0xc0, 0x30, 0xc, 0x3, 0x0, 0xc0, 0x33, 0xf8,
    0x30, 0xc, 0x0,

    /* U+0025 "%" */
    0x0, 0x10, 0x0, 0xc0, 0x3, 0x1c, 0x18, 0x88,
    0x42, 0x23, 0x8, 0x98, 0x22, 0x60, 0x73, 0x0,
    0xc, 0xe0, 0x64, 0x41, 0x11, 0xc, 0x44, 0x21,
    0x11, 0x83, 0x8c, 0x0, 0x30, 0x0, 0x80, 0x0,

    /* U+0026 "&" */
    0x3f, 0x0, 0x0, 0x0, 0x0, 0x0, 0x3, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0xc, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x30, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0xc0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x3, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xc, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x30,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x3f, 0x7,
    0xe0, 0xfc, 0x1f, 0xc0, 0xff, 0x0, 0x60, 0xc,
    0x1, 0x81, 0x8c, 0xc, 0x1, 0x80, 0x30, 0x6,
    0x6, 0x30, 0x30, 0x6, 0x0, 0xc0, 0x18, 0x18,
    0xc0, 0xc0, 0x18, 0x3, 0x0, 0x60, 0x63, 0x3,
    0x0, 0x60, 0xc, 0x1, 0x81, 0x8c, 0xc, 0x1,
    0x80, 0x30, 0x6, 0x6, 0x30, 0x30, 0x6, 0x0,
    0xc0, 0x18, 0x18, 0xc0, 0x3f, 0x18, 0x3, 0x0,
    0x1f, 0xc3, 0x0,

    /* U+0028 "(" */
    0x3f, 0x83, 0x6, 0xc, 0x18, 0x30, 0x60, 0x1,
    0x83, 0x6, 0xc, 0x18, 0x30, 0x60, 0x3e,

    /* U+0029 ")" */
    0xfc, 0xc, 0x18, 0x30, 0x60, 0xc1, 0x83, 0x0,
    0xc, 0x18, 0x30, 0x60, 0xc1, 0x83, 0xfc,

    /* U+002A "*" */
    0x18, 0x18, 0xff, 0x3c, 0x7e, 0xdb, 0x18, 0x0,

    /* U+002B "+" */
    0x0, 0x0, 0xc, 0x0, 0x30, 0x0, 0xc0, 0x3,
    0x0, 0xc, 0xf, 0xef, 0xc0, 0xc0, 0x3, 0x0,
    0xc, 0x0, 0x30, 0x0, 0xc0, 0x0, 0x0,

    /* U+002C "," */
    0x7f, 0x0,

    /* U+002D "-" */
    0xfe,

    /* U+002E "." */
    0xf0,

    /* U+002F "/" */
    0x0, 0x40, 0x8, 0x3, 0x0, 0x40, 0x18, 0x6,
    0x0, 0xc0, 0x30, 0x0, 0x1, 0x0, 0x20, 0xc,
    0x3, 0x0, 0x60, 0x18, 0x2, 0x0, 0x40, 0x0,

    /* U+0030 "0" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x3f, 0x0,

    /* U+0031 "1" */
    0xff, 0xff, 0x3f, 0xff, 0xc0,

    /* U+0032 "2" */
    0x3f, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc, 0x6,
    0x3, 0x3f, 0x60, 0x30, 0x18, 0xc, 0x6, 0x3,
    0x1, 0x80, 0x3f, 0x0,

    /* U+0033 "3" */
    0xff, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc, 0x6,
    0x3, 0xff, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc,
    0x6, 0x3, 0xff, 0x0,

    /* U+0034 "4" */
    0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc,
    0x6, 0x3, 0x0, 0x0,

    /* U+0035 "5" */
    0x3f, 0x60, 0x30, 0x18, 0xc, 0x6, 0x3, 0x1,
    0x80, 0x3f, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc,
    0x6, 0x3, 0x3f, 0x0,

    /* U+0036 "6" */
    0x3f, 0x60, 0x30, 0x18, 0xc, 0x6, 0x3, 0x1,
    0x80, 0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x3f, 0x0,

    /* U+0037 "7" */
    0xff, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc, 0x6,
    0x0, 0x0, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc,
    0x6, 0x3,

    /* U+0038 "8" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x3f, 0x0,

    /* U+0039 "9" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc,
    0x6, 0x3, 0x3f, 0x0,

    /* U+003A ":" */
    0xf0, 0x3c,

    /* U+003C "<" */
    0x10, 0x8c, 0x66, 0x31, 0x8, 0x2, 0x10, 0xc6,
    0x18, 0xc2, 0x10,

    /* U+003D "=" */
    0xff, 0xe0, 0x0, 0x0, 0x0, 0x0, 0x1, 0xff,
    0xc0,

    /* U+003E ">" */
    0x42, 0x18, 0xc2, 0x18, 0x42, 0x0, 0x84, 0x62,
    0x31, 0x88, 0x40,

    /* U+003F "?" */
    0x3f, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc, 0x6,
    0x7e, 0xc0, 0x60, 0x30, 0x18, 0x0, 0x0, 0x3,
    0x0, 0x0,

    /* U+0040 "@" */
    0x3f, 0x60, 0x70, 0x38, 0x1c, 0x7e, 0xc7, 0x63,
    0xb1, 0x18, 0x6c, 0x76, 0x3b, 0x1c, 0x76, 0x3,
    0x1, 0x80, 0x3f, 0x0,

    /* U+0041 "A" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x6,
    0x7e, 0xc1, 0xe0, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x6, 0x0,

    /* U+0042 "B" */
    0x7f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x7f, 0x0,

    /* U+0043 "C" */
    0x3f, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x3f,

    /* U+0044 "D" */
    0x7f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x7f, 0x0,

    /* U+0045 "E" */
    0x3f, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x3f, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x3f,

    /* U+0046 "F" */
    0x3f, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x3f,
    0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x0,

    /* U+0047 "G" */
    0x3f, 0x60, 0x30, 0x18, 0xc, 0x6, 0x3, 0x1,
    0x80, 0x1f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x3f, 0x0,

    /* U+0048 "H" */
    0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x0, 0x0,

    /* U+0049 "I" shares U+0031 */

    /* U+004A "J" */
    0x1, 0x80, 0xc0, 0x60, 0x30, 0x18, 0xc, 0x6,
    0x0, 0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x6, 0x7e,

    /* U+004B "K" */
    0xc1, 0xe1, 0xf0, 0xd8, 0xcc, 0xc6, 0xc3, 0x41,
    0x80, 0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0x0, 0x0,

    /* U+004C "L" */
    0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x0,
    0x0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0x3f,

    /* U+004D "M" */
    0x3e, 0xfb, 0xc, 0x3c, 0x30, 0xf0, 0xc3, 0xc3,
    0xf, 0xc, 0x3c, 0x30, 0xc0, 0x0, 0x0, 0x3,
    0x0, 0x3c, 0x0, 0xf0, 0x3, 0xc0, 0xf, 0x0,
    0x3c, 0x0, 0xf0, 0x3,

    /* U+004E "N" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x6,
    0x0, 0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x7, 0x83,

    /* U+004F "O" shares U+0030 */

    /* U+0050 "P" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x6,
    0x7e, 0xc0, 0x60, 0x30, 0x18, 0xc, 0x6, 0x3,
    0x0, 0x0,

    /* U+0051 "Q" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x9, 0x86, 0x3d, 0x80,

    /* U+0052 "R" */
    0x3f, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x60, 0x34, 0x1b, 0xc, 0xc6, 0x33,
    0xd, 0x87, 0xc1, 0x80,

    /* U+0053 "S" shares U+0035 */

    /* U+0054 "T" */
    0xf9, 0xf0, 0x60, 0x6, 0x0, 0x60, 0x6, 0x0,
    0x60, 0x6, 0x0, 0x0, 0x0, 0x0, 0x60, 0x6,
    0x0, 0x60, 0x6, 0x0, 0x60, 0x6, 0x0, 0x60,

    /* U+0055 "U" */
    0xc1, 0xe0, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x6,
    0x0, 0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf,
    0x6, 0x7e,

    /* U+0056 "V" */
    0xc1, 0xe0, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x0, 0x60, 0xf0, 0x68, 0x26, 0x31, 0x10,
    0xd8, 0x6c, 0x14, 0x0,

    /* U+0057 "W" */
    0xc0, 0xf, 0x0, 0x3c, 0x0, 0xf0, 0x3, 0xc0,
    0xf, 0x0, 0x3c, 0x0, 0xc0, 0x0, 0x0, 0x3,
    0xc, 0x3c, 0x30, 0xf0, 0xc3, 0xc3, 0xf, 0xc,
    0x3c, 0x30, 0xcf, 0xbe,

    /* U+0058 "X" */
    0x40, 0x90, 0x26, 0x19, 0x86, 0x21, 0xc, 0xc1,
    0x20, 0x48, 0x0, 0x4, 0x81, 0x20, 0xcc, 0x21,
    0x18, 0x66, 0x19, 0x2, 0x40, 0x80,

    /* U+0059 "Y" */
    0x0, 0x60, 0xf0, 0x78, 0x3c, 0x1e, 0xf, 0x7,
    0x83, 0x3f, 0x0, 0xc0, 0x60, 0x30, 0x18, 0xc,
    0x6, 0x3, 0x3f, 0x0,

    /* U+005A "Z" */
    0xff, 0x0, 0x20, 0x18, 0x6, 0x3, 0x0, 0x80,
    0x60, 0x10, 0x0, 0x2, 0x1, 0x80, 0xc0, 0x30,
    0x18, 0x6, 0x1, 0x0, 0x3f, 0xc0,

    /* U+005B "[" */
    0x7f, 0x83, 0x6, 0xc, 0x18, 0x30, 0x60, 0x1,
    0x83, 0x6, 0xc, 0x18, 0x30, 0x60, 0x7e,

    /* U+005C "\\" */
    0x40, 0x8, 0x1, 0x80, 0x10, 0x3, 0x0, 0x30,
    0x6, 0x0, 0x60, 0x0, 0x0, 0x40, 0x8, 0x1,
    0x80, 0x18, 0x3, 0x0, 0x30, 0x2, 0x0, 0x40,

    /* U+005D "]" shares U+0029 */

    /* U+005E "^" */
    0x7, 0x70, 0xf, 0xf, 0x1e, 0x1, 0xe8, 0x0,
    0x10,

    /* U+005F "_" */
    0xff, 0xf8,

    /* U+0061 "a" shares U+0041 */

    /* U+0062 "b" shares U+0042 */

    /* U+0063 "c" shares U+0043 */

    /* U+0064 "d" shares U+0044 */

    /* U+0065 "e" shares U+0045 */

    /* U+0066 "f" shares U+0046 */

    /* U+0067 "g" shares U+0047 */

    /* U+0068 "h" shares U+0048 */

    /* U+0069 "i" shares U+0031 */

    /* U+006A "j" shares U+004A */

    /* U+006B "k" shares U+004B */

    /* U+006C "l" shares U+004C */

    /* U+006D "m" shares U+004D */

    /* U+006E "n" shares U+004E */

    /* U+006F "o" shares U+0030 */

    /* U+0070 "p" shares U+0050 */

    /* U+0071 "q" shares U+0051 */

    /* U+0072 "r" shares U+0052 */

    /* U+0073 "s" shares U+0035 */

    /* U+0074 "t" shares U+0054 */

    /* U+0075 "u" shares U+0055 */

    /* U+0076 "v" shares U+0056 */

    /* U+0077 "w" shares U+0057 */

    /* U+0078 "x" shares U+0058 */

    /* U+0079 "y" shares U+0059 */

    /* U+007A "z" shares U+005A */

    /* U+007B "{" */
    0xf, 0x98, 0xc, 0x6, 0x3, 0x1, 0x80, 0xc0,
    0x60, 0xc0, 0x18, 0xc, 0x6, 0x3, 0x1, 0x80,
    0xc0, 0x60, 0xf, 0x80,

    /* U+007C "|" */
    0x3f, 0xff, 0xff, 0xff, 0xfc,

    /* U+007D "}" */
    0xfc, 0x3, 0x1, 0x80, 0xc0, 0x60, 0x30, 0x18,
    0xc, 0x1, 0x83, 0x1, 0x80, 0xc0, 0x60, 0x30,
    0x18, 0xc, 0xfc, 0x0,

    /* U+00A0 " " shares U+0020 */

    /* U+00A9 "©" */
    0x3f, 0x60, 0xf3, 0x7a, 0x3d, 0x1e, 0x8f, 0x37,
    0x83, 0xc1, 0x9f, 0x80,

    /* U+00AB "«" */
    0x11, 0x13, 0x33, 0x32, 0x66, 0x66, 0x44, 0x4c,
    0x0, 0x4c, 0x44, 0x66, 0x66, 0x32, 0x33, 0x11,
    0x11,

    /* U+00AD "­" shares U+0020 */

    /* U+00BB "»" */
    0x4c, 0x4c, 0x66, 0x66, 0x22, 0x33, 0x13, 0x11,
    0x0, 0x11, 0x13, 0x33, 0x22, 0x66, 0x66, 0x4c,
    0x4c,

    /* U+00C0 "À" shares U+0041 */

    /* U+00C1 "Á" */
    0x1, 0x0, 0xc0, 0x60, 0x10, 0x0, 0xf, 0xec,
    0x7, 0x1, 0xc0, 0x70, 0x1c, 0x7, 0x1, 0x3f,
    0xb0, 0x1c, 0x7, 0x1, 0xc0, 0x70, 0x1c, 0x7,
    0x1, 0x0, 0x40,

    /* U+00C2 "Â" shares U+0041 */

    /* U+00C3 "Ã" shares U+0041 */

    /* U+00C4 "Ä" */
    0x36, 0x1b, 0x0, 0xf, 0xec, 0x1e, 0xf, 0x7,
    0x83, 0xc1, 0xe0, 0xdf, 0xd8, 0x3c, 0x1e, 0xf,
    0x7, 0x83, 0xc1, 0xe0, 0xc0, 0x0,

    /* U+00C7 "Ç" */
    0x7f, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0, 0xc0,
    0x7f, 0x0, 0x18, 0x18,

    /* U+00C8 "È" shares U+0045 */

    /* U+00C9 "É" */
    0x6, 0xc, 0x18, 0x0, 0x3f, 0xc0, 0xc0, 0xc0,
    0xc0, 0xc0, 0xc0, 0xc0, 0x3f, 0xc0, 0xc0, 0xc0,
    0xc0, 0xc0, 0xc0, 0xc0, 0x3f,

    /* U+00CB "Ë" */
    0x66, 0x66, 0x0, 0x3f, 0xc0, 0xc0, 0xc0, 0xc0,
    0xc0, 0xc0, 0xc0, 0x3f, 0xc0, 0xc0, 0xc0, 0xc0,
    0xc0, 0xc0, 0xc0, 0x3f,

    /* U+00CC "Ì" shares U+0031 */

    /* U+00CD "Í" shares U+0031 */

    /* U+00CE "Î" shares U+0031 */

    /* U+00D2 "Ò" */
    0xc, 0x4, 0x6, 0x0, 0x3, 0xf6, 0xf, 0x7,
    0x83, 0xc1, 0xe0, 0xf0, 0x78, 0x30, 0x6, 0xf,
    0x7, 0x83, 0xc1, 0xe0, 0xf0, 0x78, 0x33, 0xf0,

    /* U+00D3 "Ó" shares U+0030 */

    /* U+00D4 "Ô" shares U+0030 */

    /* U+00D5 "Õ" shares U+0030 */

    /* U+00D6 "Ö" */
    0x36, 0x1b, 0x0, 0xf, 0xec, 0x1e, 0xf, 0x7,
    0x83, 0xc1, 0xe0, 0xf0, 0x60, 0xc, 0x1e, 0xf,
    0x7, 0x83, 0xc1, 0xe0, 0xf0, 0x6f, 0xe0,

    /* U+00D9 "Ù" */
    0xc, 0x4, 0x6, 0x0, 0xc, 0x1e, 0xf, 0x7,
    0x83, 0xc1, 0xe0, 0xf0, 0x78, 0x30, 0x0, 0x3,
    0x7, 0x83, 0xc1, 0xe0, 0xf0, 0x78, 0x33, 0xf0,

    /* U+00DA "Ú" shares U+0055 */

    /* U+00DC "Ü" */
    0x0, 0x1b, 0x0, 0x0, 0xc, 0x1e, 0xf, 0x7,
    0x83, 0xc1, 0xe0, 0xf0, 0x60, 0x0, 0x6, 0xf,
    0x7, 0x83, 0xc1, 0xe0, 0xf0, 0x6f, 0xe0,

    /* U+00DF "ß" */
    0xfe, 0x3, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3,
    0xfe, 0x3, 0x33, 0x33, 0x33, 0x33, 0x33, 0x3,
    0xfe,

    /* U+00E0 "à" shares U+0041 */

    /* U+00E1 "á" shares U+0041 */

    /* U+00E2 "â" shares U+0041 */

    /* U+00E3 "ã" shares U+0041 */

    /* U+00E4 "ä" shares U+0041 */

    /* U+00E7 "ç" shares U+00C7 */

    /* U+00E8 "è" shares U+0045 */

    /* U+00E9 "é" shares U+0045 */

    /* U+00EA "ê" shares U+0045 */

    /* U+00EC "ì" shares U+0031 */

    /* U+00ED "í" shares U+0031 */

    /* U+00EE "î" shares U+0031 */

    /* U+00F2 "ò" shares U+0030 */

    /* U+00F3 "ó" shares U+0030 */

    /* U+00F4 "ô" shares U+0030 */

    /* U+00F5 "õ" shares U+0030 */

    /* U+00F6 "ö" shares U+00D6 */

    /* U+00F7 "÷" */
    0xc, 0x3, 0x0, 0x0, 0x0, 0xff, 0xc0, 0x0,
    0x0, 0x30, 0xc, 0x0,

    /* U+00F9 "ù" shares U+0055 */

    /* U+00FA "ú" shares U+0055 */

    /* U+00FC "ü" shares U+00DC */

    /* U+00FD "ý" shares U+0059 */

};


/*---------------------
 *  GLYPH DESCRIPTION
 *--------------------*/

static const lv_font_fmt_txt_glyph_dsc_t glyph_dsc[] = {
    {.bitmap_index = 0, .adv_w = 0, .box_w = 0, .box_h = 0, .ofs_x = 0, .ofs_y = 0} /* id = 0 reserved */,
    {.bitmap_index = 0, .adv_w = 115, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 6, .adv_w = 108, .box_w = 4, .box_h = 2, .ofs_x = 1, .ofs_y = 15},
    {.bitmap_index = 7, .adv_w = 210, .box_w = 11, .box_h = 11, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 23, .adv_w = 193, .box_w = 10, .box_h = 21, .ofs_x = 1, .ofs_y = -2},
    {.bitmap_index = 50, .adv_w = 270, .box_w = 14, .box_h = 18, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 82, .adv_w = 908, .box_w = 54, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 197, .adv_w = 146, .box_w = 7, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 212, .adv_w = 146, .box_w = 7, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 227, .adv_w = 158, .box_w = 8, .box_h = 8, .ofs_x = 1, .ofs_y = 12},
    {.bitmap_index = 235, .adv_w = 254, .box_w = 14, .box_h = 13, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 258, .adv_w = 89, .box_w = 3, .box_h = 3, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 260, .adv_w = 156, .box_w = 7, .box_h = 1, .ofs_x = 1, .ofs_y = 8},
    {.bitmap_index = 261, .adv_w = 71, .box_w = 2, .box_h = 2, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 262, .adv_w = 208, .box_w = 11, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 311, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 331, .adv_w = 175, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 351, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 371, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 391, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 411, .adv_w = 175, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 429, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 449, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 469, .adv_w = 71, .box_w = 2, .box_h = 7, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 471, .adv_w = 111, .box_w = 5, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 482, .adv_w = 211, .box_w = 11, .box_h = 6, .ofs_x = 1, .ofs_y = 4},
    {.bitmap_index = 491, .adv_w = 111, .box_w = 5, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 502, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 520, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 558, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 578, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 595, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 615, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 632, .adv_w = 175, .box_w = 8, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 648, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 668, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 688, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 706, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 726, .adv_w = 175, .box_w = 8, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 742, .adv_w = 263, .box_w = 14, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 770, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 788, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 806, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 826, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 371, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 846, .adv_w = 225, .box_w = 12, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 870, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 888, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 908, .adv_w = 263, .box_w = 14, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 936, .adv_w = 193, .box_w = 10, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 958, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 978, .adv_w = 193, .box_w = 10, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1000, .adv_w = 146, .box_w = 7, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1015, .adv_w = 208, .box_w = 11, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 212, .adv_w = 146, .box_w = 7, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1039, .adv_w = 316, .box_w = 17, .box_h = 4, .ofs_x = 1, .ofs_y = 7},
    {.bitmap_index = 1048, .adv_w = 239, .box_w = 13, .box_h = 1, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 558, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 578, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 595, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 615, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 632, .adv_w = 175, .box_w = 8, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 648, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 668, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 688, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 706, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 726, .adv_w = 175, .box_w = 8, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 742, .adv_w = 263, .box_w = 14, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 770, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 788, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 806, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 826, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 371, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 846, .adv_w = 225, .box_w = 12, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 870, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 888, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 908, .adv_w = 263, .box_w = 14, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 936, .adv_w = 193, .box_w = 10, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 958, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 978, .adv_w = 193, .box_w = 10, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1050, .adv_w = 184, .box_w = 9, .box_h = 17, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 1070, .adv_w = 71, .box_w = 2, .box_h = 19, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1075, .adv_w = 184, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 0, .adv_w = 276, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1095, .adv_w = 192, .box_w = 9, .box_h = 10, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1107, .adv_w = 173, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 0, .adv_w = 0, .box_w = 1, .box_h = 1, .ofs_x = 0, .ofs_y = 0},
    {.bitmap_index = 1124, .adv_w = 173, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 1141, .adv_w = 193, .box_w = 10, .box_h = 21, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 1168, .adv_w = 193, .box_w = 9, .box_h = 19, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 1190, .adv_w = 175, .box_w = 8, .box_h = 20, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 615, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1210, .adv_w = 175, .box_w = 8, .box_h = 21, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1231, .adv_w = 175, .box_w = 8, .box_h = 20, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1251, .adv_w = 193, .box_w = 9, .box_h = 21, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1275, .adv_w = 193, .box_w = 9, .box_h = 20, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1298, .adv_w = 193, .box_w = 9, .box_h = 21, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 870, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1322, .adv_w = 193, .box_w = 9, .box_h = 20, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1345, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 540, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 1},
    {.bitmap_index = 1190, .adv_w = 175, .box_w = 8, .box_h = 20, .ofs_x = 1, .ofs_y = -3},
    {.bitmap_index = 615, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 615, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 615, .adv_w = 175, .box_w = 8, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 306, .adv_w = 71, .box_w = 2, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 286, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1275, .adv_w = 193, .box_w = 9, .box_h = 20, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1362, .adv_w = 211, .box_w = 10, .box_h = 9, .ofs_x = 2, .ofs_y = 0},
    {.bitmap_index = 870, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 870, .adv_w = 193, .box_w = 9, .box_h = 16, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 1322, .adv_w = 193, .box_w = 9, .box_h = 20, .ofs_x = 1, .ofs_y = 0},
    {.bitmap_index = 958, .adv_w = 193, .box_w = 9, .box_h = 17, .ofs_x = 1, .ofs_y = 0}
};

/*---------------------
 *  CHARACTER MAPPING
 *--------------------*/

static const uint16_t unicode_list_4[] = {
    0x0, 0x9, 0xb, 0xd, 0x1b
};

static const uint8_t glyph_id_ofs_list_5[] = {
    0, 1, 2, 3, 4, 0, 0, 5,
    6, 7, 0, 8, 9, 10, 11, 0,
    0, 0, 12, 13, 14, 15, 16, 0,
    0, 17, 18, 0, 19, 0, 0, 20,
    21, 22, 23, 24, 25, 0, 0, 26,
    27, 28, 29, 0, 30, 31, 32, 0,
    0, 0, 33, 34, 35, 36, 37, 38,
    0, 39, 40, 0, 41, 42
};

/*Collect the unicode lists and glyph_id offsets*/
static const lv_font_fmt_txt_cmap_t cmaps[] =
{
    {
        .range_start = 32, .range_length = 7, .glyph_id_start = 1,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 40, .range_length = 19, .glyph_id_start = 8,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 60, .range_length = 36, .glyph_id_start = 27,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 97, .range_length = 29, .glyph_id_start = 63,
        .unicode_list = NULL, .glyph_id_ofs_list = NULL, .list_length = 0, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_TINY
    },
    {
        .range_start = 160, .range_length = 28, .glyph_id_start = 92,
        .unicode_list = unicode_list_4, .glyph_id_ofs_list = NULL, .list_length = 5, .type = LV_FONT_FMT_TXT_CMAP_SPARSE_TINY
    },
    {
        .range_start = 192, .range_length = 62, .glyph_id_start = 97,
        .unicode_list = NULL, .glyph_id_ofs_list = glyph_id_ofs_list_5, .list_length = 62, .type = LV_FONT_FMT_TXT_CMAP_FORMAT0_FULL
    }
};



/*--------------------
 *  ALL CUSTOM DATA
 *--------------------*/

#if LVGL_VERSION_MAJOR == 8
/*Store all the custom data of the font*/
static  lv_font_fmt_txt_glyph_cache_t cache;
#endif

#if LVGL_VERSION_MAJOR >= 8
static const lv_font_fmt_txt_dsc_t font_dsc = {
#else
static lv_font_fmt_txt_dsc_t font_dsc = {
#endif
    .glyph_bitmap = glyph_bitmap,
    .glyph_dsc = glyph_dsc,
    .cmaps = cmaps,
    .kern_dsc = NULL,
    .kern_scale = 0,
    .cmap_num = 6,
    .bpp = 1,
    .kern_classes = 0,
    .bitmap_format = 0,
#if LVGL_VERSION_MAJOR == 8
    .cache = &cache
#endif
};



/*-----------------
 *  PUBLIC FONT
 *----------------*/

/*Initialize a public general font descriptor*/
#if LVGL_VERSION_MAJOR >= 8
const lv_font_t lv_font_seven_segment_24 = {
#else
lv_font_t lv_font_seven_segment_24 = {
#endif
    .get_glyph_dsc = lv_font_get_glyph_dsc_fmt_txt,    /*Function pointer to get glyph's data*/
    .get_glyph_bitmap = lv_font_get_bitmap_fmt_txt,    /*Function pointer to get glyph's bitmap*/
    .line_height = 25,          /*The maximum line height required by the font*/
    .base_line = 3,             /*Baseline measured from the bottom of the line*/
#if !(LVGL_VERSION_MAJOR == 6 && LVGL_VERSION_MINOR == 0)
    .subpx = LV_FONT_SUBPX_NONE,
#endif
#if LV_VERSION_CHECK(7, 4, 0) || LVGL_VERSION_MAJOR >= 8
    .underline_position = -8,
    .underline_thickness = 1,
#endif
    .dsc = &font_dsc,          /*The custom font data. Will be accessed by `get_glyph_bitmap/dsc` */
#if LV_VERSION_CHECK(8, 2, 0) || LVGL_VERSION_MAJOR >= 9
    .fallback = NULL,
#endif
    .user_data = NULL,
};



#endif /*#if LV_FONT_SEVEN_SEGMENT_24*/

