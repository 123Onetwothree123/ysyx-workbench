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

export enum class CounterCSVFormat : std::uint8_t
{
    Integer,
    Fixed2,
};

// CSV 派生列的种类。Counter 表示该列直接对应一个 CounterId，标签和格式
// 取自 CounterDescriptor；其余种类由 NPCSimResult 从统计量计算。
export enum class CSVColumnKind : std::uint8_t
{
    Counter,
    ConditionalBranch,
    ClassifiedEXUOperation,
    MemoryOperationEXUResidency,
    LoadStoreUnitReadAmortized,
    LoadStoreUnitWriteAmortized,
    InstructionCacheMissServiceCycle,
    InstructionCacheAMAT,
    DataCacheMissServiceCycle,
    DataCacheAMAT,
};

// 计数器是否进入文本/CSV。InternalOnly 表示已采样但不进入输出列；
// 新增计数器必须显式选择 TextAndCSV/TextOnly，否则文本与 CSV 的列
// 会与数据表不一致。
export enum class CounterReporting : std::uint8_t
{
    TextAndCSV,
    TextOnly,
    InternalOnly,
};

// 文本输出的分组；None 表示该计数器只参与派生行，不单独成行。
export enum class PrintGroup : std::uint8_t
{
    None,
    ReportTitle,
    Overview,
    Ratio,
    IFU,
    EXU,
    IDU,
    Trap,
    BranchPrediction,
    MMUTLB,
    FPU,
    AXI,
    InstructionMix,
    CacheDetail,
    Interrupt,
    WriteBuffer,
    CSRMDU,
    QueueBubble,
    LSUFSM,
    LSUState,
    ICache,
    DCache,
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
    case PrintGroup::BranchPrediction:
        return "分支预测:";
    case PrintGroup::MMUTLB:
        return "MMU/TLB:";
    case PrintGroup::FPU:
        return "FPU:";
    case PrintGroup::AXI:
        return "AXI:";
    case PrintGroup::InstructionMix:
        return "指令细分:";
    case PrintGroup::CacheDetail:
        return "缓存细节:";
    case PrintGroup::Interrupt:
        return "中断:";
    case PrintGroup::WriteBuffer:
        return "写缓冲:";
    case PrintGroup::QueueBubble:
        return "队列/气泡:";
    case PrintGroup::LSUFSM:
        return "LSU内存事务FSM占用(请求/响应/写缓冲等待，非端到端指令延迟):";
    case PrintGroup::LSUState:
        return "LSU状态占用分解(非纯AXI stall，B等待可后台重叠):";
    case PrintGroup::ICache:
        return "ICache 性能:";
    case PrintGroup::DCache:
        return "DCache 性能:";
    case PrintGroup::None:
    case PrintGroup::Overview:
    case PrintGroup::Trap:
    case PrintGroup::CSRMDU:
        return {};
    }
    return {};
}

export constexpr std::string_view PrintGroupLabel(PrintGroup group) noexcept
{
    return PrintGroupTitle(group);
}

// 与 RTL 的 PerfEventKind 编码保持一致。把事件归类集中在可测试函数中，
// 避免 JAL/JALR 只增加子计数却漏掉 branch/jump 总数。enabled 位掩码让
// 单计数器开关关闭的类型不再参与分类统计（默认全开保持原语义）。
export inline constexpr unsigned PerfEventALU = 1U << 0;
export inline constexpr unsigned PerfEventMEM = 1U << 1;
export inline constexpr unsigned PerfEventCSR = 1U << 2;
export inline constexpr unsigned PerfEventBRANCH = 1U << 3;
export inline constexpr unsigned PerfEventJAL = 1U << 4;
export inline constexpr unsigned PerfEventJALR = 1U << 5;
export inline constexpr unsigned PerfEventAll =
    PerfEventALU | PerfEventMEM | PerfEventCSR | PerfEventBRANCH | PerfEventJAL |
    PerfEventJALR;
}
