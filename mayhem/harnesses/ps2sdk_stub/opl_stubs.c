/* Link stubs for the OPL GUI/HDD/network globals that src/config.c, src/util.c and src/cheatman.c reference
 * but the fuzzed parsers never reach (they live in src/opl.c, gui.c, hdd.c, sound.c... which need the PS2).
 * src/supportbase.c is also linked (fuzz_supportbase); src/zso.c supplies the real ZSO reader. Part of the
 * mayhem/ fuzzing layer. None of these replaces parsing code. */
#include <stdlib.h>
#include <tamtypes.h>
#include <kernel.h>
#include <fileXio_rpc.h>

int gEnableDebug = 0;
int gCheatSource = 0;
char *gBaseMCDir = "mc?:OPL";
int ps2_ip[4], ps2_netmask[4], ps2_gateway[4];
void *icon_sys = NULL, *icon_icn = NULL;
int size_icon_sys = 0, size_icon_icn = 0;

void guiWarning(const char *text, int count) { (void)text; (void)count; }
int hddReadSectors(u32 lba, u32 nsectors, void *buf) { (void)lba; (void)nsectors; (void)buf; return -1; }
char *GetRomNameWithIODriver(char *romname, _io_driver *driver) { (void)driver; return romname; }
void bgmMute(void) {}
void bgmUnMute(void) {}
/* PS2SDK fileXio RPC (src/config.c configGetStat; not reached by the harnesses) */
int fileXioGetStat(const char *name, iox_stat_t *stat) { (void)name; (void)stat; return -1; }
int fileXioMount(const char *mountpoint, const char *blockdev, int flag) { (void)mountpoint; (void)blockdev; (void)flag; return -1; }
int fileXioUmount(const char *mountpoint) { (void)mountpoint; return 0; }
/* PS2SDK kernel semaphore (sbCreateSemaphore; not reached) */
int CreateSema(ee_sema_t *sema) { (void)sema; return 1; }
/* src/opl.c / hdd.c globals */
int gOSDLanguageValue, gOSDTVAspectRatio, gOSDVideOutput, gOSDLanguageEnable, gOSDLanguageSource;
u8 IOBuffer[2048] ALIGNED(64);
/* GUI / GSM hooks of sbPrepare (not reached) */
struct config_set;
void guiManageCheats(void *configSet) { (void)configSet; }
void InitGSMConfig(void *configSet) { (void)configSet; }
/* src/system.c USBA_crc32: system.c is console hardware init and does not build on the host. Only
 * sbCreatePath/sbDelete/sbRename call it; no harness reaches them, so reaching this is a harness bug. */
unsigned int USBA_crc32(const char *string) { (void)string; abort(); }
