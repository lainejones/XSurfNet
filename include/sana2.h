/*
 * XSurfNet - SANA-II definitions (from PrismNet's sana2defs.h).
 * GPL-3.0-only, see LICENSE.
 *
 * Written from the public SANA-II Network Device Driver Specification, so no
 * NDK/SDK header is needed. Names follow the specification.
 */
#ifndef XSURFNET_SANA2_H
#define XSURFNET_SANA2_H

#include <exec/types.h>
#include <exec/io.h>
#include <utility/tagitem.h>

#define SANA2_MAX_ADDR_BITS   128
#define SANA2_MAX_ADDR_BYTES  ((SANA2_MAX_ADDR_BITS + 7) / 8)

struct IOSana2Req {
    struct IORequest ios2_Req;
    ULONG  ios2_WireError;
    ULONG  ios2_PacketType;
    UBYTE  ios2_SrcAddr[SANA2_MAX_ADDR_BYTES];
    UBYTE  ios2_DstAddr[SANA2_MAX_ADDR_BYTES];
    ULONG  ios2_DataLength;
    APTR   ios2_Data;
    APTR   ios2_StatData;
    APTR   ios2_BufferManagement;
};

/* io_Flags */
#define SANA2IOB_RAW    7
#define SANA2IOF_RAW    (1 << SANA2IOB_RAW)
#define SANA2IOB_BCAST  6
#define SANA2IOF_BCAST  (1 << SANA2IOB_BCAST)
#define SANA2IOB_MCAST  5
#define SANA2IOF_MCAST  (1 << SANA2IOB_MCAST)

/* OpenDevice() flags */
#define SANA2OPB_MINE   0
#define SANA2OPF_MINE   (1 << SANA2OPB_MINE)
#define SANA2OPB_PROM   1
#define SANA2OPF_PROM   (1 << SANA2OPB_PROM)

/* Buffer-management tags (ios2_BufferManagement at OpenDevice time) */
#define S2_Dummy            (TAG_USER + 0xB0000)
#define S2_CopyToBuff       (S2_Dummy + 1)
#define S2_CopyFromBuff     (S2_Dummy + 2)
#define S2_PacketFilter     (S2_Dummy + 3)
#define S2_CopyToBuff16     (S2_Dummy + 4)   /* copy functions, like S2_CopyToBuff */
#define S2_CopyFromBuff16   (S2_Dummy + 5)
#define S2_CopyToBuff32     (S2_Dummy + 6)
#define S2_CopyFromBuff32   (S2_Dummy + 7)
#define S2_DMACopyToBuff32  (S2_Dummy + 8)   /* R3: a0 = cookie -> longword-aligned buffer or NULL */
#define S2_DMACopyFromBuff32 (S2_Dummy + 9)

/* Receive sum: a private extension between PrismNet and drivers that know it
 * (not part of SANA-II; a driver that does not know the tag ignores it, a
 * stack that does not pass it gets nothing new). For drivers that fill the
 * buffer S2_DMACopyToBuff32 gave them and can sum the bytes while they read
 * them from the hardware, so the stack need not read the packet again for
 * its TCP checksum.
 *   ti_Data: void func(a0 = cookie, d0 = sum, d1 = length)
 * The driver calls it after it has filled the direct buffer of a read that
 * is not raw and before it replies the request: cookie is the request's
 * ios2_Data, length the number of bytes it stored (the request's
 * ios2_DataLength, the packet without its link header), sum their Internet
 * checksum before the final inversion: the 16-bit one's complement sum of
 * the data as big-endian words, a last odd byte counting as a high byte.
 * The call is optional per packet. Context and registers as for the copy
 * functions: it may run in an interrupt and only stores two words. */
#define S2_PN_RxSum         (TAG_USER + 0x504E0001)

/* Commands (CMD_READ / CMD_WRITE are the standard exec ones) */
#define S2_DEVICEQUERY          (CMD_NONSTD + 0)
#define S2_GETSTATIONADDRESS    (CMD_NONSTD + 1)
#define S2_CONFIGINTERFACE      (CMD_NONSTD + 2)
#define S2_ADDMULTICASTADDRESS  (CMD_NONSTD + 5)
#define S2_DELMULTICASTADDRESS  (CMD_NONSTD + 6)
#define S2_MULTICAST            (CMD_NONSTD + 7)
#define S2_BROADCAST            (CMD_NONSTD + 8)
#define S2_TRACKTYPE            (CMD_NONSTD + 9)
#define S2_UNTRACKTYPE          (CMD_NONSTD + 10)
#define S2_GETTYPESTATS         (CMD_NONSTD + 11)
#define S2_GETSPECIALSTATS      (CMD_NONSTD + 12)
#define S2_GETGLOBALSTATS       (CMD_NONSTD + 13)
#define S2_ONEVENT              (CMD_NONSTD + 14)
#define S2_READORPHAN           (CMD_NONSTD + 15)
#define S2_ONLINE               (CMD_NONSTD + 16)
#define S2_OFFLINE              (CMD_NONSTD + 17)

/* io_Error values */
#define S2ERR_NO_ERROR       0
#define S2ERR_NO_RESOURCES   1
#define S2ERR_BAD_ARGUMENT   3
#define S2ERR_BAD_STATE      4
#define S2ERR_BAD_ADDRESS    5
#define S2ERR_MTU_EXCEEDED   6
#define S2ERR_NOT_SUPPORTED  8
#define S2ERR_SOFTWARE       9
#define S2ERR_OUTOFSERVICE   10
#define S2ERR_TX_FAILURE     11

/* Wire types (Sana2DeviceQuery.HardwareType) */
#define S2WireType_Ethernet  1
#define S2WireType_IEEE802   6
#define S2WireType_PPP       253
#define S2WireType_SLIP      254
#define S2WireType_CSLIP     255
#define S2WireType_PLIP      420

struct Sana2DeviceQuery {
    ULONG SizeAvailable;
    ULONG SizeSupplied;
    ULONG DevQueryFormat;
    ULONG DeviceLevel;
    UWORD AddrFieldSize;    /* in bits */
    ULONG MTU;
    ULONG BPS;
    ULONG HardwareType;
    ULONG RawMTU;           /* level 0 format, optional */
};

/* wire errors (ios2_WireError) */
#define S2WERR_GENERIC_ERROR      0
#define S2WERR_NOT_CONFIGURED     1
#define S2WERR_UNIT_ONLINE        2
#define S2WERR_UNIT_OFFLINE       3
#define S2WERR_ALREADY_TRACKED    4
#define S2WERR_NOT_TRACKED        5
#define S2WERR_BUFF_ERROR         6
#define S2WERR_SRC_ADDRESS        7
#define S2WERR_DST_ADDRESS        8
#define S2WERR_BAD_BROADCAST      9
#define S2WERR_BAD_MULTICAST     10
#define S2WERR_MULTICAST_FULL    11
#define S2WERR_BAD_EVENT         12
#define S2WERR_BAD_STATDATA      13
#define S2WERR_IS_CONFIGURED     15
#define S2WERR_NULL_POINTER      16
#define S2WERR_TOO_MANY_RETRIES  17

/* events (S2_ONEVENT: the mask is in ios2_WireError) */
#define S2EVENT_ERROR     (1UL << 0)
#define S2EVENT_TX        (1UL << 1)
#define S2EVENT_RX        (1UL << 2)
#define S2EVENT_ONLINE    (1UL << 3)
#define S2EVENT_OFFLINE   (1UL << 4)
#define S2EVENT_BUFF      (1UL << 5)
#define S2EVENT_HARDWARE  (1UL << 6)
#define S2EVENT_SOFTWARE  (1UL << 7)

struct Sana2DeviceStats {
    ULONG PacketsReceived;
    ULONG PacketsSent;
    ULONG BadData;
    ULONG Overruns;
    ULONG Unused;
    ULONG UnknownTypesReceived;
    ULONG Reconfigurations;
    ULONG LastStartSecs;            /* struct timeval LastStart */
    ULONG LastStartMicro;
};

struct Sana2SpecialStatHeader {
    ULONG RecordCountMax;
    ULONG RecordCountSupplied;
};

#endif /* XSURFNET_SANA2_H */
