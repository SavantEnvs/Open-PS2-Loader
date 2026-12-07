/* Fuzz OPL's USBExtreme game list loader, src/supportbase.c sbReadList() (+ sbRebuildULCfg()).
 *
 * Every BDM/USB, SMB and HDD-less device OPL lists games from has a ul.cfg of 64-byte USBExtreme records at the
 * device root. The harness makes a private device root under $TMPDIR once, writes each input there as ul.cfg,
 * and calls sbReadList(&list, "<root>/", &fsize, &count) exactly as the BDM/ETH device support does on a
 * refresh; it then writes the list back with sbRebuildULCfg() as the rename/delete path does, and frees it.
 * The root has no CD/ or DVD/ directory, so no ISO is mounted. src/*.c is compiled on the host against the
 * PS2SDK stand-ins in mayhem/harnesses/ps2sdk_stub/. Only ul.cfg (rewritten per input) is kept on disk. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "include/opl.h"
#include "include/supportbase.h"

static char g_root[4096];

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_root[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_root, sizeof(g_root) - 2, "%s/fuzz_supportbase.XXXXXX", (tmp && *tmp) ? tmp : "/tmp");
        if (!mkdtemp(g_root))
            abort();
        strcat(g_root, "/");
    }
    char path[4200];
    snprintf(path, sizeof(path), "%sul.cfg", g_root);
    FILE *f = fopen(path, "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    fclose(f);

    base_game_info_t *list = NULL;
    int fsize = 0, count = 0;
    sbReadList(&list, g_root, &fsize, &count);
    if (list && count > 0)
        sbRebuildULCfg(&list, g_root, count, 0);
    free(list);
    return 0;
}
