/* Fuzz OPL's cheat file parser, src/cheatman.c load_cheats() + set_cheats_list() (and the master-code
 * name matching in src/cheatconfig.c).
 *
 * OPL loads CHT/<GameID>.cht text files from the selected device when cheats are on. The harness writes the
 * input to a temp file, calls load_cheats(path) as the game launcher does, then set_cheats_list() which
 * packs the parsed codes into the list handed to the in-game core. load_cheats() clears gCheats itself and
 * set_cheats_list() clears gCheatList, so no state carries between inputs. src/*.c is compiled on the host
 * against empty PS2SDK headers (mayhem/harnesses/ps2sdk_stub/). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "include/cheatman.h"

static char g_path[4096];

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_path[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_path, sizeof(g_path), "%s/fuzz_cheats.%d.cht", (tmp && *tmp) ? tmp : "/tmp", (int)getpid());
    }
    FILE *f = fopen(g_path, "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    /* parse_buf() advances past the end of the buffer when the last line has no LF (cheatman.c:257,
     * `buf += len + 1` steps over the NUL), so a file without a trailing newline crashes on its first
     * byte. Every file then fails on that one bug and Mayhem's -runs=5 probe dies; end the file with a
     * newline, as real .cht files do, so the parser itself gets fuzzed. */
    if (size == 0 || data[size - 1] != '\n')
        fputc('\n', f);
    fclose(f);

    if (load_cheats(g_path) >= 0)
        set_cheats_list();
    unlink(g_path);
    return 0;
}
