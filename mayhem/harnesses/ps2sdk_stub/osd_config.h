/* Host stand-in for PS2SDK <osd_config.h>: ConfigParam as a plain struct (only named, never used, by the fuzzed code). */
#ifndef MAYHEM_OSD_CONFIG_H
#define MAYHEM_OSD_CONFIG_H
typedef struct
{
    unsigned int spdifMode : 1, screenType : 2, videoOutput : 1, japLanguage : 1, ps1drvConfig : 8, version : 3, language : 5, timezoneOffset : 11;
} ConfigParam;
#endif
