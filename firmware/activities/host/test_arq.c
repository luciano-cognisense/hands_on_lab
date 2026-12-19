#include "act_arq.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int press(arq_t *a, int k) { arq_update(a, 0, 10); return arq_update(a, (uint16_t)(1u << k), 10); }
int main(void) {
    static hol_canvas_t c; arq_t a;
    arq_init(&a, 17, "OI", "", 0, "");
    press(&a, 4); press(&a, 3); press(&a, 4); assert(!strcmp(a.draft, "AB"));
    press(&a, 5); assert(!strcmp(a.draft, "A"));
    press(&a, 0); press(&a, 0); assert(a.key == 26); press(&a, 4); assert(!strcmp(a.draft, "A "));
    assert(press(&a, 7) == 1); arq_saved(&a, 1); assert(a.status == 1);
    arq_update(&a, 0, 10); assert(arq_update(&a, (1u << 6) | (1u << 7), 10) == 0);   // sair nao salva
    for (int i = 0; i < 100; i++) press(&a, 4);
    assert(strlen(a.draft) == 64);
    arq_init(&a, 16, "UM", "", 0, "");
    arq_set_site(&a, "UM"); assert(!a.received);
    arq_set_site(&a, "DOIS"); assert(a.received && a.changed > 0);
    assert(press(&a, 7) == 0);
    srand(5);
    static const char *text[] = {"", "HANDS ON LAB", "abc !\"#$%&'()*+,-./:;<=>?@[\\]^_`{|}~", "SEMESPACONENHUMNESTAFRASEMUITOCOMPRIDAQUEPRECISAQUEBRARNOMEIOAAAA"};
    for (int mode = 13; mode <= 17; mode++)
        for (int sd = 0; sd < 2; sd++)
            for (int t = 0; t < 4; t++) {
                arq_init(&a, mode, text[t], text[t], sd, text[(t + 1) % 4]);
                for (int i = 0; i < 300; i++) {
                    if (arq_update(&a, (uint16_t)(rand() & rand() & 0x3ff), rand() % 80)) arq_saved(&a, rand() & 1);
                    assert(a.key >= 0 && a.key < ARQ_KEYS && strlen(a.draft) <= 64);
                    if (i % 25 == 0) arq_render(&a, &c);
                }
            }
    puts("arq: OK");
    return 0;
}
