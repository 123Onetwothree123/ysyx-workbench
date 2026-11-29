module;

// 同步复位需要时钟沿；RTL 的 cpu_reset_chain 为 10 级，所有仿真入口
// 必须保持明显超过 10 拍。共享常量避免 DUT 与 GSIM harness 不一致。
//
// 不 import std：GSIM 侧用 clang 编译本模块，没有 std 模块。
#include <cstddef>

export module npc.ResetSequencer;

export namespace npc::sim
{
inline constexpr std::size_t ResetCycles = 20;
} // namespace npc::sim
