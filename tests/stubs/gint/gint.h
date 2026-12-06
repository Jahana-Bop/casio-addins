/* NUR fuer den Syntax-Test am PC. Die echten Header kommen mit gint. */
#pragma once
#include <stdbool.h>
typedef struct { void *f; } gint_call_t;
#define GINT_CALL(fn, ...) ((gint_call_t){ (void *)(fn) })
int gint_world_switch(gint_call_t function);
void gint_osmenu(void);
void gint_setrestart(int restart);
void gint_poweroff(bool show_logo);
