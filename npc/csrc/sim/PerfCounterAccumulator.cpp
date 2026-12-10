module;
module npc.PerfCounterAccumulator;
import std;
import npc.DicArchCounterStats;

namespace npc
{
void PerfCounterAccumulator::Reset()
{
    stats_ = {};
}
void PerfCounterAccumulator::OnRetire(
    std::uint32_t instruction, bool commit, bool trap)
{
    if (trap)
    {
        ++stats_[CounterId::Trap];
    }
    if (!commit)
    {
        return;
    }

    switch (instruction & 0x7FU)
    {
    case 0x03: // LOAD
        ++stats_[CounterId::Load];
        break;
    case 0x23: // STORE
        ++stats_[CounterId::Store];
        break;
    case 0x2F: // AMO (RV32E 不支持，保留分类)
        ++stats_[CounterId::Store];
        break;
    case 0x63: // BRANCH
        ++stats_[CounterId::Branch];
        break;
    case 0x6F: // JAL
        ++stats_[CounterId::JAL];
        break;
    case 0x67: // JALR
        ++stats_[CounterId::JALR];
        break;
    case 0x73: // SYSTEM / CSR
        if (((instruction >> 12) & 0x7U) == 0U)
        {
            ++stats_[CounterId::System];
        }
        else
        {
            ++stats_[CounterId::CSR];
        }
        break;
    case 0x0F: // FENCE
        ++stats_[CounterId::System];
        break;
    default: // LUI/AUIPC/OP-IMM/OP/...
        ++stats_[CounterId::ALU];
        break;
    }
}
const DicArchCounterStats &PerfCounterAccumulator::Stats() const noexcept
{
    return stats_;
}
DicArchCounterStats &PerfCounterAccumulator::Stats() noexcept
{
    return stats_;
}
}
