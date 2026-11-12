/* HALLO - kleinstmoegliches gint-Add-in zum Testen, ob gint auf dem Rechner laeuft. */
#include <gint/display.h>
#include <gint/keyboard.h>

int main(void)
{
    dclear(C_WHITE);
    dtext(10, 10, C_BLACK, "Hallo! gint laeuft auf diesem Rechner.");
    dtext(10, 30, C_BLACK, "Beliebige Taste: Ende");
    dupdate();
    getkey();
    return 1;
}
