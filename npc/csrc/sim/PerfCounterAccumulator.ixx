module;
export module npc.PerfCounterAccumulator;
import std;
import npc.NPCConfig;
import npc.DicArchCounterStats;
import npc.PerfSignals;
export namespace npc
{
    class PerfCounterAccumulator
    {
    public:
        // 只清统计值，不清跨复位的 IRQ 延迟跟踪。
        void Reset();
        void Sample(const PerfSignals &signals);
        [[nodiscard]] const DicArchCounterStats &Stats() const noexcept;
        [[nodiscard]] DicArchCounterStats &Stats() noexcept;

    private:
        DicArchCounterStats stats_{};
        // 从 IRQ pending 首次拉高跟踪到 trap 入口。
        std::size_t irq_latency_current_{0};
        bool irq_latency_active_{false};
    };
}
