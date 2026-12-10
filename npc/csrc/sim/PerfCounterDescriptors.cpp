module;
module npc.PerfCounterDescriptors;
import std;
import npc.DicArchCounterStats;

namespace npc
{
namespace
{
std::string CounterLine(std::string_view label, std::uint64_t value)
{
    return std::format("  {}: {}", label, value);
}
}

DicArchCounterStatisticsReport FormatDicArchCounterStatistics(
    const DicArchCounterStats &stats,
    std::size_t total_cycles,
    std::size_t retired_instructions)
{
    DicArchCounterStatisticsReport report;
    const auto ipc{total_cycles > 0
                       ? static_cast<double>(retired_instructions) /
                             static_cast<double>(total_cycles)
                       : 0.0};

    report.lines.push_back("性能统计：");
    report.lines.push_back(std::format("  周期数: {}", total_cycles));
    report.lines.push_back(std::format("  退休指令: {}", retired_instructions));
    report.lines.push_back(std::format("  IPC: {:.3f}", ipc));
    report.lines.push_back(CounterLine("ALU指令", stats[CounterId::ALU]));
    report.lines.push_back(CounterLine("Load", stats[CounterId::Load]));
    report.lines.push_back(CounterLine("Store", stats[CounterId::Store]));
    report.lines.push_back(CounterLine("CSR指令", stats[CounterId::CSR]));
    report.lines.push_back(CounterLine("分支", stats[CounterId::Branch]));
    report.lines.push_back(CounterLine("JAL", stats[CounterId::JAL]));
    report.lines.push_back(CounterLine("JALR", stats[CounterId::JALR]));
    report.lines.push_back(CounterLine("系统", stats[CounterId::System]));
    report.lines.push_back(CounterLine("陷阱", stats[CounterId::Trap]));
    report.lines.push_back(std::format(
        "  指令分类合计: {}", ClassifiedInstructionCount(stats)));
    return report;
}
}
