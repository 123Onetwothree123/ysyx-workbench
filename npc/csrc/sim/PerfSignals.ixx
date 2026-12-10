// 固定性能信号表（手写维护，单一来源）。
// 每项同时生成 PerfSignals 字段和 RTL 端口绑定；构建链不依赖 JSON/PerfGen。

export module npc.PerfSignals;

#define NPC_PERF_SIGNALS_PRE(X) \
    X(ifu_fetch, bool, perf_ifu_fetch) \
    X(exu_done, bool, perf_exu_done) \
    X(lsu_load, bool, perf_lsu_load) \
    X(lsu_store, bool, perf_lsu_store) \
    X(exu_event_kind, unsigned, perf_exu_event_kind) \
    X(ifu_stall_redirect, bool, perf_ifu_stall_redirect)

#define NPC_PERF_SIGNALS_POST(X) \
    X(ifu_stall_pipeline, bool, perf_ifu_stall_pipeline) \
    X(ifu_stall_axi, bool, perf_ifu_stall_axi) \
    X(ifu_stall_ar, bool, perf_ifu_stall_ar) \
    X(ifu_stall_r, bool, perf_ifu_stall_r) \
    X(ifu_stall_idle, bool, perf_ifu_stall_idle) \
    X(execution_active, bool, perf_execution_active) \
    X(exu_stall_lsu, bool, perf_exu_stall_lsu) \
    X(mem_waitslot, bool, perf_mem_waitslot) \
    X(alu_op, bool, perf_alu_op) \
    X(mem_op, bool, perf_mem_op) \
    X(csr_op, bool, perf_csr_op) \
    X(branch_op, bool, perf_branch_op) \
    X(lsu_active, bool, perf_lsu_active) \
    X(lsu_load_active, bool, perf_lsu_load_active) \
    X(lsu_store_active, bool, perf_lsu_store_active) \
    X(lsu_stall_read_ar, bool, perf_lsu_stall_read_ar) \
    X(lsu_stall_read_r, bool, perf_lsu_stall_read_r) \
    X(lsu_stall_write_req, bool, perf_lsu_stall_write_req) \
    X(lsu_stall_write_b, bool, perf_lsu_stall_write_b) \
    X(icache_hit, bool, perf_icache_hit) \
    X(icache_miss, bool, perf_icache_miss) \
    X(idu_stall_raw, bool, perf_idu_stall_raw) \
    X(idu_stall_raw_loaduse, bool, perf_idu_stall_raw_loaduse) \
    X(idu_stall_raw_alu, bool, perf_idu_stall_raw_alu) \
    X(exu_idle_noinput, bool, perf_exu_idle_noinput) \
    X(trap_valid, bool, debug_trap_valid) \
    X(btb_hit, bool, perf_btb_hit) \
    X(btb_miss, bool, perf_btb_miss) \
    X(jal_btb_hit, bool, perf_jal_btb_hit) \
    X(ras_hit, bool, perf_ras_hit) \
    X(branch_mispredict, bool, perf_branch_mispredict) \
    X(axi_ar, bool, perf_axi_ar) \
    X(axi_aw, bool, perf_axi_aw) \
    X(axi_r, bool, perf_axi_r) \
    X(axi_w, bool, perf_axi_w) \
    X(axi_b, bool, perf_axi_b) \
    X(load_op, bool, perf_load_op) \
    X(store_op, bool, perf_store_op) \
    X(branch_taken, bool, perf_branch_taken) \
    X(branch_not_taken, bool, perf_branch_not_taken) \
    X(fence_op, bool, perf_fence_op) \
    X(system_op, bool, perf_system_op) \
    X(icache_refill, bool, perf_icache_refill) \
    X(timer_irq, bool, perf_timer_irq) \
    X(external_irq, bool, perf_external_irq) \
    X(interrupt_taken, bool, perf_interrupt_taken) \
    X(wbuf_full, bool, perf_wbuf_full) \
    X(wbuf_drain, bool, perf_wbuf_drain) \
    X(csr_read, bool, perf_csr_read) \
    X(csr_write, bool, perf_csr_write) \
    X(ras_miss, bool, perf_ras_miss) \
    X(redirect_branch, bool, perf_redirect_branch) \
    X(redirect_fence_i, bool, perf_redirect_fence_i) \
    X(redirect_trap, bool, perf_redirect_trap) \
    X(redirect_mret, bool, perf_redirect_mret) \
    X(illegal_inst, bool, perf_illegal_inst) \
    X(axi_stall, bool, perf_axi_stall) \
    X(axi_error, bool, perf_axi_error) \
    X(csr_illegal, bool, perf_csr_illegal) \
    X(plic_claim, bool, perf_plic_claim) \
    X(plic_complete, bool, perf_plic_complete) \
    X(flush_cycle, bool, perf_flush_cycle) \
    X(uncached_access, bool, perf_uncached_access) \
    X(wbuf_count, unsigned, perf_wbuf_count) \
    X(icache_line_fill, bool, perf_icache_line_fill) \
    X(irq_pending, bool, perf_irq_pending) \
    X(wfi_inst, bool, perf_wfi_inst) \
    X(issue_occupancy, bool, perf_issue_occupancy) \
    X(retire_occupancy, bool, perf_retire_occupancy) \
    X(bubble_cycle, bool, perf_bubble_cycle)

namespace npc
{
export struct PerfSignals
{
#define NPC_PERF_SIGNAL_FIELD(Field, Type, Port) Type Field{};
    NPC_PERF_SIGNALS_PRE(NPC_PERF_SIGNAL_FIELD)
    NPC_PERF_SIGNALS_POST(NPC_PERF_SIGNAL_FIELD)
#undef NPC_PERF_SIGNAL_FIELD
};

export template <typename Top>
void FillPerfSignalsPre(const Top &dut, PerfSignals &signals)
{
#define NPC_PERF_SIGNAL_FILL(Field, Type, Port) \
    signals.Field = static_cast<Type>(dut->Port);
    NPC_PERF_SIGNALS_PRE(NPC_PERF_SIGNAL_FILL)
#undef NPC_PERF_SIGNAL_FILL
}

export template <typename Top>
void FillPerfSignalsPost(const Top &dut, PerfSignals &signals)
{
#define NPC_PERF_SIGNAL_FILL(Field, Type, Port) \
    signals.Field = static_cast<Type>(dut->Port);
    NPC_PERF_SIGNALS_POST(NPC_PERF_SIGNAL_FILL)
#undef NPC_PERF_SIGNAL_FILL
}
}

#undef NPC_PERF_SIGNALS_PRE
#undef NPC_PERF_SIGNALS_POST
