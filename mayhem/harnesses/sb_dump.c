/* Test helper (not a fuzz target): list the games src/supportbase.c sbReadList() reads from <dir>/ul.cfg. */
#include <stdio.h>
#include <stdlib.h>
#include "include/opl.h"
#include "include/supportbase.h"

int main(int argc, char **argv)
{
    base_game_info_t *list = NULL;
    int fsize = 0, count = 0;
    if (argc != 2)
        return 2;
    sbReadList(&list, argv[1], &fsize, &count);
    printf("fsize=%d count=%d\n", fsize, count);
    for (int i = 0; i < count; i++)
        printf("%s|%s|parts=%d|media=0x%02x|format=%d\n", list[i].startup, list[i].name, list[i].parts, list[i].media, list[i].format);
    free(list);
    return 0;
}
