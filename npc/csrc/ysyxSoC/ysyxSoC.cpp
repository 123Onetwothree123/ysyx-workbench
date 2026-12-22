module;
module npc.ysyxSoC;
import std;
import Platform;
import npc.NPCConfig;
import npc.SimulationContext;
namespace
{
    thread_local SimulationContext *CurrentContext{nullptr};
    SimulationContext &RequireDpiContext()
    {
        if (CurrentContext == nullptr)
        {
            throw std::logic_error{"DPI-C 回调执行时未绑定 SimulationContext"};
        }
        return *CurrentContext;
    }
}
static_assert(std::endian::native == std::endian::little, "NPC 仅支持小端主机");
DpiContextScope::DpiContextScope(SimulationContext &Context) noexcept
    : Previous{CurrentContext}
{
    CurrentContext = &Context;
}
DpiContextScope::~DpiContextScope()
{
    CurrentContext = Previous;
}
extern "C" void flash_read(std::int32_t addr, std::int32_t *data)
{
    auto &context{RequireDpiContext()};
    std::uint32_t offset{static_cast<std::uint32_t>(addr)}; // 已经是偏移，不用减基址
    std::uint32_t aligned{offset & ~3u};
    *data = static_cast<std::int32_t>(npc::LoadLittleEndian32(context.Flash(), aligned, npc::LoadPolicy::ZeroFill));
}
extern "C" void mrom_read(std::int32_t addr, std::int32_t *data)
{
    auto &context{RequireDpiContext()};
    std::uint32_t offset{static_cast<std::uint32_t>(addr) - static_cast<std::uint32_t>(npc::SocMBase)};
    std::uint32_t aligned{offset & ~3u};
    *data = static_cast<std::int32_t>(npc::LoadLittleEndian32(context.Mrom(), aligned, npc::LoadPolicy::ZeroFill));
}
