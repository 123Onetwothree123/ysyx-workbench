module;
module npc.sdb.command.cCommand;
import npc.Output;
import npc.NPCConfig;
import npc.NPCTrap;
import npc.DUT;
import npc.sdb.NPCEvaluationContext;
import npc.sdb.command.WatchpointPool;
import npc.sdb.SDBCommandUtils;
import npc.SimulationContext;

[[nodiscard]] std::string_view cCommand::name() const noexcept
{
    return "c";
}
[[nodiscard]] SDBCommandUsageList cCommand::usage() const noexcept
{
    static const SDBCommandUsage entries[]{
        {"", "继续运行直到结束"}
    };
    return entries;
}
SDBCommandResult cCommand::execute(SDBCommandContext &context, std::string_view args)
{
    auto &out{context.GetSimulation().Out()};
    if (SDBRejectUnexpectedArguments(args, "用法：c", out))
    {
        return SDBCommandResult::Continue;
    }
    auto &dut{context.GetDUT()};
    NPCEvaluationContext EvaluationContext{dut};
    while (!NPCTrap::HasHalted(context.GetSimulation()))
    {
        if (dut.StepWithHaltPriority())
            break;
        if (SDBCheckWatchpointsAtBoundary(
                dut, context.GetSimulation(), EvaluationContext))
        {
            out.Info("因为要检查监视点，所以程序现在先停止");
            break;
        }
    }
    return SDBCommandResult::Continue;
}
