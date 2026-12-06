/* NUR fuer den Syntax-Test am PC. Die echten Header kommen mit gint. */
#pragma once
enum { KEY_F1=1,KEY_F2,KEY_F3,KEY_F4,KEY_F5,KEY_F6,KEY_SHIFT,KEY_OPTN,KEY_VARS,KEY_MENU,KEY_LEFT,KEY_UP,
 KEY_ALPHA,KEY_SQUARE,KEY_POWER,KEY_EXIT,KEY_DOWN,KEY_RIGHT,KEY_XOT,KEY_LOG,KEY_LN,KEY_SIN,KEY_COS,KEY_TAN,
 KEY_FRAC,KEY_FD,KEY_LEFTP,KEY_RIGHTP,KEY_COMMA,KEY_ARROW,KEY_7,KEY_8,KEY_9,KEY_DEL,KEY_4,KEY_5,KEY_6,
 KEY_MUL,KEY_DIV,KEY_1,KEY_2,KEY_3,KEY_PLUS,KEY_MINUS,KEY_0,KEY_DOT,KEY_EXP,KEY_NEG,KEY_EXE,KEY_ACON };
typedef struct { int key; int type; int shift; int alpha; } key_event_t;
key_event_t getkey(void);
enum { KEYEV_NONE = 0, KEYEV_DOWN = 1, KEYEV_UP = 2, KEYEV_HOLD = 3 };
enum { GETKEY_MOD_SHIFT = 0x0001, GETKEY_MOD_ALPHA = 0x0002, GETKEY_BACKLIGHT = 0x0004, GETKEY_MENU = 0x0008,
       GETKEY_REP_ARROWS = 0x0010, GETKEY_MENU_DUPDATE = 0x0100, GETKEY_POWEROFF = 0x0400, GETKEY_DEFAULT = 0x05df };
key_event_t getkey_opt(int options, volatile int *timeout);
key_event_t pollevent(void);
void clearevents(void);
int keydown(int key);
