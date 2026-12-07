/* Fuzz the IOP isofs driver, modules/isofs/isofs.c (ISO9660 or ZSO game images; OPL loads it to mount
 * "iso:" for SYSTEM.CNF/ELF lookups), on top of the real modules/isofs/zso.c + lz4.c.
 *
 * The driver's _start() (renamed isofs_start) registers its device with AddDrv(); the harness's AddDrv
 * captures that device so each input is driven through the driver's own ops table exactly as iomanX would:
 * mount the image (raw ISO or ZSO is probed), open SYSTEM.CNF and a few other paths, lseek/read each to EOF,
 * close, umount. Paths use the cdvdman '\\' form: a '/' path (src/supportbase.c opens "iso:/SYSTEM.CNF;1")
 * makes cdvdman_findfile() strcpy from strrchr(name, '\\') + 1 == NULL + 1 on every valid image, a known
 * upstream bug that would stop this target on its first seed.
 * The input is written to a temp file under $TMPDIR because mount opens a device path.
 * IOP services are host mocks: semaphores are no-ops (single thread), AllocSysMemory is a 64-byte-aligned
 * malloc, and iomanX open/read/lseek/close are POSIX. Kept across inputs: the registered device and the
 * once-allocated ZSO buffer (zeroed per input); mount() resets MountPoint and the ZSO index each time. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <iomanX.h>
#include <thsemap.h>
#include <sysmem.h>

int isofs_start(int argc, char *argv[]);

static iop_device_t *g_dev;
static void *g_sysmem;
static int g_sysmem_size;
static char g_path[4096];

int AddDrv(iop_device_t *device)
{
    g_dev = device;
    return device->ops->init(device);
}
int CreateSema(iop_sema_t *sema) { (void)sema; return 1; }
int DeleteSema(int semid) { (void)semid; return 0; }
int WaitSema(int semid) { (void)semid; return 0; }
int SignalSema(int semid) { (void)semid; return 0; }
void *AllocSysMemory(int mode, int size, void *ptr)
{
    (void)mode; (void)ptr;
    g_sysmem_size = size;
    g_sysmem = aligned_alloc(64, ((size_t)size + 63) & ~(size_t)63);
    return g_sysmem;
}

static void read_file(const char *name)
{
    iop_file_t f;
    memset(&f, 0, sizeof(f));
    f.device = g_dev;
    if (g_dev->ops->open(&f, name, O_RDONLY, 0) != 0)
        return;
    int size = g_dev->ops->lseek(&f, 0, SEEK_END);
    g_dev->ops->lseek(&f, 0, SEEK_SET);
    char *buf = malloc(4096);
    for (int i = 0; i < 64; i++) /* bounded: at most 64 x 4 KiB per file */
        if (g_dev->ops->read(&f, buf, 4096) <= 0)
            break;
    if (size > 0) {
        g_dev->ops->lseek(&f, size / 2, SEEK_SET);
        g_dev->ops->read(&f, buf, 4096);
    }
    free(buf);
    g_dev->ops->close(&f);
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (!g_dev) {
        const char *tmp = getenv("TMPDIR");
        snprintf(g_path, sizeof(g_path), "%s/fuzz_isofs.%d.iso", (tmp && *tmp) ? tmp : "/tmp", (int)getpid());
        isofs_start(0, NULL);
        if (!g_dev)
            abort();
    }
    FILE *fp = fopen(g_path, "wb");
    if (!fp)
        return 0;
    fwrite(data, 1, size, fp);
    fclose(fp);
    if (g_sysmem)
        memset(g_sysmem, 0, g_sysmem_size);

    iop_file_t mf;
    memset(&mf, 0, sizeof(mf));
    mf.device = g_dev;
    if (g_dev->ops->mount(&mf, "iso:", g_path, 0, NULL, 0) == 0) {
        read_file("\\SYSTEM.CNF;1");
        read_file("\\SLUS_123.45;1");
        read_file("\\DATA\\GAME.BIN;1");
        g_dev->ops->umount(&mf, "iso:");
    }
    unlink(g_path);
    return 0;
}
