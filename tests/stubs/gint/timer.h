/* NUR fuer den Syntax-Test am PC. */
#pragma once
#include <gint/gint.h>
enum { TIMER_ANY = -1, TIMER_CONTINUE = 0, TIMER_STOP = 1 };
int timer_configure(int timer, unsigned long delay, gint_call_t call);
void timer_start(int timer);
void timer_stop(int timer);
