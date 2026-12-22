module;
#include <verilated.h>
module npc.sdb.command.siCommand;
import npc.Output;
import npc.NPCConfig;
import npc.NPCTrap;
import npc.DUT;
import npc.sdb.SDBCommandUtils;
import npc.sdb.NPCEvaluationContext;
import npc.sdb.command.WatchpointPool;
import npc.SimulationContext;

[[nodiscard]] std::string_view siCommand::name() const noexcept
{
    return "si";
}
[[nodiscard]] SDBCommandUsageList siCommand::usage() const noexcept
{
    static const SDBCommandUsage entries[]{
        {"[N]", "单步执行 N 条指令，默认 1 条"},
    };
    return entries;
}
SDBCommandResult siCommand::execute(SDBCommandContext &context, std::string_view args)
{
    auto &out{context.GetSimulation().Out()};
    auto count{std::size_t{1}};
    args = SDBTrimLeft(args);
    if (!args.empty())
    {
        // 用有符号类型接收，这样能检测负数
        auto parsed{SDBParseIntegerArgument<std::ptrdiff_t>(args)};
        if (!parsed)
        {
            out.Error("参数{0}用from_chars解析失败了", args);
            return SDBCommandResult::Continue;
        }
        if (parsed->value <= 0)
        {
            out.Error("步数必须得是正整数，结果现在得到的是 {}", parsed->value);
            return SDBCommandResult::Continue;
        }
        if (!parsed->remainder.empty())
        {
            out.Error("参数尾部有多余的内容'{}'", parsed->remainder);
            return SDBCommandResult::Continue;
        }
        count = static_cast<std::size_t>(parsed->value);
    }
    if (NPCTrap::HasHalted(context.GetSimulation()))
    {
        out.Info("NPC已经停止运行了");
        return SDBCommandResult::Continue;
    }
    auto &dut{context.GetDUT()};
    NPCEvaluationContext EvaluationContext{dut};
    std::size_t completedBoundaries{0};
    while (completedBoundaries < count && !NPCTrap::HasHalted(context.GetSimulation()))
    {
        if (dut.StepWithHaltPriority())
            break;
        // 单步按架构边界计数，stall不算，trap提交也算边界，与退休同拍只计一次
#ifdef NPC_ENABLE_DEBUG
        const bool trapBoundary{static_cast<bool>(dut->debug_trap_valid)};
        if (dut->debug_commit || trapBoundary)
            ++completedBoundaries;
#else
        const bool trapBoundary{false};
        ++completedBoundaries;
#endif

        // 监视点只在架构边界求值，避免误判流水线中间态
        if (SDBCheckWatchpointsAtBoundary(
                dut, context.GetSimulation(), EvaluationContext))
        {
            out.Info("因为监视点变化，程序停止");
            break;
        }
        // trap必须立即停止，即使si N还没走完
        if (trapBoundary)
        {
            out.Info(
                "遇到异常，停止单步（pc=0x{:x}, cause=0x{:08x}, target=0x{:x}）",
                dut.ReadTrapPC(),
                dut.ReadTrapCause(),
                dut.ReadTrapTarget());
            break;
        }
    }
    if (Verilated::gotFinish() && !NPCTrap::HasHalted(context.GetSimulation()))
    {
        // 先结算与$finish同拍的halt，再决定是否报告未触发陷阱
        if (!dut.PollSimulationHalt())
        {
            out.Info(
                "Verilator已请求结束，停止单步（本次完成 {} / {} 个架构边界）",
                completedBoundaries,
                count);
        }
    }
    return SDBCommandResult::Continue;
}
