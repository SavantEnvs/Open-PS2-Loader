/* Fuzz the ZSO (LZ4-compressed ISO) sector reader, modules/isofs/zso.c + lz4.c, through the EE frontend's
 * own embedder, src/zso.c (it #includes modules/isofs/zso.c and supplies the real read_raw_data() and
 * ziso_alloc() callbacks). No callback is re-implemented here: every image read goes through upstream's
 * read_raw_data() on a file descriptor, its USB/ETH path (probed_fd > 0).
 *
 * The input is a whole .zso image, written to a temp file under $TMPDIR and opened read-only. The harness
 * then does what src/supportbase.c sbProbeISO9660 + ProbeZISO and src/util.c's logo check do: read the
 * 24-byte header plus the first index entry, check the ZISO magic, set probed_fd/probed_lba, ziso_init(),
 * read sector 16 (the ISO9660 PVD), the 12 sectors from LSN 0 (the PS2 logo), and the root directory extent
 * the PVD points at.
 *
 * State kept across inputs: zso.c allocates its temp/index buffer once (ziso_tmp_buf); the harness zeroes
 * it before every input and ziso_init() resets the index cache, so a result depends only on the input. */
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "zso.h"

extern int probed_fd;
extern u32 probed_lba;

#define ZISO_TMP_SIZE (2048 + sizeof(u32) * ZISO_IDX_MAX_ENTRIES)

static char g_path[4096];

static void read_sectors(u32 lsn, unsigned int count)
{
    u8 *buf = malloc((size_t)count * 2048);
    if (!buf)
        return;
    memset(buf, 0, (size_t)count * 2048);
    ziso_read_sector(buf, lsn, count);
    free(buf);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    struct
    {
        ZISO_header header;
        u32 first_block;
    } z;

    if (!g_path[0]) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_path, sizeof(g_path), "%s/fuzz_zso.%d.zso", (tmp && *tmp) ? tmp : "/tmp", (int)getpid());
    }
    FILE *f = fopen(g_path, "wb");
    if (!f)
        return 0;
    fwrite(data, 1, size, f);
    fclose(f);
    int fd = open(g_path, O_RDONLY);
    if (fd < 0)
        return 0;

    /* src/supportbase.c ProbeZISO: every caller rejects a file that is not ZISO here */
    if (read(fd, &z, sizeof(z)) != sizeof(z) || z.header.magic != ZSO_MAGIC) {
        close(fd);
        unlink(g_path);
        return -1;
    }
    probed_fd = fd;
    probed_lba = 0;
    if (ziso_tmp_buf)
        memset(ziso_tmp_buf, 0, ZISO_TMP_SIZE);
    ziso_init(&z.header, z.first_block);
    if (ziso_tmp_buf != NULL) {
        /* sbProbeISO9660 / isofs mount: the primary volume descriptor */
        u8 *pvd = malloc(2048);
        memset(pvd, 0, 2048);
        int got = ziso_read_sector(pvd, 16, 1);
        /* src/util.c: the PS2 logo lives in the first 12 sectors */
        read_sectors(0, 12);
        /* isofs: walk to the root directory extent the PVD names */
        if (got == 1 && memcmp(pvd + 1, "CD001", 5) == 0) {
            u32 root_lba, root_size;
            memcpy(&root_lba, pvd + 156 + 2, 4);
            memcpy(&root_size, pvd + 156 + 10, 4);
            unsigned int count = (root_size + 2047) / 2048;
            if (count == 0)
                count = 1;
            if (count > 256) /* zso.h: no caller requests more than 256 sectors per read */
                count = 256;
            read_sectors(root_lba, count);
        }
        free(pvd);
    }
    probed_fd = 0;
    close(fd);
    unlink(g_path);
    return 0;
}
