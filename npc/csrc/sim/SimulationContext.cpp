module npc.SimulationContext;
import npc.Output;
SimulationContext::SimulationContext()
{
    watchpoints.SetOutput(output);
}
void TrapState::Halt(npc::XWord PC, std::uint32_t Code) noexcept
{
    if (halted && code != 0 && Code == 0)
        return;
    halted = true;
    pc = PC;
    code = Code;
}
Output &SimulationContext::Out() noexcept
{
    return output;
}
std::vector<std::uint8_t> &SimulationContext::Flash() noexcept
{
    return flash;
}
std::vector<std::uint8_t> &SimulationContext::Mrom() noexcept
{
    return mrom;
}
WatchpointPool &SimulationContext::Watchpoints() noexcept
{
    return watchpoints;
}
TrapState &SimulationContext::Trap() noexcept
{
    return trap;
}
const TrapState &SimulationContext::Trap() const noexcept
{
    return trap;
}
