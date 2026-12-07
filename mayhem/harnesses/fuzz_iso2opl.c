/* Fuzz pc/iso2opl's ISO9660 reader (pc/iso2opl/src/isofs.c) and its SYSTEM.CNF parser.
 *
 * The input is an ISO image. It follows what `iso2opl <iso> <dir> <name> DVD` does before it copies
 * anything: GetGameID() -> isofs_Init() on the file, isofs_Open("\SYSTEM.CNF;1") (volume descriptor,
 * directory cache, path lookup), isofs_Read(), ParseSYSTEMCNF() and the game-ID extraction. iso2opl.c is
 * compiled with -Dmain=iso2opl_main so its real functions are linked unchanged; write_parts() (which
 * copies the whole image to disk) is not called.
 *
 * isofs.c is #included (unity build, unchanged source) so the harness can reset its file-static state.
 * isofs.c opens a path, so the input is written to a temp file under $TMPDIR.
 *
 * Reset before every input, so a result depends only on that input:
 *   - CDVolDesc (file-static volume descriptor), isofs_fdhandles, the directory cache (isofs_Reset ->
 *     isofs_FlushCache), and iso2opl.c's systemcnf_buf (SYSTEM.CNF is read into it unterminated).
 *   - the function-static localVolDesc in isofs_GetVolumeDescriptor(): isofs_ReadSect's short-read result
 *     is ignored there, so an input shorter than 17 sectors would otherwise see the previous input's
 *     descriptor. The harness re-runs isofs_GetVolumeDescriptor() once over an all-zero in-memory image,
 *     which overwrites localVolDesc with zeros through upstream's own code.
 * Kept on purpose: the function-static path scratch buffers (dirname, pathcopy, filename, pathname) and
 * tocEntry. They are always written before they are read, and only from the constant "\SYSTEM.CNF;1"
 * path this harness opens, so they hold the same bytes for every input. */
#include "isofs.c"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

s64 GetGameID(char *isofile, int isBigEndian, short closeOnEnd, char *GameID);
extern u8 systemcnf_buf[65536];

static char g_path[4096];
static char g_zero_image[20 * 2048];

static void reset_isofs_state(void)
{
    isofs_Reset();
    memset(&CDVolDesc, 0, sizeof(CDVolDesc));
    memset(isofs_fdhandles, 0, sizeof(isofs_fdhandles));
    memset(systemcnf_buf, 0, sizeof(systemcnf_buf));
    /* localVolDesc: read sectors 16.. of an all-zero image through isofs_GetVolumeDescriptor() */
    g_fh_iso = fmemopen(g_zero_image, sizeof(g_zero_image), "rb");
    if (!g_fh_iso)
        abort();
    isofs_GetVolumeDescriptor();
    fclose(g_fh_iso);
    g_fh_iso = NULL;
    memset(&CDVolDesc, 0, sizeof(CDVolDesc));
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_path[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_path, sizeof(g_path), "%s/fuzz_iso2opl.%d.iso", (tmp && *tmp) ? tmp : "/tmp", (int)getpid());
    }
    reset_isofs_state();
    FILE *f = fopen(g_path, "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    fclose(f);

    char GameID[256];
    memset(GameID, 0, sizeof(GameID));
    GetGameID(g_path, 0, 1, GameID);
    isofs_Reset();
    unlink(g_path);
    return 0;
}
