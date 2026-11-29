export module npc.DicArchCounterStats;
import std;

// CounterId 的顺序就是 DicArchCounterStats::Values 的存储顺序，也是
// CounterDescriptors 的下标。两者由 csrc/sim/PerfCounterList.def 同时展开，
// 不再维护独立的字段表和 descriptor 索引。
export enum class CounterId : std::size_t
{
#define NPC_COUNTER(Id, ...) Id,
#define NPC_EVENT_COUNTER(Id, ...) Id,
#define NPC_LATENCY_COUNTER(Id, ...) Id,
#define NPC_TEXT_COUNTER(Id, ...) Id,
#define NPC_INTERNAL_COUNTER(Id, ...) Id,
// CSV 列顺序段不参与枚举展开。
#define NPC_CSV_COUNTER(...)
#define NPC_CSV_DERIVED(...)
#include "sim/PerfCounterList.def"
#undef NPC_CSV_DERIVED
#undef NPC_CSV_COUNTER
#undef NPC_INTERNAL_COUNTER
#undef NPC_TEXT_COUNTER
#undef NPC_LATENCY_COUNTER
#undef NPC_EVENT_COUNTER
#undef NPC_COUNTER
    Count,
};

export inline constexpr std::size_t CounterCount{
    static_cast<std::size_t>(CounterId::Count)};

export struct DicArchCounterStats
{
    std::array<std::size_t, CounterCount> Values{};

    constexpr std::size_t &operator[](CounterId Id) noexcept
    {
        return Values[static_cast<std::size_t>(Id)];
    }
    constexpr const std::size_t &operator[](CounterId Id) const noexcept
    {
        return Values[static_cast<std::size_t>(Id)];
    }
};

// BranchOperation 的统一语义是“条件分支 + JAL + JALR 总数”。单独的
// JALOperation/JALROperation 是它的子集。保留饱和减法，使读取旧记录或
// 手工构造统计值时也不会因无符号下溢打印一个接近 SIZE_MAX 的数字。
export constexpr std::size_t ConditionalBranchCount(const DicArchCounterStats &stats) noexcept
{
    const auto jumps{stats[CounterId::JALOperation] +
                     stats[CounterId::JALROperation]};
    return stats[CounterId::BranchOperation] >= jumps
               ? stats[CounterId::BranchOperation] - jumps
               : 0;
}

export constexpr std::size_t ClassifiedInstructionCount(const DicArchCounterStats &stats) noexcept
{
    return stats[CounterId::ArithmeticOperation] +
           stats[CounterId::MDUComplete] +
           stats[CounterId::MemoryAccessOperation] +
           stats[CounterId::ControlStatusRegisterOperation] +
           stats[CounterId::BranchOperation];
}

// 与 RTL 的 PerfEventKind 编码保持一致。把事件归类集中在可测试函数中，
// 避免 JAL/JALR 只增加子计数却漏掉 branch/jump 总数。enabled 位掩码让
// 单计数器开关关闭的类型不再参与分类统计（默认全开保持原语义）。
export inline constexpr unsigned PerfEventALU = 1U << 0;
export inline constexpr unsigned PerfEventMEM = 1U << 1;
export inline constexpr unsigned PerfEventCSR = 1U << 2;
export inline constexpr unsigned PerfEventBRANCH = 1U << 3;
export inline constexpr unsigned PerfEventJAL = 1U << 4;
export inline constexpr unsigned PerfEventJALR = 1U << 5;
export inline constexpr unsigned PerfEventAll =
    PerfEventALU | PerfEventMEM | PerfEventCSR | PerfEventBRANCH | PerfEventJAL |
    PerfEventJALR;
export constexpr void RecordExecutionEvent(
    DicArchCounterStats &stats, unsigned event_kind,
    unsigned enabled = PerfEventAll) noexcept
{
    switch (event_kind)
    {
    case 1:
        if (enabled & PerfEventALU)
            ++stats[CounterId::ArithmeticOperation];
        break;
    case 2:
        if (enabled & PerfEventMEM)
            ++stats[CounterId::MemoryAccessOperation];
        break;
    case 3:
        if (enabled & PerfEventCSR)
            ++stats[CounterId::ControlStatusRegisterOperation];
        break;
    case 4:
        if (enabled & PerfEventBRANCH)
            ++stats[CounterId::BranchOperation];
        break;
    case 5:
        if (enabled & PerfEventBRANCH)
            ++stats[CounterId::BranchOperation];
        if (enabled & PerfEventJAL)
            ++stats[CounterId::JALOperation];
        break;
    case 6:
        if (enabled & PerfEventBRANCH)
            ++stats[CounterId::BranchOperation];
        if (enabled & PerfEventJALR)
            ++stats[CounterId::JALROperation];
        break;
    default: break;
    }
}

export struct CachePerformanceEstimate
{
    std::size_t access_count{0};
    double hit_rate{0.0};
    double miss_service_cycle{0.0};
    double amat{0.0};
};

// service_cycle 是只属于 miss/refill 的额外服务周期，而不是所有访问的
// LSU/IFU 占用周期。无访问时 AMAT 没有定义，记为 0；只要存在访问，即使
// miss 为 0，AMAT 也应等于 hit latency，而不是错误地显示为 0。
export constexpr CachePerformanceEstimate EstimateCachePerformance(
    std::size_t hit,
    std::size_t miss,
    std::size_t service_cycle,
    double hit_latency = 1.0) noexcept
{
    const auto access_count{hit + miss};
    if (access_count == 0)
        return {};

    const auto hit_rate{static_cast<double>(hit) /
                        static_cast<double>(access_count)};
    const auto miss_service_cycle{
        miss > 0 ? static_cast<double>(service_cycle) / static_cast<double>(miss)
                 : 0.0};
    const auto miss_rate{static_cast<double>(miss) /
                         static_cast<double>(access_count)};
    return {
        access_count,
        hit_rate,
        miss_service_cycle,
        hit_latency + miss_rate * miss_service_cycle};
}
