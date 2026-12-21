// 固定性能计数器表（手写维护，单一来源）。
// CounterId 与 descriptor 表由同一张表生成；构建链不依赖 JSON/PerfGen。
export module npc.PerfTables;
import std;
import npc.PerfSignals;
import npc.PerfTypes;
export import npc.PerfSignals;
export import npc.PerfTypes;
namespace npc
{
    namespace perf
    {
        template <auto Member>
        inline std::size_t SampleField(const PerfSignals &signals) noexcept
        {
            return static_cast<std::size_t>(signals.*Member);
        }
    }
#define NPC_PERF_COUNTERS(X)                                                                                                       \
    X(InstructionFetch, SIGNAL, ifu_fetch, "instruction_fetch", Overview, "IFU交付指令响应(含后续可能冲刷的指令)")                 \
    X(ExecutionComplete, SIGNAL, exu_done, "execution_complete", Overview, "EXU输出握手")                                          \
    X(LoadData, SIGNAL, lsu_load, "load_data", Overview, "LSU完成读操作(含故障完成)")                                              \
    X(StoreData, SIGNAL, lsu_store, "store_data", Overview, "LSU完成写操作(含故障完成)")                                           \
    X(ArithmeticOperation, EVENT, PerfEventALU, "arithmetic_operation", Overview, "ALU指令")                                       \
    X(MemoryAccessOperation, EVENT, PerfEventMEM, "memory_access_operation", Overview, "访存指令")                                 \
    X(ControlStatusRegisterOperation, EVENT, PerfEventCSR, "control_status_register_operation", Overview, "CSR指令")               \
    X(BranchOperation, EVENT, PerfEventBRANCH, "branch_operation", Overview, "分支/跳转指令")                                      \
    X(JALOperation, EVENT, PerfEventJAL, "jal_operation", Overview, "  其中 jal指令")                                              \
    X(JALROperation, EVENT, PerfEventJALR, "jalr_operation", Overview, "  其中 jalr指令")                                          \
    X(InstructionFetchStallPipeline, SIGNAL, ifu_stall_pipeline, "instruction_fetch_stall_pipeline", IFU, "响应有效但下游未接受")  \
    X(InstructionFetchStallAR, SIGNAL, ifu_stall_ar, "instruction_fetch_stall_ar", IFU, "  ICache refill处于AR请求状态(含握手拍)") \
    X(InstructionFetchStallR, SIGNAL, ifu_stall_r, "instruction_fetch_stall_r", IFU, "  ICache refill处于R响应状态(含传输拍)")     \
    X(InstructionFetchStallIdle, SIGNAL, ifu_stall_idle, "instruction_fetch_stall_idle", IFU, "IFU空闲(无取指请求)")               \
    X(LoadStoreUnitLoadActiveCycle, SIGNAL, lsu_load_active, "load_store_unit_load_active_cycle", LSUFSM, "  读FSM占用")           \
    X(LoadStoreUnitStoreActiveCycle, SIGNAL, lsu_store_active, "load_store_unit_store_active_cycle", LSUFSM, "  写FSM占用")        \
    X(LSUStallReadAR, SIGNAL, lsu_stall_read_ar, "lsu_stall_read_ar", LSUState, "  LSU读请求状态")                                 \
    X(LSUStallReadR, SIGNAL, lsu_stall_read_r, "lsu_stall_read_r", LSUState, "  LSU读响应状态")                                    \
    X(LSUStallWriteB, SIGNAL, lsu_stall_write_b, "lsu_stall_write_b", LSUState, "  写响应在途(可后台重叠)")                        \
    X(ICacheHit, SIGNAL, icache_hit, "icache_hit", ICache, "  命中")                                                               \
    X(ICacheMiss, SIGNAL, icache_miss, "icache_miss", ICache, "  缺失")                                                            \
    X(IDUStallRaw, SIGNAL, idu_stall_raw, "idu_stall_raw", IDU, "RAW阻塞合计")                                                     \
    X(IDUStallRawLoadUse, SIGNAL, idu_stall_raw_loaduse, "idu_stall_raw_loaduse", IDU, "  load-use(等LSU数据,转发无法消除)")       \
    X(BranchTaken, SIGNAL, branch_taken, "branch_taken", ControlFlow, "taken")                                                     \
    X(FenceOperation, SIGNAL, fence_op, "fence_op", InstructionMix, "fence")                                                       \
    X(SystemOperation, SIGNAL, system_op, "system_op", InstructionMix, "system")                                                   \
    X(ICacheRefill, SIGNAL, icache_refill, "icache_refill", CacheDetail, "ICache")                                                 \
    X(ExternalIRQ, SIGNAL, external_irq, "external_irq", Interrupt, "external")                                                    \
    X(InterruptTaken, SIGNAL, interrupt_taken, "interrupt_taken", Interrupt, "  实际进入中断")                                     \
    X(CSRWrite, SIGNAL, csr_write, "csr_write", CSR, "CSR写")                                                                      \
    X(RedirectBranch, SIGNAL, redirect_branch, "redirect_branch", ControlFlow, "重定向branch")                                     \
    X(RedirectFenceI, SIGNAL, redirect_fence_i, "redirect_fence_i", ControlFlow, "重定向fence.i")                                  \
    X(RedirectTrap, SIGNAL, redirect_trap, "redirect_trap", ControlFlow, "重定向trap")                                             \
    X(RedirectMRET, SIGNAL, redirect_mret, "redirect_mret", ControlFlow, "重定向mret")                                             \
    X(IllegalInstruction, SIGNAL, illegal_inst, "illegal_inst", InstructionMix, "  非法指令")                                      \
    X(AXIStallCycle, SIGNAL, axi_stall, "axi_stall_cycle", AXI, "stall")                                                           \
    X(AXIError, SIGNAL, axi_error, "axi_error", AXI, "error")                                                                      \
    X(CSRIllegal, SIGNAL, csr_illegal, "csr_illegal", CSR, "CSR 非法")                                                             \
    X(ICacheLineFill, SIGNAL, icache_line_fill, "icache_line_fill", CacheDetail, "ICache行填充")                                   \
    X(InterruptPendingCycle, SIGNAL, irq_pending, "interrupt_pending_cycle", Interrupt, "  pending周期")                           \
    X(InterruptLatencyCycle, LATENCY, 0, "interrupt_latency_cycle", Interrupt, "平均/最大 pending→trap 延迟")                      \
    X(InterruptLatencyMax, LATENCY, 0, "interrupt_latency_max", Interrupt, "最大 pending→trap 延迟")                               \
    X(InterruptLatencyCount, LATENCY, 0, "interrupt_latency_count", Interrupt, "pending→trap 延迟样本数")                          \
    X(IssueOccupancyCycle, SIGNAL, issue_occupancy, "issue_occupancy_cycle", QueueBubble, "  EXU输入槽占用率")                     \
    X(RetireOccupancyCycle, SIGNAL, retire_occupancy, "retire_occupancy_cycle", QueueBubble, "  EXU输出/退休槽占用率")
    export enum class CounterId : std::size_t
    {
#define NPC_PERF_COUNTER_ID(Id, Kind, ...) Id,
        NPC_PERF_COUNTERS(NPC_PERF_COUNTER_ID)
#undef NPC_PERF_COUNTER_ID
        Count,
    };
    export inline constexpr std::size_t CounterCount{static_cast<std::size_t>(CounterId::Count)};
    export struct CounterDescriptor
    {
        CounterSampleKind SampleKind;
        CounterId Id;
        std::size_t (*Sample)(const PerfSignals &);
        unsigned EventBit;
        std::string_view Name;
        PrintGroup Group;
        std::string_view PrintLabel;
    };
#define NPC_PERF_DESCRIPTOR_SIGNAL(Counter, Member, CounterName, GroupToken, Label) \
    {.SampleKind = CounterSampleKind::Signal,                                       \
     .Id = CounterId::Counter,                                                      \
     .Sample = &npc::perf::SampleField<&PerfSignals::Member>,                       \
     .EventBit = 0U,                                                                \
     .Name = CounterName,                                                           \
     .Group = PrintGroup::GroupToken,                                               \
     .PrintLabel = Label},
#define NPC_PERF_DESCRIPTOR_EVENT(Counter, Event, CounterName, GroupToken, Label) \
    {.SampleKind = CounterSampleKind::EventClassified,                            \
     .Id = CounterId::Counter,                                                    \
     .Sample = nullptr,                                                           \
     .EventBit = Event,                                                           \
     .Name = CounterName,                                                         \
     .Group = PrintGroup::GroupToken,                                             \
     .PrintLabel = Label},
#define NPC_PERF_DESCRIPTOR_LATENCY(Counter, Unused, CounterName, GroupToken, Label) \
    {.SampleKind = CounterSampleKind::InterruptLatency,                              \
     .Id = CounterId::Counter,                                                       \
     .Sample = nullptr,                                                              \
     .EventBit = 0U,                                                                 \
     .Name = CounterName,                                                            \
     .Group = PrintGroup::GroupToken,                                                \
     .PrintLabel = Label},
    export inline constexpr CounterDescriptor CounterDescriptors[]{
#define NPC_PERF_COUNTER_ENTRY(Id, Kind, ...) NPC_PERF_DESCRIPTOR_##Kind(Id, __VA_ARGS__)
        NPC_PERF_COUNTERS(NPC_PERF_COUNTER_ENTRY)
#undef NPC_PERF_COUNTER_ENTRY
    };
#undef NPC_PERF_DESCRIPTOR_SIGNAL
#undef NPC_PERF_DESCRIPTOR_EVENT
#undef NPC_PERF_DESCRIPTOR_LATENCY
#undef NPC_PERF_COUNTERS
    export inline constexpr std::size_t CounterDescriptorCount{std::size(CounterDescriptors)};
    static_assert(CounterDescriptorCount == CounterCount, "descriptor table and CounterId must come from the same data");
    consteval bool DescriptorIdsMatchIndex() noexcept
    {
        for (std::size_t index{0}; index < CounterDescriptorCount; ++index)
        {
            if (CounterDescriptors[index].Id != static_cast<CounterId>(index))
                return false;
        }
        return true;
    }
    static_assert(DescriptorIdsMatchIndex(), "descriptor order must match CounterId array order");
    export constexpr const CounterDescriptor &CounterDescriptorFor(
        CounterId Id) noexcept
    {
        return CounterDescriptors[static_cast<std::size_t>(Id)];
    }
}
