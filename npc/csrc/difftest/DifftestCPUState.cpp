module;
#include <cstdint>
#include <stdexcept>
#include <type_traits>
module npc.difftest.DifftestCPUState;
import npc.NPCConfig;
static_assert(std::is_standard_layout_v<DifftestCPUState>);
static_assert(sizeof(DifftestCPUState) == (npc::GprCount + 1) * sizeof(npc::XWord));
npc::XWord DifftestCPUState::GetGPR(std::size_t Index) const
{
    if (Index >= gpr.size())
    {
        throw std::out_of_range{"DifftestCPUState::GetGPR: 索引超出范围"};
    }
    return gpr[Index];
}
void DifftestCPUState::SetGPR(std::size_t Index, npc::XWord Value)
{
    if (Index >= gpr.size())
    {
        throw std::out_of_range{"DifftestCPUState::SetGPR: 索引超出范围"};
    }
    gpr[Index] = Value;
}
// 一个月前本来打算直接列表的，但是发现跑起来的时候就出现了大量的测试点
npc::XWord DifftestCPUState::GetPC() const
{
    return pc;
}
// 同上
void DifftestCPUState::SetPC(npc::XWord Value)
{
    pc = Value;
}
DifftestCPUState DifftestCPUState::ReadDUTState(DUT &dut)
{
    auto State{DifftestCPUState{}};
    for (std::size_t Index{0}; Index < State.gpr.size(); ++Index)
    {
        auto result{dut.ReadCachedGPR(static_cast<std::uint32_t>(Index))};
        State.gpr[Index] = result.value();
    }
    State.pc = dut.ReadCachedPC();
    return State;
}
bool DifftestCPUState::CheckRegs(const DifftestCPUState &DUT) const
{
    // 这里只做判定，不打印。失败时由 difftest_detail.cpp 汇总完整报告，
    // 避免“只报第一个差异”与完整报告重复刷屏。
    for (std::size_t Index{0}; Index < gpr.size(); ++Index)
    {
        if (gpr[Index] != DUT.gpr[Index])
        {
            return false;
        }
    }
    return pc == DUT.pc;
}
int DifftestCPUState::GetDirectionToDUT()
{
    return Direction::DIFFTEST_TO_DUT;
}
int DifftestCPUState::GetDirectionToRef()
{
    return Direction::DIFFTEST_TO_REF;
}
