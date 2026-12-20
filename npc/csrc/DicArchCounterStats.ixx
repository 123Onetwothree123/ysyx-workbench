export module npc.DicArchCounterStats;
import std;
// CounterId 的顺序就是 DicArchCounterStats::Values 的存储顺序，也是
// CounterDescriptors 的下标。两者由同一张 PerfTables 表生成，不再维护
// 独立的字段表和 descriptor 索引。
export import npc.PerfTables;
export import npc.PerfTypes;
// 历史消费者在全局命名空间使用 CounterId / PerfEvent*；保留这些别名，
// 数据与枚举本体由 npc.PerfTables / npc.PerfTypes 提供。
export using CounterId = npc::CounterId;
export inline constexpr std::size_t CounterCount = npc::CounterCount;
export inline constexpr unsigned PerfEventALU = npc::PerfEventALU;
export inline constexpr unsigned PerfEventMEM = npc::PerfEventMEM;
export inline constexpr unsigned PerfEventCSR = npc::PerfEventCSR;
export inline constexpr unsigned PerfEventBRANCH = npc::PerfEventBRANCH;
export inline constexpr unsigned PerfEventJAL = npc::PerfEventJAL;
export inline constexpr unsigned PerfEventJALR = npc::PerfEventJALR;
export inline constexpr unsigned PerfEventAll = npc::PerfEventAll;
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
    const auto jumps{stats[CounterId::JALOperation] + stats[CounterId::JALROperation]};
    return stats[CounterId::BranchOperation] >= jumps ? stats[CounterId::BranchOperation] - jumps : 0;
}
export constexpr std::size_t ClassifiedInstructionCount(const DicArchCounterStats &stats) noexcept
{
    return stats[CounterId::ArithmeticOperation] + stats[CounterId::MemoryAccessOperation] + stats[CounterId::ControlStatusRegisterOperation] + stats[CounterId::BranchOperation];
}
// 与 RTL 的 PerfEventKind 编码保持一致。把事件归类集中在可测试函数中，
// 避免 JAL/JALR 只增加子计数却漏掉 branch/jump 总数。
export constexpr void RecordExecutionEvent(DicArchCounterStats &stats, unsigned event_kind, unsigned enabled = PerfEventAll) noexcept
{
    switch (event_kind)
    {
    case 1:
        if (enabled & PerfEventALU)
        {
            ++stats[CounterId::ArithmeticOperation];
        }
        break;
    case 2:
        if (enabled & PerfEventMEM)
        {
            ++stats[CounterId::MemoryAccessOperation];
        }
        break;
    case 3:
        if (enabled & PerfEventCSR)
        {
            ++stats[CounterId::ControlStatusRegisterOperation];
        }
        break;
    case 4:
        if (enabled & PerfEventBRANCH)
        {
            ++stats[CounterId::BranchOperation];
        }
        break;
    case 5:
        if (enabled & PerfEventBRANCH)
        {
            ++stats[CounterId::BranchOperation];
        }
        if (enabled & PerfEventJAL)
        {
            ++stats[CounterId::JALOperation];
        }
        break;
    case 6:
        if (enabled & PerfEventBRANCH)
        {
            ++stats[CounterId::BranchOperation];
        }
        if (enabled & PerfEventJALR)
        {
            ++stats[CounterId::JALROperation];
        }
        break;
    default:
    {
        break;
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
    export constexpr CachePerformanceEstimate EstimateCachePerformance(std::size_t hit, std::size_t miss, std::size_t service_cycle, double hit_latency = 1.0) noexcept
    {
        const auto access_count{hit + miss};
        if (access_count == 0)
        {
            return {};
        }
        const auto hit_rate{static_cast<double>(hit) / static_cast<double>(access_count)};
        const auto miss_service_cycle{miss > 0 ? static_cast<double>(service_cycle) / static_cast<double>(miss) : 0.0};
        const auto miss_rate{static_cast<double>(miss) / static_cast<double>(access_count)};
        return {
            access_count,
            hit_rate,
            miss_service_cycle,
            hit_latency + miss_rate * miss_service_cycle};
    }
