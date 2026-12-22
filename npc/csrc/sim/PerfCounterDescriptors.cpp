module;
module npc.PerfCounterDescriptors;
import std;
import npc.NPCConfig;
import npc.DicArchCounterStats;
import npc.PerfTables;
import npc.PerfTypes;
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
            // 合并标签（例如 "AR/AW/R/W/B"），单字段行使用 descriptor 的标签。
            template <typename... Members>
            void Counters(std::string_view LineLabel, Members... MemberList)
            {
                std::string line{LineLabel};
                line += ": ";
                bool first{true};
                const auto append = [&](std::size_t value)
                {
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
                    100.0 * static_cast<double>(value) / static_cast<double>(TotalCycles)));
            }
            void CycleShareOfTotal(std::string_view LineLabel, CounterId Id, std::size_t TotalCycles)
            {
                const auto value{Value(Id)};
                Line(std::format("{}: {} 周期, 占总周期 {:.1f}%",
                                 LineLabel,
                                 value,
                                 100.0 * static_cast<double>(value) / static_cast<double>(TotalCycles)));
            }
            void PercentOf(std::string_view LineLabel, CounterId Id, double denominator)
            {
                Line(std::format("{}: {:.1f}%",
                                 LineLabel,
                                 100.0 * static_cast<double>(Value(Id)) / denominator));
            }
        };
    }
    DicArchCounterStatisticsReport FormatDicArchCounterStatistics(const DicArchCounterStats &stats, std::size_t TotalCycles, std::size_t RetiredInstructions)
    {
        Builder b{stats, {}};
        const auto TrapCommits{stats[CounterId::RedirectTrap] + stats[CounterId::InterruptTaken]};
        const auto RedirectEvents{TrapCommits + stats[CounterId::RedirectBranch] + stats[CounterId::RedirectFenceI] + stats[CounterId::RedirectMRET]};
        b.Group(PrintGroup::ReportTitle);
        b.Line(std::format("退休指令: {}", RetiredInstructions));
        b.Counters(b.Label(CounterId::InstructionFetch), CounterId::InstructionFetch);
        b.Counters(b.Label(CounterId::ExecutionComplete), CounterId::ExecutionComplete);
        b.Counters(b.Label(CounterId::LoadData), CounterId::LoadData);
        b.Counters(b.Label(CounterId::StoreData), CounterId::StoreData);
        b.Counters(b.Label(CounterId::ArithmeticOperation), CounterId::ArithmeticOperation);
        b.Counters(b.Label(CounterId::MemoryAccessOperation), CounterId::MemoryAccessOperation);
        b.Counters(b.Label(CounterId::ControlStatusRegisterOperation), CounterId::ControlStatusRegisterOperation);
        b.Counters(b.Label(CounterId::BranchOperation), CounterId::BranchOperation);
        b.Counters(b.Label(CounterId::JALOperation), CounterId::JALOperation);
        b.Counters(b.Label(CounterId::JALROperation), CounterId::JALROperation);
        b.Line(std::format("  其中 条件分支: {}", ConditionalBranchCount(stats)));
        const auto ClassifiedInstructions{ClassifiedInstructionCount(stats)};
        b.Line(std::format("已分类EXU操作合计: {}", ClassifiedInstructions));
        b.Line("  注: 该口径不含halt/fence/异常等未分类操作，不应与推测IFU取指强求相等");
        // 求和只读取统计值，不作为文本行输出，避免污染 printed 计数。
        const auto LoadStoreSum{stats[CounterId::LoadData] + stats[CounterId::StoreData]};
        b.Line(std::format("LSU完成操作合计: {}", LoadStoreSum));
        b.Blank();
        b.Group(PrintGroup::Ratio);
        if (ClassifiedInstructions > 0)
        {
            const auto total{static_cast<double>(ClassifiedInstructions)};
            b.PercentOf(CounterShareLabel(CounterId::ArithmeticOperation), CounterId::ArithmeticOperation, total);
            b.PercentOf(CounterShareLabel(CounterId::MemoryAccessOperation), CounterId::MemoryAccessOperation, total);
            b.PercentOf(CounterShareLabel(CounterId::ControlStatusRegisterOperation), CounterId::ControlStatusRegisterOperation, total);
            b.PercentOf(CounterShareLabel(CounterId::BranchOperation), CounterId::BranchOperation, total);
        }
        b.Blank();
        b.Group(PrintGroup::IFU);
        if (TotalCycles > 0)
        {
            b.CycleShare(b.Label(CounterId::InstructionFetchStallPipeline), CounterId::InstructionFetchStallPipeline, TotalCycles);
            b.CycleShare(b.Label(CounterId::InstructionFetchStallAR), CounterId::InstructionFetchStallAR, TotalCycles);
            b.CycleShare(b.Label(CounterId::InstructionFetchStallR), CounterId::InstructionFetchStallR, TotalCycles);
            b.Line(std::format("控制流重定向事件: {} 次", RedirectEvents));
            b.CycleShare(b.Label(CounterId::InstructionFetchStallIdle), CounterId::InstructionFetchStallIdle, TotalCycles);
        }
        b.Blank();
        b.Group(PrintGroup::EXU);
        if (TotalCycles > 0)
        {
            const auto IssueCycles{stats[CounterId::IssueOccupancyCycle]};
            const auto CompleteCycles{stats[CounterId::ExecutionComplete]};
            const auto StallCycles{IssueCycles >= CompleteCycles ? IssueCycles - CompleteCycles : 0};
            const auto IdleCycles{TotalCycles >= IssueCycles ? TotalCycles - IssueCycles : 0};
            b.Line(std::format("EXU下游/顺序等待: {} 周期, 占比 {:.1f}%",
                               StallCycles,
                               100.0 * static_cast<double>(StallCycles) / static_cast<double>(TotalCycles)));
            b.Line(std::format("EXU空转无输入(上游供给不足): {} 周期, 占比 {:.1f}%",
                               IdleCycles,
                               100.0 * static_cast<double>(IdleCycles) / static_cast<double>(TotalCycles)));
        }
        b.Blank();
        b.Group(PrintGroup::IDU);
        if (TotalCycles > 0)
        {
            const auto RawCycles{stats[CounterId::IDUStallRaw]};
            const auto LoadUseCycles{stats[CounterId::IDUStallRawLoadUse]};
            const auto RawALUCycles{RawCycles >= LoadUseCycles ? RawCycles - LoadUseCycles : 0};
            b.CycleShare(b.Label(CounterId::IDUStallRaw), CounterId::IDUStallRaw, TotalCycles);
            b.CycleShare(b.Label(CounterId::IDUStallRawLoadUse), CounterId::IDUStallRawLoadUse, TotalCycles);
            b.Line(std::format("  非load的未就绪依赖(其它写者): {} 周期, 占比 {:.1f}%",
                               RawALUCycles,
                               100.0 * static_cast<double>(RawALUCycles) / static_cast<double>(TotalCycles)));
        }
        b.Blank();
        b.Line(std::format("异常/中断提交: {} 次", TrapCommits));
        b.Blank();
        b.Group(PrintGroup::ControlFlow);
        b.Counters(b.Label(CounterId::BranchTaken), CounterId::BranchTaken);
        b.Counters("  重定向 branch/fence.i/trap/mret", CounterId::RedirectBranch, CounterId::RedirectFenceI, CounterId::RedirectTrap, CounterId::RedirectMRET);
        b.Blank();
        b.Group(PrintGroup::AXI);
        b.Line(std::format("  AR/AW/R/W/B: {} / {} / {} / {} / {}",
                           stats[CounterId::ICacheRefill] + stats[CounterId::LoadData],
                           stats[CounterId::StoreData],
                           stats[CounterId::ICacheRefill] * 4 + stats[CounterId::LoadData],
                           stats[CounterId::StoreData], stats[CounterId::StoreData]));
        b.Counters("  stall/error", CounterId::AXIStallCycle, CounterId::AXIError);
        b.Blank();
        b.Group(PrintGroup::InstructionMix);
        b.Counters("  fence/system", CounterId::FenceOperation, CounterId::SystemOperation);
        b.Counters(b.Label(CounterId::IllegalInstruction), CounterId::IllegalInstruction);
        b.Line(std::format("  流水线冲刷周期: {} 周期", RedirectEvents));
        b.Blank();
        b.Group(PrintGroup::CacheDetail);
        b.Counters(b.Label(CounterId::ICacheRefill), CounterId::ICacheRefill);
        b.Counters(b.Label(CounterId::ICacheLineFill), CounterId::ICacheLineFill);
        b.Blank();
        b.Group(PrintGroup::Interrupt);
        b.Counters(b.Label(CounterId::ExternalIRQ), CounterId::ExternalIRQ);
        b.Counters(b.Label(CounterId::InterruptTaken), CounterId::InterruptTaken);
        b.Counters(b.Label(CounterId::InterruptPendingCycle), CounterId::InterruptPendingCycle);
        if (stats[CounterId::InterruptLatencyCount] > 0)
        {
            b.Line(std::format(
                "  平均/最大 pending→trap 延迟: {:.2f} / {} 周期 ({} 次)",
                static_cast<double>(b.Value(CounterId::InterruptLatencyCycle)) / static_cast<double>(stats[CounterId::InterruptLatencyCount]),
                b.Value(CounterId::InterruptLatencyMax),
                b.Value(CounterId::InterruptLatencyCount)));
        }
        b.Blank();
        b.Group(PrintGroup::CSR);
        b.Counters(b.Label(CounterId::CSRWrite), CounterId::CSRWrite);
        b.Counters(b.Label(CounterId::CSRIllegal), CounterId::CSRIllegal);
        b.Group(PrintGroup::QueueBubble);
        if (TotalCycles > 0)
        {
            const auto total{static_cast<double>(TotalCycles)};
            b.PercentOf(b.Label(CounterId::IssueOccupancyCycle), CounterId::IssueOccupancyCycle, total);
            b.PercentOf(b.Label(CounterId::RetireOccupancyCycle), CounterId::RetireOccupancyCycle, total);
            const auto IssueCycles{stats[CounterId::IssueOccupancyCycle]};
            const auto BubbleCycles{TotalCycles >= IssueCycles ? TotalCycles - IssueCycles : 0};
            b.Line(std::format("  EXU输入气泡占比: {:.1f}%", 100.0 * static_cast<double>(BubbleCycles) / static_cast<double>(TotalCycles)));
        }
        b.Blank();
        b.Group(PrintGroup::LSUFSM);
        if (LoadStoreSum > 0)
        {
            const auto ActiveCycles{stats[CounterId::LoadStoreUnitLoadActiveCycle] + stats[CounterId::LoadStoreUnitStoreActiveCycle]};
            b.Line(std::format("平均FSM占用: {:.2f} 周期/完成操作",
                               static_cast<double>(ActiveCycles) / static_cast<double>(LoadStoreSum)));
        }
        if (stats[CounterId::LoadData] > 0)
        {
            b.Line(std::format("  读FSM占用: {:.2f} 周期/完成 ({} 次)",
                               static_cast<double>(b.Value(CounterId::LoadStoreUnitLoadActiveCycle)) / static_cast<double>(stats[CounterId::LoadData]),
                               stats[CounterId::LoadData]));
        }
        if (stats[CounterId::StoreData] > 0)
        {
            b.Line(std::format(
                "  写FSM占用: {:.2f} 周期/完成 ({} 次)",
                static_cast<double>(b.Value(CounterId::LoadStoreUnitStoreActiveCycle)) / static_cast<double>(stats[CounterId::StoreData]),
                stats[CounterId::StoreData]));
        }
        b.Blank();
        b.Group(PrintGroup::LSUState);
        if (TotalCycles > 0)
        {
            const auto total{static_cast<double>(TotalCycles)};
            b.CycleShareOfTotal(b.Label(CounterId::LSUStallReadAR), CounterId::LSUStallReadAR, TotalCycles);
            b.CycleShareOfTotal(b.Label(CounterId::LSUStallReadR), CounterId::LSUStallReadR, TotalCycles);
            b.CycleShareOfTotal(b.Label(CounterId::LSUStallWriteB), CounterId::LSUStallWriteB, TotalCycles);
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
                    b.Line(std::format("  refill平均服务周期: {:.1f}", ICacheStats.miss_service_cycle));
                }
                b.Line(std::format("  AMAT估算(hit基线=1): {:.1f} 周期", ICacheStats.amat));
            }
        }
        return std::move(b.report);
    }
}
