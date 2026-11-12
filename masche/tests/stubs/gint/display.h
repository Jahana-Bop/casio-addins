/* NUR fuer den Syntax-Test am PC. Die echten Header kommen mit gint. */
#pragma once
#include <stdint.h>
typedef struct font font_t;
#define DWIDTH 396
#define DHEIGHT 224
#define C_RGB(r,g,b) (((r)<<11)|((g)<<6)|(b))
enum { C_WHITE=0xffff, C_BLACK=0, C_NONE=-1, C_RED=0xf800, C_BLUE=0x001f };
enum { DTEXT_LEFT, DTEXT_CENTER, DTEXT_RIGHT };
enum { DTEXT_TOP, DTEXT_MIDDLE, DTEXT_BOTTOM };
void dclear(int color);
void dupdate(void);
void drect(int x1,int y1,int x2,int y2,int color);
void drect_border(int x1,int y1,int x2,int y2,int fill,int width,int border);
void dline(int x1,int y1,int x2,int y2,int color);
void dpixel(int x,int y,int color);
void dtext(int x,int y,int fg,char const *str);
void dtext_opt(int x,int y,int fg,int bg,int halign,int valign,char const *str,int size);
void dsize(char const *str, font_t const *font, int *w, int *h);
