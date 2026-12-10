module;
export module npc.PerfCounterAccumulator;
import std;
import npc.DicArchCounterStats;

export namespace npc
{
class PerfCounterAccumulator
{
public:
    void Reset();
    void OnRetire(std::uint32_t instruction, bool commit, bool trap);
    [[nodiscard]] const DicArchCounterStats &Stats() const noexcept;
    [[nodiscard]] DicArchCounterStats &Stats() noexcept;
private:
    DicArchCounterStats stats_{};
};
}
