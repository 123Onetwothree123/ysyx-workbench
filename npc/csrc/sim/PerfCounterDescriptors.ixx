module;
export module npc.PerfCounterDescriptors;
import std;
import npc.NPCConfig;
import npc.DicArchCounterStats;

namespace npc
{
// pre-edge 字段须在上升沿前采样，其余沿后读。成员声明和 DUT 端口赋值都由
// csrc/sim/PerfSignalList.def 同时展开；Phase 列决定采样时机。
export struct PerfSignals
{
#define NPC_PERF_SIGNAL(Phase, Type, Name, Port) Type Name{};
#define NPC_PERF_SIGNAL_SPECIAL(Phase, Type, Name, Expression) Type Name{};
#include "PerfSignalList.def"
#undef NPC_PERF_SIGNAL_SPECIAL
#undef NPC_PERF_SIGNAL
};

namespace detail
{
template <bool PerfSignals::*Member>
std::size_t Bit(const PerfSignals &signals) noexcept
{
    return signals.*Member ? 1U : 0U;
}
template <unsigned PerfSignals::*Member>
std::size_t Count(const PerfSignals &signals) noexcept
{
    return signals.*Member;
}
std::size_t MduMul(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 0U ? 1U : 0U;
}
std::size_t MduMulh(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 1U ? 1U : 0U;
}
std::size_t MduMulhsu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 2U ? 1U : 0U;
}
std::size_t MduMulhu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 3U ? 1U : 0U;
}
std::size_t MduDiv(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 4U ? 1U : 0U;
}
std::size_t MduDivu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 5U ? 1U : 0U;
}
std::size_t MduRem(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 6U ? 1U : 0U;
}
std::size_t MduRemu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 7U ? 1U : 0U;
}
// 类型活跃周期再排除 MDU 在途周期。
bool ClassifyExu(const PerfSignals &s) noexcept
{
    return s.execution_active &&
           (!PerfDicArchCounterMduActive || !s.mdu_active);
}
std::size_t AluActive(const PerfSignals &s) noexcept
{
    return ClassifyExu(s) && s.alu_op ? 1U : 0U;
}
std::size_t MemActive(const PerfSignals &s) noexcept
{
    return ClassifyExu(s) && s.mem_op ? 1U : 0U;
}
std::size_t CSRActive(const PerfSignals &s) noexcept
{
    return ClassifyExu(s) && s.csr_op ? 1U : 0U;
}
std::size_t BranchActive(const PerfSignals &s) noexcept
{
    return ClassifyExu(s) && s.branch_op ? 1U : 0U;
}
std::size_t DivIterations(const PerfSignals &s) noexcept
{
    return s.div_done ? s.div_iterations : 0U;
}
std::size_t DivEarlyOut(const PerfSignals &s) noexcept
{
    return s.div_done && s.div_early_out ? 1U : 0U;
}
}
// descriptor 表直接引用这些采样函数；它们不导出，只作为模块内实现细节。
using detail::AluActive;
using detail::Bit;
using detail::BranchActive;
using detail::Count;
using detail::CSRActive;
using detail::DivEarlyOut;
using detail::DivIterations;
using detail::MduDiv;
using detail::MduDivu;
using detail::MduMul;
using detail::MduMulh;
using detail::MduMulhsu;
using detail::MduMulhu;
using detail::MduRem;
using detail::MduRemu;
using detail::MemActive;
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

// CSV 列顺序表的元素。只有 Counter 种类使用 Id；派生列的 Label 在此声明。
export struct CSVColumnDescriptor
{
    CSVColumnKind Kind;
    CounterId Id;
    std::string_view Label;
};

// 计数器是否进入文本/CSV。InternalOnly 表示已采样但不进入输出列；
// 新增计数器必须显式选择 TextAndCSV/TextOnly，否则 perf-stats-test
// 的一致性检查会失败。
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

// 单一事实表的行定义在 csrc/sim/PerfCounterList.def；本文件只定义
// descriptor 结构和展开结果的消费者。PerfCounterAccumulator、NPCTrap 文本
// 和 NPCSimResult CSV 都消费这张表。文本路由由 perf-stats-test 的打印次数
// 检查覆盖；CSV 路由和顺序由下面的 consteval 检查在编译期覆盖。
export struct CounterDescriptor
{
    bool Enabled;
    CounterSampleKind SampleKind;
    CounterId Id;
    std::size_t (*Sample)(const PerfSignals &);
    unsigned EventBit;
    CounterReporting Reporting;
    std::string_view Name;
    PrintGroup Group;
    std::string_view PrintLabel;
    std::string_view CSVLabel;
    CounterCSVFormat CSVFormat;
};

#define NPC_COUNTER(Id_, Name_, Enabled_, Sample_, Group_, PrintLabel_, \
                    CSVLabel_)                                             \
    {.Enabled = (Enabled_),                                                \
     .SampleKind = CounterSampleKind::Signal,                             \
     .Id = CounterId::Id_,                                                \
     .Sample = (Sample_),                                                  \
     .EventBit = 0U,                                                       \
     .Reporting = CounterReporting::TextAndCSV,                            \
     .Name = #Name_,                                                       \
     .Group = (Group_),                                                    \
     .PrintLabel = (PrintLabel_),                                          \
     .CSVLabel = (CSVLabel_),                                              \
     .CSVFormat = CounterCSVFormat::Integer},
#define NPC_EVENT_COUNTER(Id_, Name_, Enabled_, EventBit_, Group_,          \
                          PrintLabel_, CSVLabel_)                           \
    {.Enabled = (Enabled_),                                                \
     .SampleKind = CounterSampleKind::EventClassified,                     \
     .Id = CounterId::Id_,                                                \
     .Sample = nullptr,                                                    \
     .EventBit = (EventBit_),                                              \
     .Reporting = CounterReporting::TextAndCSV,                            \
     .Name = #Name_,                                                       \
     .Group = (Group_),                                                    \
     .PrintLabel = (PrintLabel_),                                          \
     .CSVLabel = (CSVLabel_),                                              \
     .CSVFormat = CounterCSVFormat::Integer},
#define NPC_LATENCY_COUNTER(Id_, Name_, Enabled_, Group_, PrintLabel_,       \
                            CSVLabel_)                                     \
    {.Enabled = (Enabled_),                                                \
     .SampleKind = CounterSampleKind::InterruptLatency,                    \
     .Id = CounterId::Id_,                                                \
     .Sample = nullptr,                                                    \
     .EventBit = 0U,                                                       \
     .Reporting = CounterReporting::TextAndCSV,                            \
     .Name = #Name_,                                                       \
     .Group = (Group_),                                                    \
     .PrintLabel = (PrintLabel_),                                          \
     .CSVLabel = (CSVLabel_),                                              \
     .CSVFormat = CounterCSVFormat::Integer},
#define NPC_TEXT_COUNTER(Id_, Name_, Enabled_, Sample_, Group_, PrintLabel_, \
                         CSVLabel_)                                        \
    {.Enabled = (Enabled_),                                                \
     .SampleKind = CounterSampleKind::Signal,                             \
     .Id = CounterId::Id_,                                                \
     .Sample = (Sample_),                                                  \
     .EventBit = 0U,                                                       \
     .Reporting = CounterReporting::TextOnly,                              \
     .Name = #Name_,                                                       \
     .Group = (Group_),                                                    \
     .PrintLabel = (PrintLabel_),                                          \
     .CSVLabel = (CSVLabel_),                                              \
     .CSVFormat = CounterCSVFormat::Integer},
#define NPC_INTERNAL_COUNTER(Id_, Name_, Enabled_, Sample_, Group_,          \
                             PrintLabel_, CSVLabel_)                       \
    {.Enabled = (Enabled_),                                                \
     .SampleKind = CounterSampleKind::Signal,                             \
     .Id = CounterId::Id_,                                                \
     .Sample = (Sample_),                                                  \
     .EventBit = 0U,                                                       \
     .Reporting = CounterReporting::InternalOnly,                          \
     .Name = #Name_,                                                       \
     .Group = (Group_),                                                    \
     .PrintLabel = (PrintLabel_),                                          \
     .CSVLabel = (CSVLabel_),                                              \
     .CSVFormat = CounterCSVFormat::Integer},

// 字段、Kconfig 开关、采样函数、文本标签、CSV 标签/格式、报告路由全部来自
// 同一份 PerfCounterList.def；数组顺序与 CounterId 顺序严格一致。
export inline constexpr CounterDescriptor CounterDescriptors[]{
#define NPC_CSV_COUNTER(...)
#define NPC_CSV_DERIVED(...)
#include "PerfCounterList.def"
#undef NPC_CSV_DERIVED
#undef NPC_CSV_COUNTER
};

#undef NPC_INTERNAL_COUNTER
#undef NPC_TEXT_COUNTER
#undef NPC_LATENCY_COUNTER
#undef NPC_EVENT_COUNTER
#undef NPC_COUNTER

export inline constexpr std::size_t CounterDescriptorCount{
    std::size(CounterDescriptors)};

static_assert(CounterDescriptorCount == CounterCount,
              "descriptor table and CounterId must come from the same list");

consteval bool DescriptorIdsMatchIndex() noexcept
{
    for (std::size_t index{0}; index < CounterDescriptorCount; ++index)
    {
        if (CounterDescriptors[index].Id != static_cast<CounterId>(index))
            return false;
    }
    return true;
}

static_assert(DescriptorIdsMatchIndex(),
              "descriptor order must match CounterId array order");

export constexpr const CounterDescriptor &CounterDescriptorFor(
    CounterId Id) noexcept
{
    return CounterDescriptors[static_cast<std::size_t>(Id)];
}

// CSV 表头与数据列的唯一顺序表定义在 PerfCounterList.def 末尾。计数器列
// 只写 CounterId，列名和格式取对应 descriptor；派生列在此声明标签，值由
// NPCSimResult 计算。NPCSimResult 不再维护第二份计数器列清单。
export inline constexpr CSVColumnDescriptor CSVColumnDescriptors[]{
#define NPC_COUNTER(...)
#define NPC_EVENT_COUNTER(...)
#define NPC_LATENCY_COUNTER(...)
#define NPC_TEXT_COUNTER(...)
#define NPC_INTERNAL_COUNTER(...)
#define NPC_CSV_COUNTER(Id_)                                                 \
    {.Kind = CSVColumnKind::Counter, .Id = CounterId::Id_, .Label = {}},
#define NPC_CSV_DERIVED(Kind_, Label_)                                       \
    {.Kind = CSVColumnKind::Kind_,                                           \
     .Id = CounterId::Count,                                                 \
     .Label = (Label_)},
#include "PerfCounterList.def"
#undef NPC_CSV_DERIVED
#undef NPC_CSV_COUNTER
#undef NPC_INTERNAL_COUNTER
#undef NPC_TEXT_COUNTER
#undef NPC_LATENCY_COUNTER
#undef NPC_EVENT_COUNTER
#undef NPC_COUNTER
};

export inline constexpr std::size_t CSVColumnCount{
    std::size(CSVColumnDescriptors)};

consteval bool CSVColumnsMatchDescriptorReporting() noexcept
{
    for (std::size_t index{0}; index < CounterDescriptorCount; ++index)
    {
        const auto &descriptor{CounterDescriptors[index]};
        std::size_t occurrences{0};
        for (const auto &column : CSVColumnDescriptors)
        {
            if (column.Kind == CSVColumnKind::Counter &&
                column.Id == descriptor.Id)
            {
                ++occurrences;
            }
        }
        const bool expected{
            descriptor.Reporting == CounterReporting::TextAndCSV};
        if (expected ? occurrences != 1 : occurrences != 0)
            return false;
    }
    for (std::size_t index{0}; index < CSVColumnCount; ++index)
    {
        const auto &column{CSVColumnDescriptors[index]};
        if (column.Kind == CSVColumnKind::Counter)
        {
            if (!column.Label.empty() ||
                CounterDescriptorFor(column.Id).Reporting !=
                    CounterReporting::TextAndCSV ||
                CounterDescriptorFor(column.Id).CSVLabel.empty())
            {
                return false;
            }
            continue;
        }
        if (column.Id != CounterId::Count || column.Label.empty())
            return false;
        for (std::size_t other{0}; other < index; ++other)
        {
            if (CSVColumnDescriptors[other].Kind == column.Kind)
                return false;
        }
    }
    return true;
}

static_assert(CSVColumnsMatchDescriptorReporting(),
              "CSV column table must cover every TextAndCSV descriptor "
              "exactly once and only TextAndCSV descriptors");

// 指令类别占比使用与概览行不同的标签（例如 MDU 概览行叫“MDU完成”，
// 占比行叫“MDU指令占比”），仍由同一字段的 descriptor 派生。
export constexpr bool CounterHasShareLine(CounterId Id) noexcept
{
    return Id == CounterId::ArithmeticOperation ||
           Id == CounterId::MDUComplete ||
           Id == CounterId::MemoryAccessOperation ||
           Id == CounterId::ControlStatusRegisterOperation ||
           Id == CounterId::BranchOperation;
}

export constexpr std::string_view CounterShareLabel(CounterId Id) noexcept
{
    if (Id == CounterId::ArithmeticOperation)
        return "ALU指令占比";
    if (Id == CounterId::MDUComplete)
        return "MDU指令占比";
    if (Id == CounterId::MemoryAccessOperation)
        return "访存指令占比";
    if (Id == CounterId::ControlStatusRegisterOperation)
        return "CSR指令占比";
    if (Id == CounterId::BranchOperation)
        return "分支/跳转指令占比";
    return CounterDescriptorFor(Id).PrintLabel;
}

export struct DicArchCounterStatisticsReport
{
    std::vector<std::string> lines;
    // 实际写入文本行的字段次数；格式器在返回前拒绝重复输出，测试用该数组
    // 检查“新增计数器漏打印”。派生求和等只读访问不计入。
    std::array<unsigned, CounterDescriptorCount> printed{};
};

export DicArchCounterStatisticsReport FormatDicArchCounterStatistics(
    const DicArchCounterStats &stats,
    std::size_t total_cycles,
    std::size_t retired_instructions);
}
