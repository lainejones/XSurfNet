/*
 * xssum - what does summing a frame while it is read from the X-Surf cost,
 * against reading it and summing it afterwards? (diagnostic)
 * Part of XSurfNet. GPL-3.0-only, see LICENSE.
 *
 * Run only while no driver uses the card: it resets the chip. Writes a
 * pattern into the chip's buffer, then reads frames of 1460 bytes into fast
 * memory three ways (E-clock): the driver's plain long moves, xs_readsum
 * (dev/readsum.S, the driver's own routine), and the plain read followed by
 * a separate sum of the buffer, which is what a TCP/IP stack does when the
 * driver hands it no sum. Also checks xs_readsum's result and that it writes
 * nothing past the length it was given, for every length from 1 to 1514.
 */
#include <stdio.h>
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <devices/timer.h>
#include <libraries/configvars.h>
#include <proto/exec.h>
#include <proto/expansion.h>
#include <proto/timer.h>

struct ExpansionBase *ExpansionBase;
struct Device *TimerBase;

extern ULONG xs_readsum(volatile ULONG *port, UBYTE *buf, ULONG len, ULONG sum);
extern ULONG xs_memsum(const ULONG *buf, ULONG len);

static volatile UBYTE *nic;
#define NR(r)    nic[(r) * 2]
#define NW(r, v) (nic[(r) * 2] = (v))
#define DATAW    ((volatile UWORD *)(nic + 0x20))
#define DATAL    ((volatile ULONG *)(nic + 0x20))
#define DATAB    (nic + 0x20)

#define FRAME  1460
#define FRAMES 2048
#define MAXLEN 1514

static ULONG efreq;

static ULONG now_us(void)
{
    struct EClockVal e;
    ReadEClock(&e);
    return (ULONG)((((unsigned long long)e.ev_hi << 32) | e.ev_lo) * 1000000ULL / efreq);
}

static void waitrdc(void)
{
    int n;
    for (n = 0; n < 100000; n++) if (NR(7) & 0x40) break;
    NW(7, 0x40);
}

static void setup(UWORD addr, UWORD len, UBYTE cmd)
{
    NW(0, 0x22);
    NW(7, 0x40);
    NW(0x0A, len); NW(0x0B, len >> 8);
    NW(0x08, addr); NW(0x09, addr >> 8);
    NW(0, cmd);
}

/* the driver's rdma_read_exact */
static void read_plain(UBYTE *buf, UWORD len)
{
    volatile ULONG *d = DATAL;
    ULONG *l = (ULONG *)buf;
    UWORD n = len >> 2;
    setup(0x4000, (len + 1) & ~1, 0x0A);
    while (n >= 8) {
        l[0] = *d; l[1] = *d; l[2] = *d; l[3] = *d;
        l[4] = *d; l[5] = *d; l[6] = *d; l[7] = *d;
        l += 8; n -= 8;
    }
    while (n--) *l++ = *d;
    buf = (UBYTE *)l;
    if (len & 2) { *(UWORD *)buf = *DATAW; buf += 2; }
    if (len & 1) *buf = *DATAW >> 8;
    waitrdc();
}

static ULONG read_sum(UBYTE *buf, UWORD len)
{
    ULONG s;
    setup(0x4000, (len + 1) & ~1, 0x0A);
    s = xs_readsum(DATAL, buf, len, 0);
    waitrdc();
    s = (s >> 16) + (s & 0xFFFF);
    s = (s >> 16) + (s & 0xFFFF);
    return s;
}

/* a plain sum of memory, to check xs_readsum against */
static ULONG mem_sum(const UBYTE *buf, UWORD len)
{
    const ULONG *l = (const ULONG *)buf;
    ULONG s = 0, v;
    UWORD n = len >> 2;
    while (n--) { v = *l++; s += v; if (s < v) s++; }
    buf = (const UBYTE *)l;
    if (len & 2) { v = *(const UWORD *)buf; buf += 2; s += v; if (s < v) s++; }
    if (len & 1) { v = (ULONG)*buf << 8; s += v; if (s < v) s++; }
    s = (s >> 16) + (s & 0xFFFF);
    s = (s >> 16) + (s & 0xFFFF);
    return s;
}

static void report(const char *what, ULONG us)
{
    printf("%-28s %4lu us a frame  (%lu us for %d frames of %d bytes)\n", what,
           (unsigned long)((us + FRAMES / 2) / FRAMES), (unsigned long)us, FRAMES, FRAME);
}

static int driver_open(const char *name)
{
    struct Library *d = (struct Library *)FindName(&SysBase->DeviceList, (CONST_STRPTR)name);
    return d && d->lib_OpenCnt;
}

int main(void)
{
    struct ConfigDev *cd;
    struct timerequest tr;
    UBYTE *buf, *ref;
    ULONG t0, i, k, seed = 0x12345678, bad = 0, over = 0, sink = 0, us[3][3];
    ULONG badlen = 0, badsum = 0, goodsum = 0;
    int round;

    if (!(ExpansionBase = (struct ExpansionBase *)OpenLibrary("expansion.library", 37))) return 20;
    cd = FindConfigDev(NULL, 4626, 23);
    CloseLibrary((struct Library *)ExpansionBase);
    if (!cd) { printf("no X-Surf\n"); return 20; }
    nic = (volatile UBYTE *)cd->cd_BoardAddr + 0x8000 + 0x300 * 2;
    if (OpenDevice("timer.device", UNIT_ECLOCK, (struct IORequest *)&tr, 0)) return 20;
    TimerBase = tr.tr_node.io_Device;
    { struct EClockVal e; efreq = ReadEClock(&e); }
    buf = AllocMem(MAXLEN + 8, MEMF_FAST);
    ref = AllocMem(MAXLEN + 8, MEMF_FAST);
    if (!buf || !ref) { printf("no fast memory\n"); return 20; }
    printf("X-Surf at $%08lx, E-clock %lu Hz, buffer at $%08lx\n",
           (unsigned long)cd->cd_BoardAddr, (unsigned long)efreq, (unsigned long)buf);
    for (i = 0; i < MAXLEN + 2; i++) { seed = seed * 1103515245 + 12345; ref[i] = seed >> 16; }

    /* nobody else runs from here to the end (about 15 s), so no stack can
     * open the driver while the chip is ours */
    Forbid();
    if (driver_open("xsurfnet.device") || driver_open("x-surf.device")) {
        Permit();
        printf("a driver has the card open: stop the stack first\n");
        return 10;
    }

    /* reset, 8-bit write + read first (real X-Surf quirk), then 16-bit */
    NW(0, 0x21);
    NW(0x1F, NR(0x1F));
    for (i = 0; i < 5000 && !(NR(7) & 0x80); i++) ;
    NW(7, 0xFF); NW(0x0F, 0);
    NW(0x0C, 0x20); NW(0x0D, 0x02); NW(0x01, 0x46); NW(0x02, 0x80);
    NW(0x0E, 0x48);
    setup(0x4000, 32, 0x12); for (i = 0; i < 32; i++) *DATAB = i; waitrdc();
    setup(0x4000, 32, 0x0A); for (i = 0; i < 32; i++) (void)*DATAB; waitrdc();
    NW(0x0E, 0x49);

    /* the pattern into the chip's buffer */
    setup(0x4000, MAXLEN + 2, 0x12);
    for (i = 0; i < (MAXLEN + 2) / 4; i++) *DATAL = ((ULONG *)ref)[i];
    waitrdc();

    /* every length: same bytes, right sum, nothing written past the end */
    for (i = 1; i <= MAXLEN; i++) {
        ULONG s;
        for (k = 0; k < MAXLEN + 8; k++) buf[k] = 0xA5;
        s = read_sum(buf, i);
        for (k = 0; k < i; k++) if (buf[k] != ref[k]) break;
        if (k < i || s != mem_sum(ref, i)) {
            if (!bad++) { badlen = i + (k < i ? 0x10000 : 0); badsum = s; goodsum = mem_sum(ref, i); }
        }
        for (k = i; k < MAXLEN + 8; k++) if (buf[k] != 0xA5) { over++; break; }
    }

    for (round = 0; round < 3; round++) {
        t0 = now_us();
        for (k = 0; k < FRAMES; k++) read_plain(buf, FRAME);
        us[round][0] = now_us() - t0;

        t0 = now_us();
        for (k = 0; k < FRAMES; k++) sink += read_sum(buf, FRAME);
        us[round][1] = now_us() - t0;

        t0 = now_us();
        for (k = 0; k < FRAMES; k++) { read_plain(buf, FRAME); sink += xs_memsum((ULONG *)buf, FRAME); }
        us[round][2] = now_us() - t0;
    }

    /* leave the chip as the driver does: reset, stopped, 8-bit, no interrupts */
    NW(0x1F, NR(0x1F));
    for (i = 0; i < 5000 && !(NR(7) & 0x80); i++) ;
    NW(0, 0x21);
    NW(0x0E, 0x48);
    NW(0x0F, 0);
    NW(7, 0xFF);
    Permit();

    printf("lengths 1 to %d: %lu wrong, %lu wrote past the end\n", MAXLEN, (unsigned long)bad, (unsigned long)over);
    if (bad) printf("first: length %lu, %s (sum %04lx, should be %04lx)\n", (unsigned long)(badlen & 0xFFFF),
                    badlen >> 16 ? "data differs" : "sum differs", (unsigned long)badsum, (unsigned long)goodsum);
    for (round = 0; round < 3; round++) {
        report("read", us[round][0]);
        report("read and sum in one pass", us[round][1]);
        report("read, then sum the buffer", us[round][2]);
    }
    FreeMem(buf, MAXLEN + 8); FreeMem(ref, MAXLEN + 8);
    CloseDevice((struct IORequest *)&tr);
    return sink == 0xFFFFFFFF ? 5 : 0;
}