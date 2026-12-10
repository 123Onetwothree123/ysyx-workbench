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
inline std::size_t Sample_AluActive(const PerfSignals &s) noexcept
{
    return s.execution_active && s.alu_op ? 1U : 0U;
}
inline std::size_t Sample_MemActive(const PerfSignals &s) noexcept
{
    return s.execution_active && s.mem_op ? 1U : 0U;
}
inline std::size_t Sample_CSRActive(const PerfSignals &s) noexcept
{
    return s.execution_active && s.csr_op ? 1U : 0U;
}
inline std::size_t Sample_BranchActive(const PerfSignals &s) noexcept
{
    return s.execution_active && s.branch_op ? 1U : 0U;
}
}

#define NPC_PERF_COUNTERS(X) \
    X(InstructionFetch, SIGNAL, ifu_fetch, "instruction_fetch", Overview, "IFU交付指令响应(含后续可能冲刷的指令)") \
    X(ExecutionComplete, SIGNAL, exu_done, "execution_complete", Overview, "EXU输出握手") \
    X(LoadData, SIGNAL, lsu_load, "load_data", Overview, "LSU完成读操作(含故障完成)") \
    X(StoreData, SIGNAL, lsu_store, "store_data", Overview, "LSU完成写操作(含故障完成)") \
    X(ArithmeticOperation, EVENT, PerfEventALU, "arithmetic_operation", Overview, "ALU指令") \
    X(MemoryAccessOperation, EVENT, PerfEventMEM, "memory_access_operation", Overview, "访存指令") \
    X(ControlStatusRegisterOperation, EVENT, PerfEventCSR, "control_status_register_operation", Overview, "CSR指令") \
    X(BranchOperation, EVENT, PerfEventBRANCH, "branch_operation", Overview, "分支/跳转指令") \
    X(JALOperation, EVENT, PerfEventJAL, "jal_operation", Overview, "  其中 jal指令") \
    X(JALROperation, EVENT, PerfEventJALR, "jalr_operation", Overview, "  其中 jalr指令") \
    X(InstructionFetchStallPipeline, SIGNAL, ifu_stall_pipeline, "instruction_fetch_stall_pipeline", IFU, "响应有效但下游未接受") \
    X(InstructionFetchStallAXI, SIGNAL, ifu_stall_axi, "instruction_fetch_stall_axi", IFU, "ICache refill AR/R状态合计") \
    X(InstructionFetchStallAR, SIGNAL, ifu_stall_ar, "instruction_fetch_stall_ar", IFU, "  ICache refill处于AR请求状态(含握手拍)") \
    X(InstructionFetchStallR, SIGNAL, ifu_stall_r, "instruction_fetch_stall_r", IFU, "  ICache refill处于R响应状态(含传输拍)") \
    X(InstructionFetchStallRedirect, SIGNAL, ifu_stall_redirect, "instruction_fetch_stall_redirect", IFU, "控制流重定向事件") \
    X(InstructionFetchStallIdle, SIGNAL, ifu_stall_idle, "instruction_fetch_stall_idle", IFU, "IFU空闲(无取指请求)") \
    X(ExecutionActiveCycle, SIGNAL, execution_active, "execution_active_cycle", None, "") \
    X(EXUStallLSU, SIGNAL, exu_stall_lsu, "exu_stall_lsu", EXU, "EXU下游/顺序等待") \
    X(ArithmeticOperationActiveCycle, DERIVED, AluActive, "arithmetic_operation_active_cycle", None, "") \
    X(MemoryAccessOperationActiveCycle, DERIVED, MemActive, "memory_access_operation_active_cycle", Ratio, "访存类指令在EXU输入端驻留摊销") \
    X(ControlStatusRegisterOperationActiveCycle, DERIVED, CSRActive, "control_status_register_operation_active_cycle", None, "") \
    X(BranchOperationActiveCycle, DERIVED, BranchActive, "branch_operation_active_cycle", None, "") \
    X(LoadStoreUnitActiveCycle, SIGNAL, lsu_active, "load_store_unit_active_cycle", LSUFSM, "平均FSM占用") \
    X(LoadStoreUnitLoadActiveCycle, SIGNAL, lsu_load_active, "load_store_unit_load_active_cycle", LSUFSM, "  读FSM占用") \
    X(LoadStoreUnitStoreActiveCycle, SIGNAL, lsu_store_active, "load_store_unit_store_active_cycle", LSUFSM, "  写FSM占用") \
    X(LSUStallReadAR, SIGNAL, lsu_stall_read_ar, "lsu_stall_read_ar", LSUState, "  LSU读请求状态") \
    X(LSUStallReadR, SIGNAL, lsu_stall_read_r, "lsu_stall_read_r", LSUState, "  LSU读响应状态") \
    X(LSUStallWriteRequest, SIGNAL, lsu_stall_write_req, "lsu_stall_write_req", LSUState, "  写缓冲无空位") \
    X(LSUStallWriteB, SIGNAL, lsu_stall_write_b, "lsu_stall_write_b", LSUState, "  写响应在途(可后台重叠)") \
    X(ICacheHit, SIGNAL, icache_hit, "icache_hit", ICache, "  命中") \
    X(ICacheMiss, SIGNAL, icache_miss, "icache_miss", ICache, "  缺失") \
    X(IDUStallRaw, SIGNAL, idu_stall_raw, "idu_stall_raw", IDU, "RAW阻塞合计") \
    X(IDUStallRawLoadUse, SIGNAL, idu_stall_raw_loaduse, "idu_stall_raw_loaduse", IDU, "  load-use(等LSU数据,转发无法消除)") \
    X(IDUStallRawALU, SIGNAL, idu_stall_raw_alu, "idu_stall_raw_alu", IDU, "  非load的未就绪依赖(其它写者)") \
    X(EXUIdleNoInput, SIGNAL, exu_idle_noinput, "exu_idle_noinput", EXU, "EXU空转无输入(上游供给不足)") \
    X(TrapCount, SIGNAL, trap_valid, "trap_count", Trap, "异常/中断提交") \
    X(MemWaitSlot, SIGNAL, mem_waitslot, "mem_waitslot", EXU, "EX/MEM等待槽占用(5级拆分买到的访存重叠)") \
    X(BTBHit, SIGNAL, btb_hit, "btb_hit", BranchPrediction, "BTB命中") \
    X(BTBMiss, SIGNAL, btb_miss, "btb_miss", BranchPrediction, "BTB缺失") \
    X(JALBTBHit, SIGNAL, jal_btb_hit, "jal_btb_hit", BranchPrediction, "  JAL-BTB命中") \
    X(RASHit, SIGNAL, ras_hit, "ras_hit", BranchPrediction, "  RAS命中") \
    X(BranchMispredict, SIGNAL, branch_mispredict, "branch_mispredict", BranchPrediction, "  分支/跳转误预测") \
    X(AXIReadAddress, SIGNAL, axi_ar, "axi_ar", AXI, "AR") \
    X(AXIWriteAddress, SIGNAL, axi_aw, "axi_aw", AXI, "AW") \
    X(AXIReadData, SIGNAL, axi_r, "axi_r", AXI, "R") \
    X(AXIWriteData, SIGNAL, axi_w, "axi_w", AXI, "W") \
    X(AXIWriteResponse, SIGNAL, axi_b, "axi_b", AXI, "B") \
    X(LoadOperation, SIGNAL, load_op, "load_op", InstructionMix, "load") \
    X(StoreOperation, SIGNAL, store_op, "store_op", InstructionMix, "store") \
    X(BranchTaken, SIGNAL, branch_taken, "branch_taken", BranchPrediction, "taken") \
    X(BranchNotTaken, SIGNAL, branch_not_taken, "branch_not_taken", BranchPrediction, "not-taken") \
    X(FenceOperation, SIGNAL, fence_op, "fence_op", InstructionMix, "fence") \
    X(SystemOperation, SIGNAL, system_op, "system_op", InstructionMix, "system") \
    X(ICacheRefill, SIGNAL, icache_refill, "icache_refill", CacheDetail, "ICache") \
    X(TimerIRQ, SIGNAL, timer_irq, "timer_irq", Interrupt, "timer") \
    X(ExternalIRQ, SIGNAL, external_irq, "external_irq", Interrupt, "external") \
    X(InterruptTaken, SIGNAL, interrupt_taken, "interrupt_taken", Interrupt, "  实际进入中断") \
    X(WriteBufferFull, SIGNAL, wbuf_full, "wbuf_full", WriteBuffer, "无空位") \
    X(WriteBufferDrain, SIGNAL, wbuf_drain, "wbuf_drain", WriteBuffer, "排空") \
    X(CSRRead, SIGNAL, csr_read, "csr_read", CSR, "CSR") \
    X(CSRWrite, SIGNAL, csr_write, "csr_write", CSR, "CSR写") \
    X(RASMiss, SIGNAL, ras_miss, "ras_miss", BranchPrediction, "  RAS缺失") \
    X(RedirectBranch, SIGNAL, redirect_branch, "redirect_branch", BranchPrediction, "重定向branch") \
    X(RedirectFenceI, SIGNAL, redirect_fence_i, "redirect_fence_i", BranchPrediction, "重定向fence.i") \
    X(RedirectTrap, SIGNAL, redirect_trap, "redirect_trap", BranchPrediction, "重定向trap") \
    X(RedirectMRET, SIGNAL, redirect_mret, "redirect_mret", BranchPrediction, "重定向mret") \
    X(IllegalInstruction, SIGNAL, illegal_inst, "illegal_inst", InstructionMix, "  非法指令") \
    X(AXIStallCycle, SIGNAL, axi_stall, "axi_stall_cycle", AXI, "stall") \
    X(AXIError, SIGNAL, axi_error, "axi_error", AXI, "error") \
    X(CSRIllegal, SIGNAL, csr_illegal, "csr_illegal", CSR, "CSR 非法") \
    X(PLICClaim, SIGNAL, plic_claim, "plic_claim", Interrupt, "PLIC claim") \
    X(PLICComplete, SIGNAL, plic_complete, "plic_complete", Interrupt, "PLIC_complete") \
    X(FlushCycle, SIGNAL, flush_cycle, "flush_cycle", InstructionMix, "  流水线冲刷周期") \
    X(UncachedAccess, SIGNAL, uncached_access, "uncached_access", CacheDetail, "  非缓存/MMIO完成访问") \
    X(WriteBufferOccupancyCycle, SIGNAL, wbuf_count, "wbuf_occupancy_cycle", WriteBuffer, "  平均占用") \
    X(ICacheLineFill, SIGNAL, icache_line_fill, "icache_line_fill", CacheDetail, "ICache行填充") \
    X(InterruptPendingCycle, SIGNAL, irq_pending, "interrupt_pending_cycle", Interrupt, "  pending周期") \
    X(InterruptLatencyCycle, LATENCY, 0, "interrupt_latency_cycle", Interrupt, "平均/最大 pending→trap 延迟") \
    X(InterruptLatencyMax, LATENCY, 0, "interrupt_latency_max", Interrupt, "最大 pending→trap 延迟") \
    X(InterruptLatencyCount, LATENCY, 0, "interrupt_latency_count", Interrupt, "pending→trap 延迟样本数") \
    X(WFIInstruction, SIGNAL, wfi_inst, "wfi_inst", InstructionMix, "  WFI 指令(按NOP执行)") \
    X(IssueOccupancyCycle, SIGNAL, issue_occupancy, "issue_occupancy_cycle", QueueBubble, "  EXU输入槽占用率") \
    X(RetireOccupancyCycle, SIGNAL, retire_occupancy, "retire_occupancy_cycle", QueueBubble, "  EXU输出/退休槽占用率") \
    X(BubbleCycle, SIGNAL, bubble_cycle, "bubble_cycle", QueueBubble, "  EXU输入气泡占比")

export enum class CounterId : std::size_t
{
#define NPC_PERF_COUNTER_ID(Id, Kind, ...) Id,
    NPC_PERF_COUNTERS(NPC_PERF_COUNTER_ID)
#undef NPC_PERF_COUNTER_ID
    Count,
};

export inline constexpr std::size_t CounterCount{
    static_cast<std::size_t>(CounterId::Count)};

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
    {.SampleKind = CounterSampleKind::Signal, \
     .Id = CounterId::Counter, \
     .Sample = &npc::perf::SampleField<&PerfSignals::Member>, \
     .EventBit = 0U, \
     .Name = CounterName, \
     .Group = PrintGroup::GroupToken, \
     .PrintLabel = Label},
#define NPC_PERF_DESCRIPTOR_DERIVED(Counter, SampleName, CounterName, GroupToken, Label) \
    {.SampleKind = CounterSampleKind::Signal, \
     .Id = CounterId::Counter, \
     .Sample = &npc::perf::Sample_##SampleName, \
     .EventBit = 0U, \
     .Name = CounterName, \
     .Group = PrintGroup::GroupToken, \
     .PrintLabel = Label},
#define NPC_PERF_DESCRIPTOR_EVENT(Counter, Event, CounterName, GroupToken, Label) \
    {.SampleKind = CounterSampleKind::EventClassified, \
     .Id = CounterId::Counter, \
     .Sample = nullptr, \
     .EventBit = Event, \
     .Name = CounterName, \
     .Group = PrintGroup::GroupToken, \
     .PrintLabel = Label},
#define NPC_PERF_DESCRIPTOR_LATENCY(Counter, Unused, CounterName, GroupToken, Label) \
    {.SampleKind = CounterSampleKind::InterruptLatency, \
     .Id = CounterId::Counter, \
     .Sample = nullptr, \
     .EventBit = 0U, \
     .Name = CounterName, \
     .Group = PrintGroup::GroupToken, \
     .PrintLabel = Label},

export inline constexpr CounterDescriptor CounterDescriptors[]{
#define NPC_PERF_COUNTER_ENTRY(Id, Kind, ...) NPC_PERF_DESCRIPTOR_##Kind(Id, __VA_ARGS__)
    NPC_PERF_COUNTERS(NPC_PERF_COUNTER_ENTRY)
#undef NPC_PERF_COUNTER_ENTRY
};

#undef NPC_PERF_DESCRIPTOR_SIGNAL
#undef NPC_PERF_DESCRIPTOR_DERIVED
#undef NPC_PERF_DESCRIPTOR_EVENT
#undef NPC_PERF_DESCRIPTOR_LATENCY
#undef NPC_PERF_COUNTERS

export inline constexpr std::size_t CounterDescriptorCount{
    std::size(CounterDescriptors)};

static_assert(CounterDescriptorCount == CounterCount,
              "descriptor table and CounterId must come from the same data");

consteval bool DescriptorIdsMatchIndex() noexcept
{
    for (std::size_t index{0}; index < CounterDescriptorCount; ++index)
    {
        if (CounterDescriptors[index].Id != static_cast<CounterId>(index))
            return false;
    }
    return true;
}

static_assert(DescriptorIdsMatchIndex(),
              "descriptor order must match CounterId array order");

export constexpr const CounterDescriptor &CounterDescriptorFor(
    CounterId Id) noexcept
{
    return CounterDescriptors[static_cast<std::size_t>(Id)];
}
}
