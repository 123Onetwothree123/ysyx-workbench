export module npc.PerfCounterDescriptors;
import std;
import npc.DicArchCounterStats;
import npc.PerfTables;
namespace npc
{
    // 指令类别占比使用与概览行不同的标签，仍由同一字段的 descriptor 派生。
    export constexpr std::string_view CounterShareLabel(CounterId Id) noexcept
    {
        if (Id == CounterId::ArithmeticOperation)
        {
            return "ALU指令占比";
        }
        if (Id == CounterId::MemoryAccessOperation)
        {
            return "访存指令占比";
        }
        if (Id == CounterId::ControlStatusRegisterOperation)
        {
            return "CSR指令占比";
        }
        if (Id == CounterId::BranchOperation)
        {
            return "分支/跳转指令占比";
        }
        return CounterDescriptorFor(Id).PrintLabel;
    }
    export struct DicArchCounterStatisticsReport
    {
        std::vector<std::string> lines;
    };
    export DicArchCounterStatisticsReport FormatDicArchCounterStatistics(const DicArchCounterStats &stats, std::size_t total_cycles, std::size_t retired_instructions);
}
