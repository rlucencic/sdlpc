#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "pc.h"

/* The machine, kept in NVS (namespace "pc") */
typedef struct {
    uint8_t machine;        /* MACHINE_XT, MACHINE_AT, MACHINE_386, MACHINE_486 */
    uint8_t cpu;            /* x86_model_t */
    uint16_t khz;           /* its clock: 4772, 6000, 8000, 12000, 16000, ...; the DX2's its
                               bus's (33000: the core twice it, settings_cpu_khz()) */
    uint8_t fpu;            /* 1: the coprocessor beside it (the 8087, the 287, the 387; the
                               486s' their own: the DX's built in, the SX none) */
    uint8_t video;          /* pc_video_t: CGA, Hercules, EGA, VGA; VIDEO_V7 the 386's and 486's
                               Video Seven */
    uint16_t ram_kb;        /* conventional: 256, 512, 640 */
    uint16_t ext_kb;        /* extended (the 286): 0, 1024, ... */
    uint8_t net;            /* 1: an NE2000 on esp32emu's usernet (the AT, 386 and 486; a machine's
                               choice keeps it) */
} settings_t;

/* (2 was a Custom machine once, never with a 386: an old 2 is the XT or AT
   by its processor) */
enum { MACHINE_XT, MACHINE_AT, MACHINE_386, MACHINE_486, MACHINE_PENTIUM };

/* The Video row's fifth: the VGA a Video Seven's with 1 MB (pc_config_t.svga),
   the 386's and 486's only */
#define VIDEO_V7    4

extern settings_t settings;

/* The processors each machine offers, and the memory each processor */
typedef struct {
    uint8_t cpu;
    uint16_t khz;
    const char *name;       /* the setup screen's button */
} processor_t;

typedef struct {
    uint16_t ram_kb, ext_kb;
    const char *name;
} memory_t;

const processor_t *settings_processors(int machine, int *count);
const memory_t *settings_memories(int cpu, int *count);

/* The processor's own clock, kHz (the DX2's twice its bus's) */
unsigned settings_cpu_khz(void);
/* The coprocessor: the setting, or the 486's own (the DX's, not the SX's) */
bool settings_has_fpu(void);

/* The machine's defaults (choosing a machine on the setup screen) */
void settings_defaults(int machine);

void settings_load(void);
void settings_save(void);
