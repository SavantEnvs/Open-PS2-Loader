/* Test helper (not a fuzz target): parse a config file with src/config.c and print what OPL reads back. */
#include <stdio.h>
#include "include/opl.h"
#include "include/config.h"

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    config_set_t *set = configAlloc(CONFIG_GAME, NULL, argv[1]);
    if (!configRead(set))
        return 1;
    for (struct config_value_t *v = set->head; v; v = v->next)
        printf("%s=%s\n", v->key, v->val);
    int i = -1;
    unsigned char c[3] = {0};
    unsigned char id[5];
    configGetInt(set, "$Compatibility", &i);
    configGetColor(set, "bg_color", c);
    configGetDiscIDBinary(set, id);
    printf("int=%d color=%02x%02x%02x discid=%02x%02x%02x%02x%02x\n", i, c[0], c[1], c[2], id[0], id[1], id[2], id[3], id[4]);
    configFree(set);
    return 0;
}
