module;
module npc.PerfCounterAccumulator;
import std;
import npc.NPCConfig;
import npc.DicArchCounterStats;
import npc.PerfTables;
import npc.PerfTypes;
import npc.PerfSignals;
namespace npc
{
    void PerfCounterAccumulator::Reset()
    {
        stats_ = {};
    }
    void PerfCounterAccumulator::Sample(const PerfSignals &signals)
    {
        for (const auto &descriptor : CounterDescriptors)
        {
            if (descriptor.SampleKind == CounterSampleKind::Signal)
            {
                stats_[descriptor.Id] += descriptor.Sample(signals);
            }
        }
        // 事件分类使用同一张表的 event_bit。
        unsigned event_mask = 0;
        for (const auto &descriptor : CounterDescriptors)
        {
            if (descriptor.SampleKind == CounterSampleKind::EventClassified)
            {
                event_mask |= descriptor.EventBit;
            }
        }
        RecordExecutionEvent(stats_, signals.exu_event_kind, event_mask);
        const bool pending = signals.irq_pending;
        const bool taken = signals.interrupt_taken;
        if (taken)
        {
            if (irq_latency_active_)
            {
                stats_[CounterId::InterruptLatencyCycle] += irq_latency_current_;
                stats_[CounterId::InterruptLatencyMax] = std::max(stats_[CounterId::InterruptLatencyMax], irq_latency_current_);
                ++stats_[CounterId::InterruptLatencyCount];
            }
            irq_latency_active_ = false;
            irq_latency_current_ = 0;
        }
        else if (pending)
        {
            if (!irq_latency_active_)
            {
                irq_latency_active_ = true;
                irq_latency_current_ = 0;
            }
            else
            {
                ++irq_latency_current_;
            }
        }
        else
        {
            irq_latency_active_ = false;
        }
    }
    const DicArchCounterStats &PerfCounterAccumulator::Stats() const noexcept
    {
        return stats_;
    }
    DicArchCounterStats &PerfCounterAccumulator::Stats() noexcept
    {
        return stats_;
    }
}
