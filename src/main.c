/*
 * IBM PC emulator with SDL 3.
 *
 * The Pi's side (window, sound, keyboard, setup screen, web page, console,
 * settings, the data folder) is the shared runtime in ../sdlemu, the
 * machine esp32pc's; this file plugs the PC into it, as esp32pc's
 * main/main.c does on the boards (and mostly is that file): memory,
 * settings, the keyboard map, the disk drives, status.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "emu/thread.h"
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <SDL3/SDL_mutex.h>
#include "emu/log.h"
#include "emu/console.h"
#include "emu/emu.h"
#include "emu/net.h"
#include "pc.h"
#include "pcfiles_js.h"
#include "settings.h"
#include "usernet.h"
#include "x86.h"

static const char *TAG = "main";

static pc_config_t s_cfg;
static uint32_t s_ram_bytes;        /* reserved */
static uint32_t s_table_pages;

/* ---- Memory: the PC's memory and the CPU's page table, as on the Tab5:
 * the AT's most (16 MB), so no setting needs more. The table: the CPU looks
 * there when a segment changes and on the way to the bus, not at each
 * access.
 */
#define RESERVE_EXT_KB  15360

static void *alloc_table(uint32_t pages)
{
    return malloc(pages * sizeof(uintptr_t));
}

static void *alloc_ram(uint32_t bytes)
{
    return SDL_aligned_alloc(4096, (bytes + 4095) & ~4095u);  /* (SDL_aligned_free()) */
}

static void reserve_memory(void)
{
    settings_load();
    uint32_t ext = settings.cpu >= X86_80286 ? RESERVE_EXT_KB : 0;
    s_ram_bytes = PC_RAM_BYTES(ext);
    s_cfg.ram = alloc_ram(s_ram_bytes);
    s_table_pages = X86_PAGES;
    s_cfg.page_table = alloc_table(s_table_pages);
    EMU_LOGI(TAG, "RAM %u KB %s", (unsigned)(s_ram_bytes >> 10), s_cfg.ram ? "ok" : "MISSING");
}

/* ---- The picture: each frame's card memory copied by a thread of its own
 * (the boards' task on core 0; SDL's semaphore for its notification: macOS
 * hasn't POSIX's unnamed ones, sem_init() fails there) ---- */

static bool s_copier_running;
static SDL_Semaphore *s_copy_wanted;

static int copier_thread(void *arg)
{
    (void)arg;
    for (;;) {
        SDL_WaitSemaphore(s_copy_wanted);
        while (SDL_GetSemaphoreValue(s_copy_wanted) > 0 && SDL_TryWaitSemaphore(s_copy_wanted)) {
        }
        pc_copy_picture();
    }
    return 0;
}

static void picture_ready(void)
{
    if (SDL_GetSemaphoreValue(s_copy_wanted) == 0) {
        SDL_SignalSemaphore(s_copy_wanted);
    }
}

/* ---- MPU-401 / Sound Blaster MIDI over TCP on 127.0.0.1:2334 ---- */
static emu_socket_t s_midi_listen = EMU_NO_SOCKET;
static emu_socket_t s_midi_client = EMU_NO_SOCKET;

static void midi_out(uint8_t byte)
{
    if (s_midi_client != EMU_NO_SOCKET) {
        (void)emu_net_send(s_midi_client, &byte, 1);
    }
}

static void midi_poll(void)
{
    static bool opened;
    if (!opened) {
        opened = true;
        emu_socket_t fd = emu_net_listen(false, 2334, 1);
        if (fd != EMU_NO_SOCKET) {
            emu_net_nonblocking(fd);
            s_midi_listen = fd;
        }
    }
    if (s_midi_listen != EMU_NO_SOCKET && s_midi_client == EMU_NO_SOCKET) {
        emu_socket_t c = emu_net_accept(s_midi_listen);
        if (c != EMU_NO_SOCKET) {
            emu_net_nonblocking(c);
            s_midi_client = c;
        }
    }
    if (s_midi_client != EMU_NO_SOCKET) {
        uint8_t buf[64];
        int n = emu_net_recv(s_midi_client, buf, sizeof(buf));
        if (n == 0 || n == -1) {
            emu_net_close(s_midi_client);
            s_midi_client = EMU_NO_SOCKET;
        } else {
            for (int i = 0; i < n; i++) {
                pc_midi_receive(buf[i]);
            }
        }
    }
}

/* ---- Starting ---- */

/* The presenter and the console's screenshots draw lines at once */
static emu_mutex_t s_render_mutex = EMU_MUTEX_INIT;

static void render_lock(bool take)
{
    if (take) {
        emu_mutex_lock(&s_render_mutex);
    } else {
        emu_mutex_unlock(&s_render_mutex);
    }
}

/* ---- LPT1's printer: PRINTER.TXT in the disks' folder ----
 *
 * The emulation puts the bytes in a ring; once a second they're added to
 * the file (core 0: the card's writes would hold up the emulation). The
 * printer is busy while the ring is full: 16 KB a second at most.
 */
#define PRINTER_RING    16384

static uint8_t *s_printer_ring;
static volatile uint32_t s_printer_head, s_printer_tail;
static uint32_t s_printed;

static bool printer(uint8_t byte)
{
    uint32_t head = s_printer_head;
    if (head - __atomic_load_n(&s_printer_tail, __ATOMIC_ACQUIRE) >= PRINTER_RING) {
        return false;
    }
    s_printer_ring[head % PRINTER_RING] = byte;
    __atomic_store_n(&s_printer_head, head + 1, __ATOMIC_RELEASE);
    return true;
}

static void every_second(void)
{
    uint32_t head = __atomic_load_n(&s_printer_head, __ATOMIC_ACQUIRE), tail = s_printer_tail;
    if (head == tail) {
        return;
    }
    char path[160];
    snprintf(path, sizeof(path), "%s/PRINTER.TXT", disks_folder());
    FILE *f = fopen(path, "ab");
    while (f && tail != head) {
        uint32_t at = tail % PRINTER_RING, n = head - tail;
        n = n < PRINTER_RING - at ? n : PRINTER_RING - at;
        fwrite(s_printer_ring + at, 1, n, f);
        tail += n;
    }
    if (f) {
        fclose(f);
    }
    s_printed += tail - s_printer_tail;
    __atomic_store_n(&s_printer_tail, head, __ATOMIC_RELEASE);
}

/* ---- The NE2000 on esp32emu's usernet (the Network row; the AT, 386 and
 * 486): 192.0.2.0/24, the gateway 192.0.2.2 this computer (its 127.0.0.1)
 * and the way out, DNS at 192.0.2.3, the PC 192.0.2.15 (DHCP gives it);
 * this computer's ports forwarded to the PC's (127.0.0.1 only) as
 * SDLPC_FORWARDS lists them: <port>:<the PC's port>[,...] (none by default) ---- */

static usernet_t *s_net;
static usernet_config_t s_net_cfg;

static void net_send(const uint8_t *frame, int len)
{
    if (s_net) {
        usernet_from_guest(s_net, frame, len);
    }
}

static void net_log(void *ctx, const char *text)
{
    (void)ctx;
    EMU_LOGW(TAG, "%s", text);
}

static void net_stop(void)
{
    usernet_free(s_net);
    s_net = NULL;
}

/* A new network for a new machine (the old one's connections end) */
static void net_start(void)
{
    net_stop();
    usernet_config_t nc = { .loopback_only = true, .log = net_log };
    const char *spec = getenv("SDLPC_FORWARDS");
    for (const char *p = spec; p && *p && nc.nfwd < USERNET_FORWARDS;) {
        unsigned h, g;
        if (sscanf(p, "%u:%u", &h, &g) == 2 && h && h < 65536 && g && g < 65536) {
            nc.fwd[nc.nfwd].host_port = (uint16_t)h;
            nc.fwd[nc.nfwd++].guest_port = (uint16_t)g;
        } else {
            EMU_LOGW(TAG, "SDLPC_FORWARDS: %s: not <port>:<the PC's port>[,...]", p);
            break;
        }
        p = strchr(p, ',');
        p = p ? p + 1 : NULL;
    }
    s_net_cfg = nc;
    s_net = usernet_new(&nc);
    if (!s_net) {
        EMU_LOGW(TAG, "no network: usernet couldn't start");
    }
}

/* Each frame: the sockets, then the frames the card's ring has room for */
static void net_poll(void)
{
    if (!s_net) {
        return;
    }
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    usernet_poll(s_net, (uint32_t)((uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u));
    const uint8_t *f;
    int n;
    while ((n = usernet_peek(s_net, &f)) > 0 && pc_net_receive(f, n)) {
        usernet_pop(s_net);
    }
}

static bool start(void)
{
    bool at = settings.cpu >= X86_80286;
    uint32_t ext = at ? settings.ext_kb : 0;
    if (s_cfg.ram == NULL || PC_RAM_BYTES(ext) > s_ram_bytes) {
        /* more than was reserved (the boards restart into it) */
        SDL_aligned_free(s_cfg.ram);
        s_ram_bytes = PC_RAM_BYTES(ext);
        s_cfg.ram = alloc_ram(s_ram_bytes);
        if (s_cfg.ram == NULL) {
            emu_set_message("Not enough memory for the PC.");
            return false;
        }
    }
    uint32_t pages = PC_PAGES_FOR(at ? PC_AT : PC_XT, settings.cpu, ext);   /* (past 16 MB: more) */
    if (pages > s_table_pages) {
        void *t = alloc_table(pages);
        if (t) {
            free(s_cfg.page_table);
            s_cfg.page_table = t;
            s_table_pages = pages;
        }
    }
    if (s_cfg.page_table == NULL || pages > s_table_pages) {
        emu_set_message("Not enough memory for the PC.");
        return false;
    }
    s_cfg.board = at ? PC_AT : PC_XT;
    s_cfg.cpu = settings.cpu;
    s_cfg.cpu_hz = settings.khz == 4772 ? 4772727 : settings_cpu_khz() * 1000u;
    s_cfg.fpu = settings_has_fpu();
    s_cfg.video = settings.video == VIDEO_V7 ? PC_VGA : (pc_video_t)settings.video;
    s_cfg.svga = settings.video == VIDEO_V7;
    s_cfg.conv_kb = settings.ram_kb;
    s_cfg.ext_kb = ext;
    s_cfg.cdrom = settings.cpu >= X86_80386;   /* (the CD-ROM drive, empty: Windows 95 to NT finds it) */
    s_cfg.sb16 = settings.cpu >= X86_80386;    /* Sound Blaster 16 (DSP 4.05, 16-bit stereo DMA, CT1745 mixer) */
    if (!s_copier_running && !s_copy_wanted) {
        s_copy_wanted = SDL_CreateSemaphore(0);
    }
    if (!s_copier_running && s_copy_wanted && emu_thread_start("copier", copier_thread, NULL)) {
        s_copier_running = true;
    }
    s_cfg.picture_ready = s_copier_running ? picture_ready : NULL;
    s_cfg.render_lock = render_lock;
    if (s_printer_ring == NULL && disks_ready()) {
        s_printer_ring = malloc(PRINTER_RING);
    }
    s_cfg.printer = s_printer_ring ? printer : NULL;
    s_cfg.midi = midi_out;
    if (settings.net && at) {
        net_start();
    } else {
        net_stop();
    }
    s_cfg.net_send = s_net ? net_send : NULL;
    memcpy(s_cfg.net_mac, (const uint8_t[6]){ 0x02, 0x00, 0x4E, 0x45, 0x00, 0x01 }, 6);   /* (locally administered) */
    if (!pc_init(&s_cfg)) {
        emu_set_message("The PC could not be set up: see the log.");
        return false;
    }
    return true;
}

static void screen_mode(emu_screen_t *mode)
{
    pc_screen_size(&mode->width, &mode->height);
    mode->hz = pc_screen_hz();
}

/* ---- Keyboard ----
 *
 * HID keyboard usages 0x00-0x67 to scan code set 1 (US positions; 0xE0xx
 * the 101-key keyboard's extended keys, which the XT's keyboard sends as
 * its keypad's and main block's)
 */
static const uint16_t usage_to_pc[0x68] = {
    [0x04] = 0x1E, [0x05] = 0x30, [0x06] = 0x2E, [0x07] = 0x20,     /* a b c d */
    [0x08] = 0x12, [0x09] = 0x21, [0x0A] = 0x22, [0x0B] = 0x23,     /* e f g h */
    [0x0C] = 0x17, [0x0D] = 0x24, [0x0E] = 0x25, [0x0F] = 0x26,     /* i j k l */
    [0x10] = 0x32, [0x11] = 0x31, [0x12] = 0x18, [0x13] = 0x19,     /* m n o p */
    [0x14] = 0x10, [0x15] = 0x13, [0x16] = 0x1F, [0x17] = 0x14,     /* q r s t */
    [0x18] = 0x16, [0x19] = 0x2F, [0x1A] = 0x11, [0x1B] = 0x2D,     /* u v w x */
    [0x1C] = 0x15, [0x1D] = 0x2C,                                   /* y z */
    [0x1E] = 0x02, [0x1F] = 0x03, [0x20] = 0x04, [0x21] = 0x05,     /* 1 2 3 4 */
    [0x22] = 0x06, [0x23] = 0x07, [0x24] = 0x08, [0x25] = 0x09,     /* 5 6 7 8 */
    [0x26] = 0x0A, [0x27] = 0x0B,                                   /* 9 0 */
    [0x28] = 0x1C,      /* Enter */
    [0x29] = 0x01,      /* Escape */
    [0x2A] = 0x0E,      /* Backspace */
    [0x2B] = 0x0F,      /* Tab */
    [0x2C] = 0x39,      /* Space */
    [0x2D] = 0x0C,      /* - */
    [0x2E] = 0x0D,      /* = */
    [0x2F] = 0x1A,      /* [ */
    [0x30] = 0x1B,      /* ] */
    [0x31] = 0x2B,      /* \ */
    [0x32] = 0x2B,      /* non-US # */
    [0x33] = 0x27,      /* ; */
    [0x34] = 0x28,      /* ' */
    [0x35] = 0x29,      /* ` */
    [0x36] = 0x33,      /* , */
    [0x37] = 0x34,      /* . */
    [0x38] = 0x35,      /* / */
    [0x39] = 0x3A,      /* Caps Lock */
    [0x3A] = 0x3B, [0x3B] = 0x3C, [0x3C] = 0x3D, [0x3D] = 0x3E,     /* F1-F4 */
    [0x3E] = 0x3F, [0x3F] = 0x40, [0x40] = 0x41, [0x41] = 0x42,     /* F5-F8 */
    [0x42] = 0x43, [0x43] = 0x44, [0x44] = 0x57, [0x45] = 0x58,     /* F9-F12 */
    [0x46] = 0xE037,    /* Print Screen */
    [0x47] = 0x46,      /* Scroll Lock */
    [0x49] = 0xE052,    /* Insert */
    [0x4A] = 0xE047,    /* Home */
    [0x4B] = 0xE049,    /* Page Up */
    [0x4C] = 0xE053,    /* Delete */
    [0x4D] = 0xE04F,    /* End */
    [0x4E] = 0xE051,    /* Page Down */
    [0x4F] = 0xE04D,    /* Right */
    [0x50] = 0xE04B,    /* Left */
    [0x51] = 0xE050,    /* Down */
    [0x52] = 0xE048,    /* Up */
    [0x53] = 0x45,      /* Num Lock */
    [0x54] = 0xE035,    /* keypad / */
    [0x55] = 0x37,      /* keypad * */
    [0x56] = 0x4A,      /* keypad - */
    [0x57] = 0x4E,      /* keypad + */
    [0x58] = 0xE01C,    /* keypad Enter */
    [0x59] = 0x4F, [0x5A] = 0x50, [0x5B] = 0x51,                    /* keypad 1 2 3 */
    [0x5C] = 0x4B, [0x5D] = 0x4C, [0x5E] = 0x4D,                    /* keypad 4 5 6 */
    [0x5F] = 0x47, [0x60] = 0x48, [0x61] = 0x49,                    /* keypad 7 8 9 */
    [0x62] = 0x52,      /* keypad 0 */
    [0x63] = 0x53,      /* keypad . */
#ifdef __APPLE__
    [0x64] = 0x29,      /* Apple ISO ` ~ (left of Z) */
#else
    [0x64] = 0x2B,      /* non-US \ (left of Z) */
#endif
};

/* Modifier usages $E0-$E7: LCtrl LShift LAlt LGUI RCtrl RShift RAlt RGUI
 * (the PC's keyboards had no GUI keys: nothing)
 */
static const uint16_t modifier_to_pc[8] = { 0x1D, 0x2A, 0x38, 0, 0xE01D, 0x36, 0xE038, 0 };

static void hid_key(uint8_t usage, bool pressed)
{
    uint16_t code = 0;
    if (usage >= 0xE0 && usage <= 0xE7) {
        code = modifier_to_pc[usage - 0xE0];
    } else if (usage < sizeof(usage_to_pc) / sizeof(usage_to_pc[0])) {
        code = usage_to_pc[usage];
    }
    if (code) {
        pc_key(code, pressed);
    }
}

/* ---- The mouse on COM1: the Bluetooth one, touch as a touchpad ---- */

static void hid_mouse(int dx, int dy, uint8_t buttons)
{
    pc_mouse(dx, dy, buttons & 3);
}

/* The touch screen as a touchpad (the runtime's): its moves in the
 * picture's pixels as mickeys of a 640 x 400 screen, the fractions kept
 */
static void touchpad(int dx, int dy, uint8_t buttons)
{
    static int fx, fy;
    int w, h;
    pc_screen_size(&w, &h);
    fx += dx * 640;
    fy += dy * 400;
    int mx = fx / w, my = fy / h;
    fx -= mx * w;
    fy -= my * h;
    pc_mouse(mx, my, buttons);
}

/* ---- Setup screen choices ----
 *
 * Machine: the PC/XT, PC/AT, the 386 and the 486 (choosing one sets the
 * others to its defaults); Processor: the machine's; Coprocessor: off or
 * on (the 8087, the 287, the 387; the 486's says what it has: the DX's
 * built in, the SX's none); Video (the 386's and 486's Video Seven too);
 * Memory: the processor's. The BIOS is the built-in one (a real ROM would come with the
 * firmware: pc_config_t.bios_rom).
 */
enum { CHOICE_MACHINE, CHOICE_PROCESSOR, CHOICE_FPU, CHOICE_VIDEO, CHOICE_MEMORY, CHOICE_NETWORK, CHOICES };

static const char *const machine_names[] = { "PC/XT", "PC/AT", "386", "486", "Pentium", "" };
static const char *const fpu_names[] = { "Off", "On", "" };
static const char *const video_names[] = { "CGA", "Hercules", "EGA", "VGA", "Video 7", "" };

static int machine_get(void)
{
    return settings.machine;
}

static void machine_set(int i)
{
    if (i >= MACHINE_XT && i <= MACHINE_PENTIUM && i != settings.machine) {
        settings_defaults(i);
        settings_save();
    }
}

static int fpu_get(void)
{
    return settings.machine >= MACHINE_486 ? 0 : settings.fpu != 0;
}

static void fpu_set(int i)
{
    if (settings.machine < MACHINE_486 && (i == 0 || i == 1)) {
        settings.fpu = (uint8_t)i;
        settings_save();
    }
}

static int processor_get(void)
{
    int n;
    const processor_t *p = settings_processors(settings.machine, &n);
    for (int i = 0; i < n; i++) {
        if (p[i].cpu == settings.cpu && p[i].khz == settings.khz) {
            return i;
        }
    }
    return 0;
}

static void processor_set(int i)
{
    int n;
    const processor_t *p = settings_processors(settings.machine, &n);
    if (i >= 0 && i < n) {
        bool was_at = settings.cpu >= X86_80286;
        settings.cpu = p[i].cpu;
        settings.khz = p[i].khz;
        if (was_at != (settings.cpu >= X86_80286)) {
            settings.ram_kb = 640;                 /* the other memory row */
            settings.ext_kb = settings.cpu >= X86_80286 ? 1024 : 0;
        }
        settings_save();
    }
}

/* (the row's order is pc_video_t's, then the 386's Video Seven) */
static int video_get(void)
{
    return settings.video <= VIDEO_V7 ? settings.video : 0;
}

static void video_set(int i)
{
    if (i >= PC_CGA && i <= (settings.machine >= MACHINE_386 ? VIDEO_V7 : PC_VGA)) {
        settings.video = (uint8_t)i;
        settings_save();
    }
}

/* The Network row: an NE2000 on usernet (the AT's, 386's and 486's) */
static const char *const network_names[] = { "Off", "On", "" }, *const network_xt_names[] = { "None", "" };

static int network_get(void)
{
    return settings.machine != MACHINE_XT && settings.net;
}

static void network_set(int i)
{
    if (settings.machine != MACHINE_XT && (i == 0 || i == 1)) {
        settings.net = (uint8_t)i;
        settings_save();
    }
}

static int memory_get(void)
{
    int n;
    const memory_t *m = settings_memories(settings.cpu, &n);
    for (int i = 0; i < n; i++) {
        if (m[i].ram_kb == settings.ram_kb && m[i].ext_kb == settings.ext_kb) {
            return i;
        }
    }
    return n - 1;
}

static void memory_set(int i)
{
    int n;
    const memory_t *m = settings_memories(settings.cpu, &n);
    if (i >= 0 && i < n) {
        settings.ram_kb = m[i].ram_kb;
        settings.ext_kb = m[i].ext_kb;
        settings_save();
    }
}

/* The Processor and Memory rows' buttons follow the machine and processor,
 * the Video row's the machine (the 386's and 486's Video Seven), the
 * Coprocessor row's the 486's processor (one button: what it has)
 */
static const char *s_processor_names[5], *s_memory_names[7], *s_video_names[6];
static const char *const fpu_486_names[] = { "Built in", "" }, *const fpu_sx_names[] = { "None", "" };

static const char *const *choice_names(int i)
{
    int n;
    if (i == CHOICE_PROCESSOR) {
        const processor_t *p = settings_processors(settings.machine, &n);
        for (int k = 0; k < n; k++) {
            s_processor_names[k] = p[k].name;
        }
        s_processor_names[n] = "";
        return s_processor_names;
    }
    if (i == CHOICE_FPU) {
        return settings.machine < MACHINE_486 ? NULL : settings.cpu == X86_80486SX ? fpu_sx_names : fpu_486_names;
    }
    if (i == CHOICE_VIDEO) {
        n = settings.machine >= MACHINE_386 ? VIDEO_V7 + 1 : PC_VGA + 1;
        for (int k = 0; k < n; k++) {
            s_video_names[k] = video_names[k];
        }
        s_video_names[n] = "";
        return s_video_names;
    }
    if (i == CHOICE_NETWORK) {
        return settings.machine == MACHINE_XT ? network_xt_names : network_names;
    }
    if (i == CHOICE_MEMORY) {
        const memory_t *m = settings_memories(settings.cpu, &n);
        for (int k = 0; k < n; k++) {
            s_memory_names[k] = m[k].name;
        }
        s_memory_names[n] = "";
        return s_memory_names;
    }
    return NULL;
}

static const char *const default_names[] = { "-", "" };

static const emu_choice_t choices[CHOICES] = {
    { "Machine", machine_names, machine_get, machine_set, false },
    { "Processor", default_names, processor_get, processor_set, false },
    { "Coprocessor", fpu_names, fpu_get, fpu_set, false },
    { "Video", video_names, video_get, video_set, false },
    { "Memory", default_names, memory_get, memory_set, false },
    { "Network", network_names, network_get, network_set, false },
};

/* ---- Disks: two floppy drives, two hard disks ---- */

#define CD_DRIVE   (PC_FLOPPIES + PC_HARD_DISKS)
#define DRIVES     (CD_DRIVE + 1)
#define MB(n)       ((uint32_t)(n) * 1024 * 1024 / 516096 * 516096)    /* whole cylinders */

static const char *const extensions[] = { ".img", ".ima", ".vfd", ".flp", ".hdd", ".vhd", ".iso", ".cue", NULL };
static const char *const drive_names[DRIVES] = { "A:", "B:", "C:", "D:", "CD-ROM" };
static const disks_size_t sizes[] = {
    { 1474560, "1.44 MB floppy (3.5\")" },
    { 737280, "720 KB floppy (3.5\")" },
    { 1228800, "1.2 MB floppy (5.25\")" },
    { 368640, "360 KB floppy (5.25\")" },
    { MB(10), "10 MB hard disk (FAT12: DOS 2 and later)" },
    { MB(20), "20 MB hard disk (FAT16: DOS 3 and later)" },
    { MB(32), "32 MB hard disk (FAT16: DOS 3.3 and later)" },
    { MB(64), "64 MB hard disk (FAT16: DOS 4 and later)" },
    { MB(128), "128 MB hard disk (FAT16: DOS 4 and later)" },
    { MB(256), "256 MB hard disk (FAT16: DOS 4 and later)" },
};

/* A hard disk: .hdd, .vhd, an .img too big for a floppy, or a folder ("NAME/") */
static bool hd_name(const char *name)
{
    size_t n = strlen(name);
    if (n > 4 && (!strcasecmp(name + n - 4, ".hdd") || !strcasecmp(name + n - 4, ".vhd"))) {
        return true;
    }
    if (n > 1 && name[n - 1] == '/') {
        return true;
    }
    if (n > 4 && !strcasecmp(name + n - 4, ".img")) {
        char path[1400];
        struct stat st;
        disks_path(path, sizeof(path), name);     /* (a name from the command line is a path) */
        return stat(path, &st) == 0 && st.st_size > 2880 * 1024;
    }
    return false;
}

static bool cd_name(const char *name)
{
    size_t n = strlen(name);
    return n > 4 && (!strcasecmp(name + n - 4, ".iso") || !strcasecmp(name + n - 4, ".cue"));
}

static bool disk_accepts(int drive, const char *name)
{
    if (cd_name(name)) {
        return drive == CD_DRIVE;
    }
    return drive != CD_DRIVE && (drive >= PC_FLOPPIES) == hd_name(name);
}

static uint32_t disk_default_size(int drive)
{
    if (drive == CD_DRIVE) {
        return 0;
    }
    return drive >= PC_FLOPPIES ? MB(32) : 1474560;
}

static const char *disk_extension_for(uint32_t bytes)
{
    return bytes > 2880 * 1024 ? ".hdd" : ".img";
}

/* Free space, for the web page: a disk's FAT counted where its image is
 * safe to read, at insert (the emulation is paused then) and on the
 * emulation task a second after the drive's last write (each one is
 * flushed); folders have no figure
 */
typedef struct {
    volatile bool known;
    volatile uint64_t free, size;
    uint32_t writes;                /* the drive's write count when counted */
    bool waiting;                   /* written since: once the writes stop */
} space_t;

static space_t s_space[DRIVES];

static void space_count(int drive)
{
    pc_status_t s;
    pc_get_status(&s);
    s_space[drive].writes = s.writes[drive];
    s_space[drive].waiting = false;
    uint64_t f = 0, size = 0;
    bool known = pc_disk_space(drive, &f, &size);
    s_space[drive].known = false;
    s_space[drive].free = f;
    s_space[drive].size = size;
    s_space[drive].known = known;
}

/* The figures for the web page: the size, 0 if not known */
static uint64_t space_get(int drive, uint64_t *free_bytes)
{
    *free_bytes = s_space[drive].free;
    uint64_t size = s_space[drive].size;
    return s_space[drive].known ? size : 0;
}

static void run_frame(void)
{
    static int64_t last;
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    int64_t now = (int64_t)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
    if (now - last >= 1000000) {
        last = now;
        pc_status_t s;
        pc_get_status(&s);
        for (int d = 0; d < CD_DRIVE; d++) {
            if (s.writes[d] != s_space[d].writes) {
                s_space[d].writes = s.writes[d];
                s_space[d].waiting = true;      /* (the next second, if it stays so) */
            } else if (s_space[d].waiting) {
                space_count(d);
            }
        }
    }
    midi_poll();
    pc_run_frame();
    net_poll();
}

static bool disk_insert(int drive, const char *path)
{
    if (drive == CD_DRIVE) {
        return disk_accepts(drive, path) && pc_cd_insert(path);
    }
    if (cd_name(path)) {
        return false;
    }
    bool ok = drive >= PC_FLOPPIES ? pc_hd_insert(drive - PC_FLOPPIES, path) : pc_floppy_insert(drive, path);
    space_count(drive);
    return ok;
}

static void disk_eject(int drive)
{
    if (drive == CD_DRIVE) {
        pc_cd_eject();
    } else if (drive >= PC_FLOPPIES) {
        pc_hd_eject(drive - PC_FLOPPIES);
    } else {
        pc_floppy_eject(drive);
    }
    s_space[drive].known = false;
}

static const char *disk_path(int drive)
{
    if (drive == CD_DRIVE) {
        return pc_cd_path();
    }
    return drive >= PC_FLOPPIES ? pc_hd_path(drive - PC_FLOPPIES) : pc_floppy_path(drive);
}

static bool disk_write_protected(int drive)
{
    if (drive == CD_DRIVE) {
        return true;
    }
    return drive >= PC_FLOPPIES ? pc_hd_write_protected(drive - PC_FLOPPIES) : pc_floppy_write_protected(drive);
}

static bool disk_create(const char *path, uint32_t bytes)
{
    return bytes > 2880 * 1024 ? pc_hd_create(path, bytes) : pc_floppy_create(path, bytes);
}

static const disks_config_t disks = {
    .folder = "pc",
    .extensions = extensions,
    .description = "Disk images (.IMG, .IMA, .VFD; .HDD, .VHD hard disks, .ISO data CDs)",
    .title = "Disks",
    .button = "Disks",
    .nvs_namespace = "pcdisks",
    .drives = DRIVES,
    .drive_names = drive_names,
    .new_prefix = "BLANK",
    .new_extension = ".img",
    .sizes = sizes,
    .size_count = sizeof(sizes) / sizeof(sizes[0]),
    .max_upload = 800ull * 1024 * 1024,
    .folders = true,
    .insert = disk_insert,
    .eject = disk_eject,
    .path = disk_path,
    .write_protected = disk_write_protected,
    .create = disk_create,
    .accepts = disk_accepts,
    .default_size = disk_default_size,
    .extension_for = disk_extension_for,
};

/* ---- Status ---- */

/* A colour swatch (0xRRGGBB, shown to 4 bits a component: the CGA's,
 * EGA's and the VGA's default colours exactly)
 */
static int swatch(char *p, size_t size, uint32_t rgb)
{
    return snprintf(p, size, "<b style=\"background:#%x%x%x\">&nbsp;&nbsp;&nbsp;</b>",
                    (unsigned)(rgb >> 20 & 15), (unsigned)(rgb >> 12 & 15), (unsigned)(rgb >> 4 & 15));
}

static void status_rows(emu_json_t *j, const pc_status_t *s)
{
    char text[320];
    /* the settings until the machine starts */
    bool started = s_cfg.conv_kb != 0;
    int video = started ? (s_cfg.svga ? VIDEO_V7 : (int)s_cfg.video) : settings.video;
    bool at = started ? s_cfg.board == PC_AT : settings.cpu >= X86_80286;
    unsigned ext = started ? s_cfg.ext_kb : settings.ext_kb;
    x86_model_t cpu = started ? s_cfg.cpu : (x86_model_t)settings.cpu;
    unsigned khz = started ? s_cfg.cpu_hz / 1000 : settings_cpu_khz();
    bool fpu = started ? s_cfg.fpu : settings_has_fpu();
    pc_machine_t m;
    pc_get_machine(&m);

    snprintf(text, sizeof(text), "%s: %s %s at %u%s MHz%s%s%s <span class=\"dim\">(%.2f million instructions a "
             "second)</span>", X86_ISP5(cpu) ? "A Pentium" : X86_IS486(cpu) ? "A 486" : cpu >= X86_80386 ? "A 386" : at ? "IBM PC/AT" : "IBM PC/XT",
             X86_ISP5(cpu) ? "a" : "an",
             cpu == X86_80386 ? "80386DX" : pc_cpu_name(cpu), khz / 1000, khz == 4772 ? ".77" : "",
             !fpu ? "" : X86_IS486(cpu) ? " with its FPU" : cpu >= X86_80386 ? " with a 387" :
             cpu == X86_80286 ? " with a 287" : " with an 8087",
             !at ? "" : m.v86 ? ", V86 mode" : m.protected_mode ? ", protected mode" : ", real mode",
             m.paging ? ", paging" : "", s->insns * (double)pc_screen_hz() / 1e6);
    emu_json_row(j, "System", text);

    if (at) {
        snprintf(text, sizeof(text), "%u KB conventional, %u KB extended (XMS with a driver: HIMEM); the A20 "
                 "gate %s; no EMS", started ? s_cfg.conv_kb : settings.ram_kb, ext, m.a20 ? "open" : "closed");
    } else {
        snprintf(text, sizeof(text), "%u KB conventional (an XT has no extended memory); no EMS",
                 started ? s_cfg.conv_kb : settings.ram_kb);
    }
    emu_json_row(j, "Memory", text);
    /* DOS's, below 640 KB (FreeCOM keeps ~68 KB of it at the prompt; MS-DOS's
     * COMMAND.COM holds the rest for its transient part, counted free: a
     * program it starts gets it)
     */
    uint32_t free_kb, largest_kb;
    char holder[9];
    bool windows = false;
    uint32_t win_free_kb, win_total_kb;
    if (started && pc_os2_running()) {
        /* OS/2 1.x: all of the memory is its kernel's (the DOS box's below
         * 640 KB a block of it), DOS's chains in there not DOS's
         */
        unsigned all_kb = s_cfg.conv_kb + s_cfg.ext_kb;
        if (pc_os2_memory(&free_kb, &largest_kb)) {
            snprintf(text, sizeof(text), "OS/2 is running: %u KB of %u KB free <span class=\"dim\">(largest block "
                     "%u KB; as its kernel's memory arena counts it, the DOS box's memory in use)</span>",
                     (unsigned)free_kb, all_kb, (unsigned)largest_kb);
            emu_json_row_bar(j, "Free RAM", text, 100 - (int)((uint64_t)free_kb * 100 / all_kb));
        } else {
            snprintf(text, sizeof(text), "OS/2 is running <span class=\"dim\">(its memory arena being changed "
                     "just now: next time)</span>");
            emu_json_row(j, "Free RAM", text);
        }
        uint32_t box_kb;
        bool waiting;
        if (pc_os2_dos_box(&free_kb, &largest_kb, &box_kb, &waiting) && box_kb) {
            if (waiting) {
                snprintf(text, sizeof(text), "%u KB, not started yet <span class=\"dim\">(it runs only in front: "
                         "its COMMAND.COM starts with the first switch to it)</span>", (unsigned)box_kb);
                emu_json_row(j, "DOS box", text);
            } else {
                int len = snprintf(text, sizeof(text), "%u KB of %u KB", (unsigned)free_kb, (unsigned)box_kb);
                if (largest_kb < free_kb) {
                    snprintf(text + len, sizeof(text) - (size_t)len,
                             " <span class=\"dim\">(largest block %u KB)</span>", (unsigned)largest_kb);
                }
                emu_json_row_bar(j, "DOS box", text, 100 - (int)(free_kb * 100 / box_kb));
            }
        }
    } else if (started && pc_dos_memory(&free_kb, &largest_kb, holder)
               && (windows = pc_windows_holder(holder))) {
        /* Windows 3.0 or 3.1 in Standard Mode: its DOS extender took all of DOS's
         * memory (and the XMS); what's free is in Windows' own heap
         */
        if (pc_windows_memory(&win_free_kb, &win_total_kb)) {
            snprintf(text, sizeof(text), "Windows (Standard Mode) is running: %u KB of %u KB free "
                     "<span class=\"dim\">(its own memory, as its About box counts it, within a few KB; "
                     "DOS gave it all of its)</span>", (unsigned)win_free_kb, (unsigned)win_total_kb);
            emu_json_row_bar(j, "Free RAM", text, 100 - (int)((uint64_t)win_free_kb * 100 / win_total_kb));
        } else {
            snprintf(text, sizeof(text), "Windows (Standard Mode) is running: DOS gave it all of its memory "
                     "<span class=\"dim\">(0 KB of %u KB left to DOS)</span>", (unsigned)s_cfg.conv_kb);
            emu_json_row_bar(j, "Free RAM", text, 100);
        }
    } else if (started && pc_dos_memory(&free_kb, &largest_kb, holder)) {
        int len = snprintf(text, sizeof(text), "%u KB of %u KB", (unsigned)free_kb, (unsigned)s_cfg.conv_kb);
        if (largest_kb < free_kb) {
            len += snprintf(text + len, sizeof(text) - (size_t)len,
                            " <span class=\"dim\">(largest block %u KB)</span>", (unsigned)largest_kb);
        }
        if (holder[0] && len < (int)sizeof(text)) {
            /* who has it: Windows' DOS extender takes it all, a game what it needs */
            snprintf(text + len, sizeof(text) - (size_t)len, " <span class=\"dim\">(the rest: %s)</span>", holder);
        }
        emu_json_row_bar(j, "Free RAM", text, 100 - (int)(free_kb * 100 / s_cfg.conv_kb));
    }
    /* The AT's extended memory as the XMS driver (HIMEM) hands it out:
     * SMARTDRV's cache, Windows' heap and the like hold the rest
     */
    uint32_t used_kb;
    if (started && pc_xms_memory(&free_kb, &used_kb) && free_kb + used_kb > 0) {
        snprintf(text, sizeof(text), windows ? "%u KB of %u KB <span class=\"dim\">(Windows is running: its DOS "
                 "extender took what was free, for its own memory above)</span>" : "%u KB of %u KB",
                 (unsigned)free_kb, (unsigned)(free_kb + used_kb));
        emu_json_row_bar(j, "Free XMS", text, (int)(used_kb * 100 / (free_kb + used_kb)));
    }

    bool ega = video == PC_EGA || video == PC_VGA || video == VIDEO_V7;
    if (s_cfg.bios_rom) {
        snprintf(text, sizeof(text), "A %u KB BIOS ROM; the built-in one's hard disks at C8000h%s",
                 (unsigned)(s_cfg.bios_size / 1024), ega ? ", its video BIOS at C0000h" : "");
    } else {
        snprintf(text, sizeof(text), "The built-in BIOS at F0000h (no ROM image)%s",
                 !ega ? "" : video == VIDEO_V7 ? ", the Video Seven's BIOS (VESA's too) at C0000h"
                 : video == PC_VGA ? ", the VGA's BIOS at C0000h" : ", the EGA's BIOS at C0000h");
    }
    emu_json_row(j, "ROM", text);

    int n = snprintf(text, sizeof(text), "%s, BIOS mode %02Xh: %s, %d x %d at %d Hz",
                     video == VIDEO_V7 ? "Video Seven VGA (1 MB)" : video_names[video <= PC_VGA ? video : 0],
                     m.bios_mode, s->mode, s->width, s->height,
                     pc_screen_hz());
    if (strstr(s->mode, "text")) {
        snprintf(text + n, sizeof(text) - n, "; page %u, cursor at row %u, column %u", m.page, m.cursor_row,
                 m.cursor_col);
    }
    emu_json_row(j, "Screen", text);

    static char swatches[1024];         /* (the web server's task only) */
    if (m.palette_count == 0) {
        snprintf(swatches, sizeof(swatches), "Monochrome");
    } else {
        n = snprintf(swatches, sizeof(swatches), "%s: ", m.palette_count == 4 ? "Background and palette" :
                     m.palette_count == 2 ? "Black and the foreground" : !ega ? "16 colours" :
                     strstr(s->mode, "256") ? "First 16 of 256" : "16 attributes");
        for (int i = 0; i < m.palette_count && (size_t)n < sizeof(swatches); i++) {
            n += swatch(swatches + n, sizeof(swatches) - n, m.palette[i]);
        }
    }
    emu_json_row(j, "Palette", swatches);

    /* The speaker: channel 2's square wave while port 61h's bits 0 and 1 are on */
    if ((m.port61 & 3) == 3) {
        n = snprintf(text, sizeof(text), "Speaker %lu Hz", 1193182ul / (m.speaker_reload ? m.speaker_reload : 65536));
    } else {
        n = snprintf(text, sizeof(text), "Speaker off");
    }
    int keys = __builtin_popcount(m.adlib_keys);
    if (keys) {
        n += snprintf(text + n, sizeof(text) - n, "; AdLib: %d of 9 channels on%s", keys,
                      (m.adlib_rhythm & 0x20) ? ", rhythm mode" : "");
    } else {
        n += snprintf(text + n, sizeof(text) - n, "; AdLib quiet%s", (m.adlib_rhythm & 0x20) ? " (rhythm mode)" : "");
    }
    if (m.sb_playing) {
        static const char *const adpcm[5] = { "", "", " 2-bit ADPCM", " 2.6-bit ADPCM", " 4-bit ADPCM" };
        n += snprintf(text + n, sizeof(text) - n, "; Sound Blaster (A220 I7 D1): %lu Hz%s%s%s%s, speaker %s%s",
                      (unsigned long)m.sb_rate, m.sb_high ? " high-speed" : "", m.sb_auto ? " auto-init" : "",
                      adpcm[m.sb_adpcm <= 4 ? m.sb_adpcm : 0], m.sb_record ? " recording" : "",
                      m.sb_speaker ? "on" : "off", m.sb_waiting ? ", waiting for DMA" : "");
    } else {
        n += snprintf(text + n, sizeof(text) - n, "; Sound Blaster (A220 I7 D1) idle");
    }
    if (m.sb_uart || m.sb_midi_bytes) {
        snprintf(text + n, sizeof(text) - n, "; MIDI%s: %lu bytes out", m.sb_uart ? " UART mode" : "",
                 (unsigned long)m.sb_midi_bytes);
    }
    emu_json_row(j, "Sound", text);

    /* IRQ 0's rate, and the IRQs the 8259s let through */
    static const char *const irq_names[16] = {
        [0] = " timer", [1] = " keyboard", [4] = " mouse", [6] = " floppy", [7] = " sound", [8] = " clock",
        [13] = " FPU", [14] = " disk",
    };
    unsigned tenths = (unsigned)(11931820ull / (m.timer_reload ? m.timer_reload : 65536));
    n = snprintf(text, sizeof(text), "Timer %u.%u Hz; on:", tenths / 10, tenths % 10);
    int on = 0;
    for (int i = 0; i < (at ? 16 : 8); i++) {
        if (!(m.irq_masked >> i & 1) && (i < 8 || !(m.irq_masked & 0x04))) {
            n += snprintf(text + n, sizeof(text) - n, "%s %d%s", on++ ? "," : "", i,
                          i == 2 && at ? " cascade" : irq_names[i] ? irq_names[i] : "");
        }
    }
    emu_json_row(j, "Interrupts", on ? text : "All masked");

    /* COM1's mouse: powered while a driver holds DTR and RTS on */
    n = snprintf(text, sizeof(text), "COM1 (3F8h): a Microsoft mouse, ");
    if ((m.com1_mcr & 3) == 3 && m.com1_divisor) {
        static const char parity[8] = { 'N', 'O', 'N', 'E', 'N', 'M', 'N', 'S' };
        n += snprintf(text + n, sizeof(text) - n, "%lu baud %d%c%d", 115200ul / m.com1_divisor, 5 + (m.com1_lcr & 3),
                      parity[(m.com1_lcr >> 3) & 7], (m.com1_lcr & 4) ? 2 : 1);
    } else {
        n += snprintf(text + n, sizeof(text) - n, "no driver yet");
    }
    if (s_cfg.printer) {
        snprintf(text + n, sizeof(text) - n, "; LPT1 (378h): PRINTER.TXT, %u bytes", (unsigned)s_printed);
    }
    emu_json_row(j, "Ports", text);
    if (s_net && pc_net_present()) {
        usernet_stats_t ns;
        uint32_t sent, received;
        usernet_stats(s_net, &ns);
        pc_net_counts(&sent, &received);
        int k = snprintf(text, sizeof(text), "NE2000 (300h, IRQ 3) on usernet: the PC %u.%u.%u.%u%s, the gateway "
                         "192.0.2.2 (this computer), DNS 192.0.2.3; %u frames sent, %u received; TCP %u open",
                         (unsigned)(ns.guest_ip >> 24), (unsigned)(ns.guest_ip >> 16 & 255),
                         (unsigned)(ns.guest_ip >> 8 & 255), (unsigned)(ns.guest_ip & 255),
                         ns.guest_seen ? "" : " (not seen yet)", (unsigned)sent, (unsigned)received,
                         (unsigned)ns.tcp_open);
        for (int i = 0; i < s_net_cfg.nfwd && k < (int)sizeof(text) - 40; i++) {
            k += snprintf(text + k, sizeof(text) - (size_t)k, "%s%u to %u", i ? ", " : "; forwarded ",
                          (unsigned)s_net_cfg.fwd[i].host_port, (unsigned)s_net_cfg.fwd[i].guest_port);
        }
        emu_json_row(j, "Network", text);
    } else {
        emu_json_row(j, "Network", settings.net && at ? "On, but usernet couldn't start (the log says why)"
                                                      : "Off (the setup screen's Network row)");
    }

    snprintf(text, sizeof(text), "By position (US), no Pause or Windows keys; Num Lock %s, "
             "Caps Lock %s, Scroll Lock %s", (m.shift_flags & 0x20) ? "on" : "off",
             (m.shift_flags & 0x40) ? "on" : "off", (m.shift_flags & 0x10) ? "on" : "off");
    emu_json_row(j, "Keyboard", text);
    emu_json_row(j, "Disks", at ? "A:, B: 360 KB-2.88 MB (the 765); C:, D: images or read-only folders (the AT's "
                 "controller at 1F0h)" : "A:, B: 360 KB-2.88 MB (the 765); C:, D: images or read-only folders (the "
                 "BIOS's INT 13h)");
}

static void status(emu_json_t *j, int section)
{
    char text[160];
    pc_status_t s;
    pc_get_status(&s);
    if (section == EMU_STATUS_ROWS) {
        status_rows(j, &s);
        return;
    }
    for (int d = 0; d < DRIVES; d++) {
        const char *name = disks_name(d);
        if (d == CD_DRIVE) {
            snprintf(text, sizeof(text), "%u blocks, ATAPI", (unsigned)pc_cd_blocks());
            emu_json_drive_space(j, drive_names[d], name, true, false, pc_cd_reads(), 0,
                                 name ? text : NULL, 0, (uint64_t)pc_cd_blocks() * 2048);
            continue;
        }
        if (d >= PC_FLOPPIES) {
            snprintf(text, sizeof(text), "%u MB, cylinder %u", (unsigned)(pc_hd_size(d - PC_FLOPPIES) >> 20),
                     (unsigned)s.cylinder[d]);
        } else {
            snprintf(text, sizeof(text), "cylinder %u", (unsigned)s.cylinder[d]);
        }
        uint64_t free_bytes, size = space_get(d, &free_bytes);
        emu_json_drive_space(j, drive_names[d], name, disk_write_protected(d), s.light == d, s.reads[d],
                             s.writes[d], name ? text : NULL, free_bytes, size);
    }
}

/* ---- Console ---- */

static void console_info(char *buf, size_t len)
{
    pc_status_t s;
    pc_get_status(&s);
    snprintf(buf, len, "frames %lu CS:IP %04X:%04X insns %lu %s %dx%d", (unsigned long)s.frames, s.cs, s.ip,
             (unsigned long)s.insns, s.mode, s.width, s.height);
}

/*   k <hex>            tap the key with that scan code (set 1; E0xx extended)
 *   K <hex> <0|1>      key down (1) or up (0)
 *   M <dx> <dy> <buttons>   serial mouse motion, 1 left and 2 right
 *   T <text>           type text (\n Enter)
 */
static bool console_command(const char *line)
{
    switch (line[0]) {
    case 'M': {
        int dx, dy, buttons;
        char extra;
        if (sscanf(line + 1, "%d %d %d %c", &dx, &dy, &buttons, &extra) != 3 ||
            dx < -32768 || dx > 32767 || dy < -32768 || dy > 32767 || buttons < 0 || buttons > 3) {
            return false;
        }
        hid_mouse(dx, dy, (uint8_t)buttons);
        return true;
    }
    case 'k': {
        unsigned code = strtoul(line + 1, NULL, 16);
        pc_key((uint16_t)code, true);
        usleep((80) * 1000);
        pc_key((uint16_t)code, false);
        return true;
    }
    case 'K': {
        unsigned code = 0, down = 0;
        if (sscanf(line + 1, "%x %u", &code, &down) == 2) {
            pc_key((uint16_t)code, down);
        }
        return true;
    }
    case 'T': {
        static char text[256];
        const char *p = line + 1;
        while (*p == ' ') {
            p++;
        }
        int n = 0;
        for (; *p && n < (int)sizeof(text) - 1; p++) {
            if (p[0] == '\\' && p[1] == 'n') {
                text[n++] = '\n';
                p++;
            } else {
                text[n++] = *p;
            }
        }
        text[n] = 0;
        pc_type(text);
        return true;
    }
    default:
        return false;
    }
}

/* ---- The machine ---- */

/* esp32pc's main/web/pcfiles.js, built in (pcfiles_js.h): files and folders
 * dropped on the web page become a FAT floppy or hard disk image in the
 * browser
 */

static const emu_machine_t machine = {
    .name = "IBM PC",
    .short_name = "PC",
    .view_width = 800,          /* 4:3 for every mode: 960 x 720 on the Tab5 */
    .scale = EMU_SCALE_SMOOTH,
    .reserve_memory = reserve_memory,
    .start = start,
    .reset = pc_reset,
    .run_frame = run_frame,
    .halted = pc_halted,
    .screen_mode = screen_mode,
    .screen_signature = pc_screen_signature,
    .render_line = pc_render_line_rgb565,
    .audio_hz = PC_AUDIO_HZ,
    .audio_enable = pc_audio_enable,
    .audio_render = pc_audio_render,
    .audio_pending = pc_audio_pending,
    .hid_key = hid_key,
    .hid_mouse = hid_mouse,
    .touchpad = touchpad,
    .choices = choices,
    .choice_count = CHOICES,
    .choice_names = choice_names,
    .disks = &disks,
    .web_script = (const char *)pcfiles_js,
    .web_script_end = (const char *)pcfiles_js + PCFILES_JS_SIZE,
    .status = status,
    .console_info = console_info,
    .console_command = console_command,
    .typing = pc_typing,
    .every_second = every_second,
};

int main(int argc, char **argv)
{
    return emu_main(&machine, argc, argv);
}
