/* Fuzz pc/opl2iso's USBExtreme game list reader (ul.cfg) — listGames() and findGame().
 *
 * opl2iso reads ./ul.cfg from the current directory (that is its CLI contract), so the harness moves into
 * a private temp dir under $TMPDIR once, writes each input there as ul.cfg, then lists the games (what
 * `opl2iso -list` does) and looks one up by each of the forms findGame() accepts: the bare game ID,
 * the "ul."-prefixed image name, a game name, and a dragged-in part-file name. opl2iso.c is compiled with
 * -Dmain=opl2iso_main. Nothing but the rewritten ul.cfg is kept between inputs. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "opl2iso.h"

int listGames(void);
int findGame(const char *gameid, cfg_t *item);

static int g_ready;

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_ready) {
        const char *tmp = getenv("TMPDIR");
        char tmpl[4096];
        snprintf(tmpl, sizeof(tmpl), "%s/fuzz_opl2iso.XXXXXX", (tmp && *tmp) ? tmp : "/tmp");
        if (!mkdtemp(tmpl) || chdir(tmpl) != 0)
            abort();
        g_ready = 1;
    }
    FILE *f = fopen("ul.cfg", "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    fclose(f);

    static const char *ids[] = {"SLUS_123.45", "ul.SLUS_123.45", "My Game", "ul.1C5EB8C8.SLUS_123.45.00"};
    listGames();
    for (size_t i = 0; i < sizeof(ids) / sizeof(ids[0]); i++) {
        cfg_t item;
        findGame(ids[i], &item);
    }
    return 0;
}
