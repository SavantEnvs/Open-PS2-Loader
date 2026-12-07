/* Fuzz OPL's config file parser, src/config.c (+ the file-buffer line reader in src/util.c).
 *
 * OPL reads conf_opl.cfg, conf_game.cfg, conf_network.cfg, per-game CFG/<ID>.cfg files and theme conf files
 * from memory card / USB / SMB / HDD through configRead(). The harness writes the input to a temp file,
 * configAlloc()s a set naming it, configRead()s it, then reads every parsed key back through each typed
 * getter OPL uses (configGetStr/Int/Color/StrCopy) plus configGetDiscIDBinary and the VMC getter, and frees
 * the set. src/*.c is compiled on the host against empty PS2SDK headers in mayhem/harnesses/ps2sdk_stub/,
 * with link stubs for GUI/HDD globals the parser never reaches. No state survives an input. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "include/opl.h"
#include "include/config.h"

static char g_path[4096];

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_path[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_path, sizeof(g_path), "%s/fuzz_config.%d.cfg", (tmp && *tmp) ? tmp : "/tmp", (int)getpid());
    }
    FILE *f = fopen(g_path, "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    fclose(f);

    config_set_t *set = configAlloc(CONFIG_GAME, NULL, g_path);
    configRead(set);
    for (struct config_value_t *v = set->head; v; v = v->next) {
        const char *s;
        int i;
        unsigned char color[3];
        char copy[CONFIG_KEY_VALUE_LEN];
        configGetStr(set, v->key, &s);
        configGetInt(set, v->key, &i);
        configGetColor(set, v->key, color);
        configGetStrCopy(set, v->key, copy, sizeof(copy));
    }
    unsigned char discid[5];
    configGetDiscIDBinary(set, discid);
    char vmc[CONFIG_KEY_VALUE_LEN];
    configGetVMC(set, vmc, sizeof(vmc), 0);
    configGetVMC(set, vmc, sizeof(vmc), 1);
    configFree(set);
    unlink(g_path);
    return 0;
}
