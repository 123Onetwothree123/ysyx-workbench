export module npc.PerfCounterDescriptors;
import std;
import npc.DicArchCounterStats;

export namespace npc
{
export struct DicArchCounterStatisticsReport
{
    std::vector<std::string> lines;
};

export DicArchCounterStatisticsReport FormatDicArchCounterStatistics(
    const DicArchCounterStats &stats,
    std::size_t total_cycles,
    std::size_t retired_instructions);
}
