module;
module npc.NPCTrap;
import npc.Output;
import npc.NPCConfig;
import npc.SimulationContext;
#ifdef NPC_ENABLE_PERF
import npc.DicArchCounterStats;
import npc.PerfCounterDescriptors;
#endif
void NPCTrap::Halt(SimulationContext &Context, npc::XWord PC, std::uint32_t Code) noexcept
{
    Context.Trap().Halt(PC, Code);
}
void NPCTrap::Stop(SimulationContext &Context, npc::XWord PC) noexcept
{
    Halt(Context, PC, 1);
}
bool NPCTrap::HasHalted(const SimulationContext &Context) noexcept
{
    return Context.Trap().halted;
}
npc::XWord NPCTrap::GetPC(const SimulationContext &Context) noexcept
{
    return Context.Trap().pc;
}
std::uint32_t NPCTrap::GetCode(const SimulationContext &Context) noexcept
{
    return Context.Trap().code;
}
int NPCTrap::PrintResult(SimulationContext &Context, std::size_t Cycles, std::size_t Instructions)
{
    auto &out{Context.Out()};
    auto &trap{Context.Trap()};
    if (!trap.halted)
    {
        out.Error("NPC在未触发陷阱的情况下退出");
        return 1;
    }
    // 按 XWord 位宽补齐地址。
    const auto haltPC{std::format("0x{:0{}x}", trap.pc, npc::XHexDigits)};
    const auto ipc{Cycles > 0 ? static_cast<double>(Instructions) /
                                    static_cast<double>(Cycles)
                              : 0.0};
    if (trap.code == 0)
    {
        out.Info("HIT GOOD TRAP at pc = {0}, cycles = {1}, instructions = {2}, ipc = {3:.4f}",
                 haltPC, Cycles, Instructions, ipc);
        return 0;
    }
    out.Error("HIT BAD TRAP at pc = {0}, code = {1}, cycles = {2}, instructions = {3}, ipc = {4:.4f}",
              haltPC, trap.code, Cycles, Instructions, ipc);
    return 1;
}
#ifdef NPC_ENABLE_PERF
void NPCTrap::PrintDicArchCounterStatistics(
    SimulationContext &Context,
    const npc::DicArchCounterStats &stats,
    std::size_t total_cycles,
    std::size_t retired_instructions)
{
    auto &out{Context.Out()};
    // 固定计数器的文本格式由 npc.PerfCounterDescriptors 负责，
    // NPCTrap 只负责把行送到 Output。
    const auto report{npc::FormatDicArchCounterStatistics(
        stats, total_cycles, retired_instructions)};
    for (const auto &line : report.lines)
    {
        out.Info("{}", line);
    }
}
#endif
