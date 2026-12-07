module;

// 同步复位需要时钟沿；RTL 的 cpu_reset_chain 为 10 级。
#include <cstddef>

export module npc.ResetSequencer;

export namespace npc::sim
{
inline constexpr std::size_t ResetCycles = 20;
} // namespace npc::sim
