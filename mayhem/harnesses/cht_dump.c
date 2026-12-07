/* Test helper (not a fuzz target): parse a .cht file with src/cheatman.c and print the cheats + code list. */
#include <stdio.h>
#include "include/cheatman.h"

int main(int argc, char **argv)
{
    if (argc != 2 || load_cheats(argv[1]) < 0)
        return 1;
    for (int i = 0; i < MAX_CODES && gCheats[i].name[0]; i++) {
        printf("%s enabled=%d\n", gCheats[i].name, gCheats[i].enabled);
        for (int j = 0; j < MAX_CHEATLIST && gCheats[i].codes[j].addr; j++)
            printf("  %08X %08X\n", gCheats[i].codes[j].addr, gCheats[i].codes[j].val);
    }
    set_cheats_list();
    const u32 *l = GetCheatsList();
    int n = 0;
    while (n < MAX_CHEATLIST && l[n])
        n++;
    printf("list=%d\n", n);
    return 0;
}
