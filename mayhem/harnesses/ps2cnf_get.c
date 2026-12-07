/* Test helper (not a fuzz target): print the boot file src/ps2cnf.c finds in a SYSTEM.CNF. */
#include <stdio.h>
#include "ps2cnf.h"

int main(int argc, char **argv)
{
    char boot[CNF_PATH_LEN_MAX + 1] = {0};
    if (argc != 2)
        return 2;
    int r = ps2cnfGetBootFile(argv[1], boot);
    printf("%d %s\n", r, boot);
    return 0;
}
