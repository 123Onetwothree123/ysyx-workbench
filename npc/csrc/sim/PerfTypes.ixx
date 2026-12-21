export module npc.PerfTypes;
import std;
namespace npc
{
    // 采样方式决定 PerfCounterAccumulator::Sample 如何处理该字段：
    // Signal 直接累加 sample 的返回值；EventClassified 由
    // RecordExecutionEvent 按 event_bit 归入 EXU 操作类别；InterruptLatency
    // 由 pending→trap 跟踪器在每拍结束时写回。
    export enum class CounterSampleKind : std::uint8_t
    {
        Signal,
        EventClassified,
        InterruptLatency,
    };
    // 文本输出的分组；None 表示该计数器只参与派生行，不单独成行。
    export enum class PrintGroup : std::uint8_t
    {
        ReportTitle,
        Overview,
        Ratio,
        IFU,
        EXU,
        IDU,
        ControlFlow,
        AXI,
        InstructionMix,
        CacheDetail,
        Interrupt,
        CSR,
        QueueBubble,
        LSUFSM,
        LSUState,
        ICache,
    };
    export constexpr std::string_view PrintGroupTitle(PrintGroup group) noexcept
    {
        switch (group)
        {
        case PrintGroup::ReportTitle:
            return "数字集成电路计算机体系结构性能计数器";
        case PrintGroup::Ratio:
            return "指令类别占比(分母为已分类EXU操作，不是推测取指数):";
        case PrintGroup::IFU:
            return "IFU状态观测(各项可重叠，不可相加):";
        case PrintGroup::EXU:
            return "EXU流水状态(各项可重叠):";
        case PrintGroup::IDU:
            return "IDU数据冒险阻塞分析:";
        case PrintGroup::ControlFlow:
            return "控制流:";
        case PrintGroup::AXI:
            return "AXI:";
        case PrintGroup::InstructionMix:
            return "指令细分:";
        case PrintGroup::CacheDetail:
            return "缓存细节:";
        case PrintGroup::Interrupt:
            return "中断:";
        case PrintGroup::QueueBubble:
            return "队列/气泡:";
        case PrintGroup::LSUFSM:
            return "LSU内存事务FSM占用(请求/响应/写缓冲等待，非端到端指令延迟):";
        case PrintGroup::LSUState:
            return "LSU状态占用分解(非纯AXI stall，B等待可后台重叠):";
        case PrintGroup::ICache:
            return "ICache 性能:";
        case PrintGroup::Overview:
        case PrintGroup::CSR:
            return {};
        }
        return {};
    }
    export constexpr std::string_view PrintGroupLabel(PrintGroup group) noexcept
    {
        return PrintGroupTitle(group);
    }
    // 与 RTL 的 PerfEventKind 编码保持一致。把事件归类集中在可测试函数中，
    // 避免 JAL/JALR 只增加子计数却漏掉 branch/jump 总数。
    export inline constexpr unsigned PerfEventALU = 1U << 0;
    export inline constexpr unsigned PerfEventMEM = 1U << 1;
    export inline constexpr unsigned PerfEventCSR = 1U << 2;
    export inline constexpr unsigned PerfEventBRANCH = 1U << 3;
    export inline constexpr unsigned PerfEventJAL = 1U << 4;
    export inline constexpr unsigned PerfEventJALR = 1U << 5;
    export inline constexpr unsigned PerfEventAll = PerfEventALU | PerfEventMEM | PerfEventCSR | PerfEventBRANCH | PerfEventJAL | PerfEventJALR;
}
