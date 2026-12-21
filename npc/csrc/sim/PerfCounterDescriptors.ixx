export module npc.PerfCounterDescriptors;
import std;
export import npc.DicArchCounterStats;
// 兼容层：历史上消费者从本模块取得 CounterId、descriptor、打印分组
// 和 PerfSignals。数据与生成表已迁移到 npc.PerfTables / npc.PerfTypes，
// 这里只保留旧入口和依赖统计结果的文本格式化 API。
export import npc.PerfTables;
export import npc.PerfTypes;
namespace npc
{
    // 指令类别占比使用与概览行不同的标签，仍由同一字段的 descriptor 派生。
    export constexpr bool CounterHasShareLine(CounterId Id) noexcept
    {
        return Id == CounterId::ArithmeticOperation ||
               Id == CounterId::MemoryAccessOperation ||
               Id == CounterId::ControlStatusRegisterOperation ||
               Id == CounterId::BranchOperation;
    }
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
        // 实际写入文本行的字段次数；格式器在返回前拒绝重复输出，测试用该数组
        // 检查“新增计数器漏打印”。派生求和等只读访问不计入。
        std::array<unsigned, CounterDescriptorCount> printed{};
    };
    export DicArchCounterStatisticsReport FormatDicArchCounterStatistics(const DicArchCounterStats &stats, std::size_t total_cycles, std::size_t retired_instructions);
}
