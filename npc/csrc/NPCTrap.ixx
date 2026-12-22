module;
export module npc.NPCTrap;
import npc.NPCConfig;
import std;
#ifdef NPC_ENABLE_PERF
import npc.DicArchCounterStats;
#endif
export class NPCTrap final
{
public:
    NPCTrap() = delete;
    static void Halt(npc::XWord PC, std::uint32_t Code) noexcept;
    // An externally forced stop is a failure, not an architectural GOOD trap.
    // Interactive SDB quit is handled separately by SDB::MainLoop.
    static void Stop(npc::XWord PC = 0) noexcept;
    [[nodiscard]] static bool HasHalted() noexcept;
    [[nodiscard]] static npc::XWord GetPC() noexcept;
    [[nodiscard]] static std::uint32_t GetCode() noexcept;
    [[nodiscard]] static int PrintResult(std::size_t Cycles, std::size_t Instructions);
#ifdef NPC_ENABLE_PERF
    static void PrintDicArchCounterStatistics(
        const npc::DicArchCounterStats &stats,
        std::size_t total_cycles,
        std::size_t retired_instructions);
#endif
};
