module;
module npc.PerfCounterDescriptors;
import std;
import npc.NPCConfig;
import npc.DicArchCounterStats;

namespace npc
{
namespace
{
struct Builder
{
    const DicArchCounterStats &stats;
    DicArchCounterStatisticsReport report;

    [[nodiscard]] std::size_t Value(CounterId Id)
    {
        ++report.printed[static_cast<std::size_t>(Id)];
        return stats[Id];
    }

    [[nodiscard]] static std::string_view Label(CounterId Id)
    {
        return CounterDescriptorFor(Id).PrintLabel;
    }

    void Line(std::string line) { report.lines.push_back(std::move(line)); }
    void Blank() { report.lines.emplace_back(); }

    void Group(PrintGroup group)
    {
        const auto title{PrintGroupTitle(group)};
        if (!title.empty())
            report.lines.emplace_back(title);
    }

    // 单字段或多字段共用一行，字段值以 " / " 分隔。多字段行沿用基线的
    // 合并标签（例如 "BTB命中/缺失"），单字段行使用 descriptor 的标签。
    template <typename... Members>
    void Counters(std::string_view LineLabel, Members... MemberList)
    {
        std::string line{LineLabel};
        line += ": ";
        bool first{true};
        const auto append = [&](std::size_t value) {
            if (!first)
                line += " / ";
            first = false;
            line += std::to_string(value);
        };
        (append(Value(MemberList)), ...);
        Line(std::move(line));
    }

    void CycleShare(
        std::string_view LineLabel,
        CounterId Id,
        std::size_t TotalCycles)
    {
        const auto value{Value(Id)};
        Line(std::format(
            "{}: {} 周期, 占比 {:.1f}%",
            LineLabel,
            value,
            100.0 * static_cast<double>(value) /
                static_cast<double>(TotalCycles)));
    }

    void CycleShareOfTotal(
        std::string_view LineLabel,
        CounterId Id,
        std::size_t TotalCycles)
    {
        const auto value{Value(Id)};
        Line(std::format(
            "{}: {} 周期, 占总周期 {:.1f}%",
            LineLabel,
            value,
            100.0 * static_cast<double>(value) /
                static_cast<double>(TotalCycles)));
    }

    void PercentOf(
        std::string_view LineLabel,
        CounterId Id,
        double denominator)
    {
        Line(std::format(
            "{}: {:.1f}%",
            LineLabel,
            100.0 * static_cast<double>(Value(Id)) / denominator));
    }
};
}

DicArchCounterStatisticsReport FormatDicArchCounterStatistics(
    const DicArchCounterStats &stats,
    std::size_t TotalCycles,
    std::size_t RetiredInstructions)
{
    Builder b{stats, {}};
    b.Group(PrintGroup::ReportTitle);
    b.Line(std::format("退休指令: {}", RetiredInstructions));
    b.Counters(b.Label(CounterId::InstructionFetch), CounterId::InstructionFetch);
    b.Counters(b.Label(CounterId::ExecutionComplete), CounterId::ExecutionComplete);
    b.Counters(b.Label(CounterId::LoadData), CounterId::LoadData);
    b.Counters(b.Label(CounterId::StoreData), CounterId::StoreData);
    b.Counters(b.Label(CounterId::ArithmeticOperation),
               CounterId::ArithmeticOperation);
    if constexpr (npc::HasM)
    {
        b.Counters(b.Label(CounterId::MDURequest), CounterId::MDURequest);
        b.Counters(b.Label(CounterId::MDUComplete), CounterId::MDUComplete);
        b.Counters(b.Label(CounterId::MDUMul), CounterId::MDUMul);
        b.Counters(b.Label(CounterId::MDUMulH), CounterId::MDUMulH);
        b.Counters(b.Label(CounterId::MDUMulHSU), CounterId::MDUMulHSU);
        b.Counters(b.Label(CounterId::MDUMulHU), CounterId::MDUMulHU);
        b.Counters(b.Label(CounterId::MDUDiv), CounterId::MDUDiv);
        b.Counters(b.Label(CounterId::MDUDivU), CounterId::MDUDivU);
        b.Counters(b.Label(CounterId::MDURem), CounterId::MDURem);
        b.Counters(b.Label(CounterId::MDURemU), CounterId::MDURemU);
    }
    b.Counters(b.Label(CounterId::MemoryAccessOperation),
               CounterId::MemoryAccessOperation);
    b.Counters(b.Label(CounterId::ControlStatusRegisterOperation),
               CounterId::ControlStatusRegisterOperation);
    b.Counters(b.Label(CounterId::BranchOperation), CounterId::BranchOperation);
    b.Counters(b.Label(CounterId::JALOperation), CounterId::JALOperation);
    b.Counters(b.Label(CounterId::JALROperation), CounterId::JALROperation);
    b.Line(std::format("  其中 条件分支: {}", ConditionalBranchCount(stats)));
    const auto ClassifiedInstructions{ClassifiedInstructionCount(stats)};
    b.Line(std::format("已分类EXU操作合计: {}", ClassifiedInstructions));
    b.Line("  注: 该口径不含halt/fence/异常等未分类操作，不应与推测IFU取指强求相等");
    if constexpr (npc::HasM)
    {
        if (stats[CounterId::MDUComplete] > 0)
        {
            b.Line(std::format(
                "{}: {} 周期, 每次完成摊销 {:.2f} 周期",
                b.Label(CounterId::MDUActiveCycle),
                b.Value(CounterId::MDUActiveCycle),
                static_cast<double>(stats[CounterId::MDUActiveCycle]) /
                    static_cast<double>(stats[CounterId::MDUComplete])));
            b.Line(std::format(
                "{}: {} 周期, 每次完成摊销 {:.2f} 周期",
                b.Label(CounterId::MDUWaitCycle),
                b.Value(CounterId::MDUWaitCycle),
                static_cast<double>(stats[CounterId::MDUWaitCycle]) /
                    static_cast<double>(stats[CounterId::MDUComplete])));
            b.Line("  注: 以上是队列占用/吞吐指标，流水化MDU下不等于单条指令延迟");
        }
    }
    // 求和只读取统计值，不作为文本行输出，避免污染 printed 计数。
    const auto LoadStoreSum{
        stats[CounterId::LoadData] + stats[CounterId::StoreData]};
    b.Line(std::format("LSU完成操作合计: {}", LoadStoreSum));
    b.Blank();
    b.Group(PrintGroup::Ratio);
    if (ClassifiedInstructions > 0)
    {
        const auto total{static_cast<double>(ClassifiedInstructions)};
        b.PercentOf(CounterShareLabel(CounterId::ArithmeticOperation),
                    CounterId::ArithmeticOperation, total);
        if constexpr (npc::HasM)
        {
            b.PercentOf(CounterShareLabel(CounterId::MDUComplete), CounterId::MDUComplete,
                        total);
        }
        b.PercentOf(CounterShareLabel(CounterId::MemoryAccessOperation),
                    CounterId::MemoryAccessOperation, total);
        if (stats[CounterId::MemoryAccessOperation] > 0)
        {
            const auto active{b.Value(CounterId::MemoryAccessOperationActiveCycle)};
            b.Line(std::format(
                "访存类指令在EXU输入端驻留摊销: {:.2f} 周期/操作",
                static_cast<double>(active) /
                    static_cast<double>(stats[CounterId::MemoryAccessOperation])));
        }
        b.PercentOf(CounterShareLabel(CounterId::ControlStatusRegisterOperation),
                    CounterId::ControlStatusRegisterOperation, total);
        b.PercentOf(CounterShareLabel(CounterId::BranchOperation),
                    CounterId::BranchOperation, total);
    }
    b.Blank();
    b.Group(PrintGroup::IFU);
    if (TotalCycles > 0)
    {
        b.CycleShare(b.Label(CounterId::InstructionFetchStallPipeline),
                     CounterId::InstructionFetchStallPipeline, TotalCycles);
        b.CycleShare(b.Label(CounterId::InstructionFetchStallAXI),
                     CounterId::InstructionFetchStallAXI, TotalCycles);
        b.CycleShare(b.Label(CounterId::InstructionFetchStallAR),
                     CounterId::InstructionFetchStallAR, TotalCycles);
        b.CycleShare(b.Label(CounterId::InstructionFetchStallR),
                     CounterId::InstructionFetchStallR, TotalCycles);
        b.Line(std::format(
            "{}: {} 次", b.Label(CounterId::InstructionFetchStallRedirect),
            b.Value(CounterId::InstructionFetchStallRedirect)));
        b.CycleShare(b.Label(CounterId::InstructionFetchStallIdle),
                     CounterId::InstructionFetchStallIdle, TotalCycles);
    }
    b.Blank();
    b.Group(PrintGroup::EXU);
    if (TotalCycles > 0)
    {
        b.CycleShare(b.Label(CounterId::EXUStallLSU), CounterId::EXUStallLSU,
                     TotalCycles);
        b.CycleShare(b.Label(CounterId::EXUIdleNoInput),
                     CounterId::EXUIdleNoInput, TotalCycles);
        b.CycleShare(b.Label(CounterId::MemWaitSlot), CounterId::MemWaitSlot,
                     TotalCycles);
    }
    b.Blank();
    b.Group(PrintGroup::IDU);
    if (TotalCycles > 0)
    {
        b.CycleShare(b.Label(CounterId::IDUStallRaw), CounterId::IDUStallRaw,
                     TotalCycles);
        b.CycleShare(b.Label(CounterId::IDUStallRawLoadUse),
                     CounterId::IDUStallRawLoadUse, TotalCycles);
        b.CycleShare(b.Label(CounterId::IDUStallRawALU),
                     CounterId::IDUStallRawALU, TotalCycles);
    }
    b.Blank();
    b.Group(PrintGroup::Trap);
    b.Line(std::format(
        "{}: {} 次", b.Label(CounterId::TrapCount), b.Value(CounterId::TrapCount)));
    b.Blank();
    b.Group(PrintGroup::BranchPrediction);
    b.Counters("  BTB命中/缺失", CounterId::BTBHit, CounterId::BTBMiss);
    b.Counters(b.Label(CounterId::JALBTBHit), CounterId::JALBTBHit);
    b.Counters(b.Label(CounterId::RASHit), CounterId::RASHit);
    b.Counters(b.Label(CounterId::BranchMispredict), CounterId::BranchMispredict);
    b.Counters(
        "  条件分支 taken/not-taken", CounterId::BranchTaken,
        CounterId::BranchNotTaken);
    b.Counters(b.Label(CounterId::RASMiss), CounterId::RASMiss);
    b.Counters(
        "  重定向 branch/fence.i/trap/mret", CounterId::RedirectBranch,
        CounterId::RedirectFenceI, CounterId::RedirectTrap,
        CounterId::RedirectMRET);
    b.Blank();
    b.Group(PrintGroup::MMUTLB);
    b.Counters("  ITLB命中/缺失", CounterId::ITLBHit, CounterId::ITLBMiss);
    b.Counters("  DTLB命中/缺失", CounterId::DTLBHit, CounterId::DTLBMiss);
    b.Counters("  TLB回填/冲刷", CounterId::TLBRefill, CounterId::TLBFlush);
    b.Counters(
        "  PTW walk/活跃周期/page fault", CounterId::PTWWalk,
        CounterId::PTWWalkCycle, CounterId::PageFault);
    b.Counters(
        "  超级页/ASID命中", CounterId::TLBSuperPageHit,
        CounterId::TLBASIDHit);
    b.Blank();
    b.Group(PrintGroup::FPU);
    b.Counters("  请求/完成", CounterId::FPURequest, CounterId::FPUDone);
    b.Counters(
        "  忙碌/等待周期", CounterId::FPUActiveCycle, CounterId::FPUStallCycle);
    b.Counters(
        "  DIV/SQRT、FMA、fflags异常", CounterId::FPUDivSqrt, CounterId::FPUFMA,
        CounterId::FPUException);
    b.Blank();
    b.Group(PrintGroup::AXI);
    b.Counters(
        "  AR/AW/R/W/B", CounterId::AXIReadAddress, CounterId::AXIWriteAddress, CounterId::AXIReadData,
        CounterId::AXIWriteData, CounterId::AXIWriteResponse);
    b.Counters(
        "  stall/error", CounterId::AXIStallCycle, CounterId::AXIError);
    b.Blank();
    b.Group(PrintGroup::InstructionMix);
    b.Counters(
        "  load/store/AMO", CounterId::LoadOperation, CounterId::StoreOperation,
        CounterId::AMOInstruction);
    b.Counters(
        "  fence/RVC/system", CounterId::FenceOperation, CounterId::RVCInstruction,
        CounterId::SystemOperation);
    b.Counters(b.Label(CounterId::IllegalInstruction), CounterId::IllegalInstruction);
    b.Counters(b.Label(CounterId::FlushCycle), CounterId::FlushCycle);
    b.Counters(b.Label(CounterId::WFIInstruction), CounterId::WFIInstruction);
    b.Blank();
    b.Group(PrintGroup::CacheDetail);
    b.Counters(
        "  ICache/DCache实际回填", CounterId::ICacheRefill,
        CounterId::DCacheRefill);
    b.Counters(b.Label(CounterId::UncachedAccess), CounterId::UncachedAccess);
    b.Counters(
        "  ICache/DCache行填充", CounterId::ICacheLineFill,
        CounterId::DCacheLineFill);
    b.Counters(b.Label(CounterId::DCacheWriteback), CounterId::DCacheWriteback);
    b.Blank();
    b.Group(PrintGroup::Interrupt);
    b.Counters("  timer/external", CounterId::TimerIRQ, CounterId::ExternalIRQ);
    b.Counters(b.Label(CounterId::InterruptTaken), CounterId::InterruptTaken);
    b.Counters("  PLIC claim/complete", CounterId::PLICClaim, CounterId::PLICComplete);
    b.Counters(
        b.Label(CounterId::InterruptPendingCycle),
        CounterId::InterruptPendingCycle);
    if (stats[CounterId::InterruptLatencyCount] > 0)
    {
        b.Line(std::format(
            "  平均/最大 pending→trap 延迟: {:.2f} / {} 周期 ({} 次)",
            static_cast<double>(b.Value(CounterId::InterruptLatencyCycle)) /
                static_cast<double>(stats[CounterId::InterruptLatencyCount]),
            b.Value(CounterId::InterruptLatencyMax),
            b.Value(CounterId::InterruptLatencyCount)));
    }
    b.Blank();
    b.Group(PrintGroup::WriteBuffer);
    b.Counters("  无空位/排空", CounterId::WriteBufferFull, CounterId::WriteBufferDrain);
    if (TotalCycles > 0)
    {
        b.Line(std::format(
            "  平均占用: {:.2f} 项",
            static_cast<double>(b.Value(CounterId::WriteBufferOccupancyCycle)) /
                static_cast<double>(TotalCycles)));
    }
    b.Blank();
    b.Group(PrintGroup::CSRMDU);
    b.Counters("CSR 读写", CounterId::CSRRead, CounterId::CSRWrite);
    b.Counters(b.Label(CounterId::CSRIllegal), CounterId::CSRIllegal);
    b.Line(std::format(
        "MDU 活跃周期: mul={} div={}", b.Value(CounterId::MulActiveCycle),
        b.Value(CounterId::DivActiveCycle)));
    b.Counters(
        "MDU 除法实际迭代位数/提前结束", CounterId::DivIterations,
        CounterId::DivEarlyOut);
    b.Group(PrintGroup::QueueBubble);
    if (TotalCycles > 0)
    {
        const auto total{static_cast<double>(TotalCycles)};
        b.PercentOf(b.Label(CounterId::IssueOccupancyCycle),
                    CounterId::IssueOccupancyCycle, total);
        b.PercentOf(b.Label(CounterId::RetireOccupancyCycle),
                    CounterId::RetireOccupancyCycle, total);
        b.PercentOf(b.Label(CounterId::BubbleCycle), CounterId::BubbleCycle,
                    total);
    }
    b.Blank();
    b.Group(PrintGroup::LSUFSM);
    if (LoadStoreSum > 0)
    {
        b.Line(std::format(
            "平均FSM占用: {:.2f} 周期/完成操作",
            static_cast<double>(b.Value(CounterId::LoadStoreUnitActiveCycle)) /
                static_cast<double>(LoadStoreSum)));
    }
    if (stats[CounterId::LoadData] > 0)
    {
        b.Line(std::format(
            "  读FSM占用: {:.2f} 周期/完成 ({} 次)",
            static_cast<double>(b.Value(CounterId::LoadStoreUnitLoadActiveCycle)) /
                static_cast<double>(stats[CounterId::LoadData]),
            stats[CounterId::LoadData]));
    }
    if (stats[CounterId::StoreData] > 0)
    {
        b.Line(std::format(
            "  写FSM占用: {:.2f} 周期/完成 ({} 次)",
            static_cast<double>(b.Value(CounterId::LoadStoreUnitStoreActiveCycle)) /
                static_cast<double>(stats[CounterId::StoreData]),
            stats[CounterId::StoreData]));
    }
    b.Blank();
    b.Group(PrintGroup::LSUState);
    if (TotalCycles > 0)
    {
        const auto total{static_cast<double>(TotalCycles)};
        b.CycleShareOfTotal(b.Label(CounterId::LSUStallReadAR),
                          CounterId::LSUStallReadAR, TotalCycles);
        b.CycleShareOfTotal(b.Label(CounterId::LSUStallReadR),
                          CounterId::LSUStallReadR, TotalCycles);
        b.CycleShareOfTotal(b.Label(CounterId::LSUStallWriteRequest),
                          CounterId::LSUStallWriteRequest, TotalCycles);
        b.CycleShareOfTotal(b.Label(CounterId::LSUStallWriteB),
                          CounterId::LSUStallWriteB, TotalCycles);
        (void)total;
    }
    b.Blank();
    if constexpr (npc::HasICache)
    {
        b.Group(PrintGroup::ICache);
        b.Line(std::format("  命中: {} 次", b.Value(CounterId::ICacheHit)));
        b.Line(std::format("  缺失: {} 次", b.Value(CounterId::ICacheMiss)));
        const auto ICacheStats{EstimateCachePerformance(
            stats[CounterId::ICacheHit], stats[CounterId::ICacheMiss],
            stats[CounterId::InstructionFetchStallAR] +
                stats[CounterId::InstructionFetchStallR])};
        if (ICacheStats.access_count > 0)
        {
            b.Line(std::format("  命中率: {:.1f}%", 100.0 * ICacheStats.hit_rate));
            if (stats[CounterId::ICacheMiss] > 0)
            {
                b.Line(std::format(
                    "  refill平均服务周期: {:.1f}",
                    ICacheStats.miss_service_cycle));
            }
            b.Line(std::format(
                "  AMAT估算(hit基线=1): {:.1f} 周期", ICacheStats.amat));
        }
    }
    if constexpr (npc::HasDCache)
    {
        b.Group(PrintGroup::DCache);
        b.Line(std::format("  load命中: {} 次", b.Value(CounterId::DCacheHit)));
        b.Line(std::format(
            "  可缓存load缺失: {} 次", b.Value(CounterId::DCacheMiss)));
        const auto DCacheStats{EstimateCachePerformance(
            stats[CounterId::DCacheHit], stats[CounterId::DCacheMiss],
            stats[CounterId::DCacheRefillRequestCycle] + stats[CounterId::DCacheRefillResponseCycle])};
        if (DCacheStats.access_count > 0)
        {
            b.Line(std::format(
                "  load命中率: {:.1f}%", 100.0 * DCacheStats.hit_rate));
            b.Line(std::format(
                "  refill AR状态: {} 周期",
                b.Value(CounterId::DCacheRefillRequestCycle)));
            b.Line(std::format(
                "  refill R状态: {} 周期",
                b.Value(CounterId::DCacheRefillResponseCycle)));
            if (stats[CounterId::DCacheMiss] > 0)
            {
                b.Line(std::format(
                    "  每个可缓存miss的refill服务周期: {:.1f}",
                    DCacheStats.miss_service_cycle));
            }
            b.Line(std::format(
                "  AMAT估算(hit基线=1): {:.1f} 周期", DCacheStats.amat));
        }
    }
    return std::move(b.report);
}
}
