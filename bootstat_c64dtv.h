#ifndef BOOTSTAT_C64DTV
#define BOOTSTAT_C64DTV




int dflt_bootStatNum = 6;

int dflt_bootStatWhat[] = {
    BOOTSTAT_WHAT_STAT,
    BOOTSTAT_WHAT_STAT,
    BOOTSTAT_WHAT_STAT,
    BOOTSTAT_WHAT_STAT,
    BOOTSTAT_WHAT_FAIL,
    BOOTSTAT_WHAT_FAIL,
};

const char *dflt_bootStatFile[] = {
    "kernal",
    "basic",
    "chargen",
    "dtvrom.bin",
    "fliplist-C64DTV.vfl",
    "dos2000",
};

int dflt_bootStatSize[] = {
    8192,
    8192,
    4096,
    2097152,
    0,
    0
};

#endif
