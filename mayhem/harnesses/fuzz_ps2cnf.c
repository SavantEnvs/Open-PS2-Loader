/* Fuzz the EE frontend's SYSTEM.CNF boot-file parser, src/ps2cnf.c ps2cnfGetBootFile().
 *
 * OPL calls it on the SYSTEM.CNF of a mounted game disc/image to find the boot ELF. It takes a path, so the
 * input is written to a temp file under $TMPDIR. The output buffer is CNF_PATH_LEN_MAX bytes, as at every
 * caller, and heap-allocated so ASan sees an overrun. No state is kept between inputs. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "ps2cnf.h"

static char g_path[4096];

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_path[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_path, sizeof(g_path), "%s/fuzz_ps2cnf.%d.cnf", (tmp && *tmp) ? tmp : "/tmp", (int)getpid());
    }
    FILE *f = fopen(g_path, "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    fclose(f);

    char *boot = malloc(CNF_PATH_LEN_MAX);
    memset(boot, 0, CNF_PATH_LEN_MAX);
    ps2cnfGetBootFile(g_path, boot);
    free(boot);
    unlink(g_path);
    return 0;
}
