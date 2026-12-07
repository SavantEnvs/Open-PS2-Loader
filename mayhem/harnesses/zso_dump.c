/* Test helper (not a fuzz target): decompress a .zso image to stdout through modules/isofs/zso.c, reading
 * up to 16 sectors per call as the IOP driver does. Used by mayhem/test.sh as a known-answer check. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "zso.h"

static FILE *g_f;

void *ziso_alloc(u32 size) { return aligned_alloc(64, ((size_t)size + 63) & ~(size_t)63); }

int read_raw_data(u8 *addr, u32 size, u32 offset, u32 shift)
{
    if (fseeko(g_f, (off_t)offset << shift, SEEK_SET) != 0)
        return 0;
    return (int)fread(addr, 1, size, g_f);
}

int main(int argc, char **argv)
{
    struct { ZISO_header h; u32 first_block; } z;
    if (argc != 2 || !(g_f = fopen(argv[1], "rb")) || fread(&z, sizeof(z), 1, g_f) != 1 || z.h.magic != ZSO_MAGIC) {
        fprintf(stderr, "usage: zso_dump <file.zso>\n");
        return 2;
    }
    ziso_init(&z.h, z.first_block);
    static u8 buf[16 * 2048];
    for (u32 lsn = 0; lsn < ziso_total_block;) {
        unsigned int n = ziso_total_block - lsn < 16 ? ziso_total_block - lsn : 16;
        int r = ziso_read_sector(buf, lsn, n);
        if (r <= 0)
            return 1;
        fwrite(buf, 2048, r, stdout);
        lsn += r;
    }
    return 0;
}
