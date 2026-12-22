module;
export module npc.NPCTrap;
import std;
import npc.NPCConfig;
import npc.SimulationContext;
#ifdef NPC_ENABLE_PERF
import npc.DicArchCounterStats;
#endif
export class NPCTrap final
{
public:
    NPCTrap() = delete;
    static void Halt(SimulationContext &Context, npc::XWord PC, std::uint32_t Code) noexcept;
    // An externally forced stop is a failure, not an architectural GOOD trap.
    // Interactive SDB quit is handled separately by SDB::MainLoop.
    static void Stop(SimulationContext &Context, npc::XWord PC = 0) noexcept;
    [[nodiscard]] static bool HasHalted(const SimulationContext &Context) noexcept;
    [[nodiscard]] static npc::XWord GetPC(const SimulationContext &Context) noexcept;
    [[nodiscard]] static std::uint32_t GetCode(const SimulationContext &Context) noexcept;
    [[nodiscard]] static int PrintResult(SimulationContext &Context, std::size_t Cycles, std::size_t Instructions);
#ifdef NPC_ENABLE_PERF
    static void PrintDicArchCounterStatistics(
        SimulationContext &Context,
        const npc::DicArchCounterStats &stats,
        std::size_t total_cycles,
        std::size_t retired_instructions);
#endif
};
