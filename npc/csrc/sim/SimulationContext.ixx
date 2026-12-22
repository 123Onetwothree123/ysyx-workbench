export module npc.SimulationContext;
import std;
import npc.NPCConfig;
import npc.Output;
import npc.sdb.command.WatchpointPool;
export struct TrapState
{
    bool halted{false};
    npc::XWord pc{0};
    std::uint32_t code{0};
    void Halt(npc::XWord PC, std::uint32_t Code) noexcept;
};
export class SimulationContext final
{
public:
    SimulationContext();
    ~SimulationContext() = default;
    SimulationContext(const SimulationContext &) = delete;
    SimulationContext &operator=(const SimulationContext &) = delete;
    [[nodiscard]] Output &Out() noexcept;
    [[nodiscard]] std::vector<std::uint8_t> &Flash() noexcept;
    [[nodiscard]] std::vector<std::uint8_t> &Mrom() noexcept;
    [[nodiscard]] WatchpointPool &Watchpoints() noexcept;
    [[nodiscard]] TrapState &Trap() noexcept;
    [[nodiscard]] const TrapState &Trap() const noexcept;

private:
    Output output;
    std::vector<std::uint8_t> flash;
    std::vector<std::uint8_t> mrom;
    WatchpointPool watchpoints;
    TrapState trap;
};
