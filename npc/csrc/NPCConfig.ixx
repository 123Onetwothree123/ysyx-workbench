// 固定 RV32E 配置，手写维护。
export module npc.NPCConfig;

import std;

export namespace npc
{
using XWord = std::uint32_t;

inline constexpr int XHexDigits{8};

inline constexpr std::uint32_t SocMBase{0x20000000ULL};
inline constexpr std::uint32_t SocMSize{0x1000ULL};
inline constexpr std::uint32_t SocFlashBase{0x30000000ULL};
inline constexpr std::uint32_t SocFlashSize{0x10000000ULL};
// Flash XIP 复位：CPU 直接从 Flash 基地址取指，MROM 不再承担启动。
inline constexpr std::uint32_t SocResetPC{SocFlashBase};
inline constexpr std::uint32_t PmaCLINTBase{0x2000000ULL};
inline constexpr std::uint32_t PmaCLINTSize{0x10000ULL};
inline constexpr std::uint32_t PmaSramBase{0xf000000ULL};
inline constexpr std::uint32_t PmaSramSize{0x8000ULL};
inline constexpr std::uint32_t PmaUartBase{0x10000000ULL};
inline constexpr std::uint32_t PmaUartSize{0x1000ULL};
inline constexpr std::uint32_t PmaSpiBase{0x10001000ULL};
inline constexpr std::uint32_t PmaSpiSize{0x1000ULL};
inline constexpr std::uint32_t PmaGpioBase{0x10002000ULL};
inline constexpr std::uint32_t PmaGpioSize{0x10ULL};
inline constexpr std::uint32_t PmaKeyboardBase{0x10011000ULL};
inline constexpr std::uint32_t PmaKeyboardSize{0x8ULL};
inline constexpr std::uint32_t PmaVgaBase{0x21000000ULL};
inline constexpr std::uint32_t PmaVgaSize{0x200000ULL};
inline constexpr std::uint32_t PmaMromBase{0x20000000ULL};
inline constexpr std::uint32_t PmaMromSize{0x1000ULL};
inline constexpr std::uint32_t PmaFlashBase{0x30000000ULL};
inline constexpr std::uint32_t PmaFlashSize{0x10000000ULL};
inline constexpr std::uint32_t PmaPsramBase{0x80000000ULL};
inline constexpr std::uint32_t PmaPsramSize{0x400000ULL};
inline constexpr std::uint32_t PmaSdramBase{0xa0000000ULL};
inline constexpr std::uint32_t PmaSdramSize{0x2000000ULL};
inline constexpr std::uint32_t PmaChipLinkMmioBase{0x40000000ULL};
inline constexpr std::uint32_t PmaChipLinkMmioSize{0x40000000ULL};
inline constexpr std::uint32_t PmaChipLinkMemBase{0xc0000000ULL};
inline constexpr std::uint32_t PmaChipLinkMemSize{0x40000000ULL};
inline constexpr std::uint32_t PmaSocResetAddr{SocResetPC};
inline constexpr std::uint32_t MBase{SocMBase};
inline constexpr std::uint32_t MSize{SocMSize};
inline constexpr std::uint32_t ResetPC{SocResetPC};
inline constexpr std::uint32_t CachePadding{0U};

// RV32E，M 模式；不实现 M/A/C/F/D/S/U、MMU、TLB。
inline constexpr bool HasE{true};
inline constexpr bool HasICache{true};
inline constexpr bool HasSimulationABI{true};
#ifdef NPC_ENABLE_SDB
inline constexpr bool HasSDB{true};
#else
inline constexpr bool HasSDB{false};
#endif
#ifdef NPC_ENABLE_DIFFTEST
inline constexpr bool HasDiffTest{true};
#else
inline constexpr bool HasDiffTest{false};
#endif
inline constexpr bool HasMTrace{false};
inline constexpr bool HasITrace{true};
inline constexpr bool HasITraceWriteFile{true};
#ifdef NPC_ENABLE_FTRACE
inline constexpr bool HasFTrace{true};
#else
inline constexpr bool HasFTrace{false};
#endif
inline constexpr bool HasIRingBuf{false};
#ifdef NPC_ENABLE_WATCHPOINT
inline constexpr bool HasWatchpoint{true};
#else
inline constexpr bool HasWatchpoint{false};
#endif
inline constexpr bool HasTraceVCD{false};
inline constexpr bool HasTraceFST{false};
#ifdef NPC_ENABLE_NVBOARD
inline constexpr bool HasNvBoard{true};
#else
inline constexpr bool HasNvBoard{false};
#endif

inline constexpr std::string_view PDK{"icsprout55"};
inline constexpr std::string_view TraceFile{"waveform.vcd"};
inline constexpr std::size_t TraceDepth{0};
inline constexpr std::size_t IRingBufSize{512};
inline constexpr std::size_t WatchpointNum{32};
inline constexpr std::size_t NvBoardUpdateInterval{100};


// 总性能计数器开关：make run-perf / NPC_PERF=y 时由 -DNPC_ENABLE_PERF 打开。
// 不再维护每个计数器单独的 PerfDicArchCounter* 开关。
#ifdef NPC_ENABLE_PERF
inline constexpr bool HasDicArchCounter{true};
#else
inline constexpr bool HasDicArchCounter{false};
#endif

inline constexpr std::string_view ConfigHash{"fixed-rv32e"};
}
