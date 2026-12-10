export module npc.DicArchCounterStats;
import std;

export namespace npc
{
// 固定计数器集合：全部由 C++ 侧从 debug_commit/debug_instructions/
// debug_trap_valid 推导，不依赖 RTL 的 perf_* 端口，也不再有 JSON/生成表。
enum class CounterId : std::size_t
{
    ALU = 0,
    Load,
    Store,
    CSR,
    Branch,
    JAL,
    JALR,
    System,
    Trap,
    Count,
};
inline constexpr std::size_t CounterCount{static_cast<std::size_t>(CounterId::Count)};

export struct DicArchCounterStats
{
    std::array<std::uint64_t, CounterCount> Values{};

    constexpr std::uint64_t &operator[](CounterId Id) noexcept
    {
        return Values[static_cast<std::size_t>(Id)];
    }
    constexpr const std::uint64_t &operator[](CounterId Id) const noexcept
    {
        return Values[static_cast<std::size_t>(Id)];
    }
};

// 不含 Trap：Trap 是异常事件，不是退休指令。
export constexpr std::uint64_t ClassifiedInstructionCount(
    const DicArchCounterStats &stats) noexcept
{
    return stats[CounterId::ALU] +
           stats[CounterId::Load] +
           stats[CounterId::Store] +
           stats[CounterId::CSR] +
           stats[CounterId::Branch] +
           stats[CounterId::JAL] +
           stats[CounterId::JALR] +
           stats[CounterId::System];
}
}
