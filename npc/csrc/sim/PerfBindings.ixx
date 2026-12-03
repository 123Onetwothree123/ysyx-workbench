// 性能信号采样与 Kconfig 使能绑定。
//
// JSON 数据源只保存 key；所有 C++ 表达式集中在本次手写模块。新增信号时：
//   1. 在 params/perf/signals.json 增加数据条目；
//   2. 若为 port，无需改本文件；若为 special，补 ReadSpecial_<key>；
//   3. 新 sample key 在本文件补 Sample_<key>。
export module npc.PerfBindings;
import std;
import npc.NPCConfig;
import npc.PerfSignals;

namespace npc::perf
{
// 普通 bool 信号：逐拍只看 0/1。
export inline std::size_t Sample_ifu_fetch(const PerfSignals &signals) noexcept
{
    return signals.ifu_fetch ? 1U : 0U;
}
export inline std::size_t Sample_exu_done(const PerfSignals &signals) noexcept
{
    return signals.exu_done ? 1U : 0U;
}
export inline std::size_t Sample_lsu_load(const PerfSignals &signals) noexcept
{
    return signals.lsu_load ? 1U : 0U;
}
export inline std::size_t Sample_lsu_store(const PerfSignals &signals) noexcept
{
    return signals.lsu_store ? 1U : 0U;
}
export inline std::size_t Sample_mdu_req(const PerfSignals &signals) noexcept
{
    return signals.mdu_req ? 1U : 0U;
}
export inline std::size_t Sample_mdu_done(const PerfSignals &signals) noexcept
{
    return signals.mdu_done ? 1U : 0U;
}
export inline std::size_t Sample_mdu_op(const PerfSignals &signals) noexcept
{
    return signals.mdu_op;
}
export inline std::size_t Sample_exu_event_kind(const PerfSignals &signals) noexcept
{
    return signals.exu_event_kind;
}
export inline std::size_t Sample_ifu_stall_redirect(const PerfSignals &signals) noexcept
{
    return signals.ifu_stall_redirect ? 1U : 0U;
}
export inline std::size_t Sample_mdu_active(const PerfSignals &signals) noexcept
{
    return signals.mdu_active ? 1U : 0U;
}
export inline std::size_t Sample_mdu_wait(const PerfSignals &signals) noexcept
{
    return signals.mdu_wait ? 1U : 0U;
}
export inline std::size_t Sample_ifu_stall_pipeline(const PerfSignals &signals) noexcept
{
    return signals.ifu_stall_pipeline ? 1U : 0U;
}
export inline std::size_t Sample_ifu_stall_axi(const PerfSignals &signals) noexcept
{
    return signals.ifu_stall_axi ? 1U : 0U;
}
export inline std::size_t Sample_ifu_stall_ar(const PerfSignals &signals) noexcept
{
    return signals.ifu_stall_ar ? 1U : 0U;
}
export inline std::size_t Sample_ifu_stall_r(const PerfSignals &signals) noexcept
{
    return signals.ifu_stall_r ? 1U : 0U;
}
export inline std::size_t Sample_ifu_stall_idle(const PerfSignals &signals) noexcept
{
    return signals.ifu_stall_idle ? 1U : 0U;
}
export inline std::size_t Sample_execution_active(const PerfSignals &signals) noexcept
{
    return signals.execution_active ? 1U : 0U;
}
export inline std::size_t Sample_exu_stall_lsu(const PerfSignals &signals) noexcept
{
    return signals.exu_stall_lsu ? 1U : 0U;
}
export inline std::size_t Sample_mem_waitslot(const PerfSignals &signals) noexcept
{
    return signals.mem_waitslot ? 1U : 0U;
}
export inline std::size_t Sample_alu_op(const PerfSignals &signals) noexcept
{
    return signals.alu_op ? 1U : 0U;
}
export inline std::size_t Sample_mem_op(const PerfSignals &signals) noexcept
{
    return signals.mem_op ? 1U : 0U;
}
export inline std::size_t Sample_csr_op(const PerfSignals &signals) noexcept
{
    return signals.csr_op ? 1U : 0U;
}
export inline std::size_t Sample_branch_op(const PerfSignals &signals) noexcept
{
    return signals.branch_op ? 1U : 0U;
}
export inline std::size_t Sample_lsu_active(const PerfSignals &signals) noexcept
{
    return signals.lsu_active ? 1U : 0U;
}
export inline std::size_t Sample_lsu_load_active(const PerfSignals &signals) noexcept
{
    return signals.lsu_load_active ? 1U : 0U;
}
export inline std::size_t Sample_lsu_store_active(const PerfSignals &signals) noexcept
{
    return signals.lsu_store_active ? 1U : 0U;
}
export inline std::size_t Sample_lsu_stall_read_ar(const PerfSignals &signals) noexcept
{
    return signals.lsu_stall_read_ar ? 1U : 0U;
}
export inline std::size_t Sample_lsu_stall_read_r(const PerfSignals &signals) noexcept
{
    return signals.lsu_stall_read_r ? 1U : 0U;
}
export inline std::size_t Sample_lsu_stall_write_req(const PerfSignals &signals) noexcept
{
    return signals.lsu_stall_write_req ? 1U : 0U;
}
export inline std::size_t Sample_lsu_stall_write_b(const PerfSignals &signals) noexcept
{
    return signals.lsu_stall_write_b ? 1U : 0U;
}
export inline std::size_t Sample_icache_hit(const PerfSignals &signals) noexcept
{
    return signals.icache_hit ? 1U : 0U;
}
export inline std::size_t Sample_icache_miss(const PerfSignals &signals) noexcept
{
    return signals.icache_miss ? 1U : 0U;
}
export inline std::size_t Sample_dcache_hit(const PerfSignals &signals) noexcept
{
    return signals.dcache_hit ? 1U : 0U;
}
export inline std::size_t Sample_dcache_miss(const PerfSignals &signals) noexcept
{
    return signals.dcache_miss ? 1U : 0U;
}
export inline std::size_t Sample_dcache_refill_req(const PerfSignals &signals) noexcept
{
    return signals.dcache_refill_req ? 1U : 0U;
}
export inline std::size_t Sample_dcache_refill_resp(const PerfSignals &signals) noexcept
{
    return signals.dcache_refill_resp ? 1U : 0U;
}
export inline std::size_t Sample_idu_stall_raw(const PerfSignals &signals) noexcept
{
    return signals.idu_stall_raw ? 1U : 0U;
}
export inline std::size_t Sample_idu_stall_raw_loaduse(const PerfSignals &signals) noexcept
{
    return signals.idu_stall_raw_loaduse ? 1U : 0U;
}
export inline std::size_t Sample_idu_stall_raw_alu(const PerfSignals &signals) noexcept
{
    return signals.idu_stall_raw_alu ? 1U : 0U;
}
export inline std::size_t Sample_exu_idle_noinput(const PerfSignals &signals) noexcept
{
    return signals.exu_idle_noinput ? 1U : 0U;
}
export inline std::size_t Sample_trap_valid(const PerfSignals &signals) noexcept
{
    return signals.trap_valid ? 1U : 0U;
}
export inline std::size_t Sample_btb_hit(const PerfSignals &signals) noexcept
{
    return signals.btb_hit ? 1U : 0U;
}
export inline std::size_t Sample_btb_miss(const PerfSignals &signals) noexcept
{
    return signals.btb_miss ? 1U : 0U;
}
export inline std::size_t Sample_jal_btb_hit(const PerfSignals &signals) noexcept
{
    return signals.jal_btb_hit ? 1U : 0U;
}
export inline std::size_t Sample_ras_hit(const PerfSignals &signals) noexcept
{
    return signals.ras_hit ? 1U : 0U;
}
export inline std::size_t Sample_branch_mispredict(const PerfSignals &signals) noexcept
{
    return signals.branch_mispredict ? 1U : 0U;
}
export inline std::size_t Sample_itlb_hit(const PerfSignals &signals) noexcept
{
    return signals.itlb_hit ? 1U : 0U;
}
export inline std::size_t Sample_itlb_miss(const PerfSignals &signals) noexcept
{
    return signals.itlb_miss ? 1U : 0U;
}
export inline std::size_t Sample_dtlb_hit(const PerfSignals &signals) noexcept
{
    return signals.dtlb_hit ? 1U : 0U;
}
export inline std::size_t Sample_dtlb_miss(const PerfSignals &signals) noexcept
{
    return signals.dtlb_miss ? 1U : 0U;
}
export inline std::size_t Sample_tlb_refill(const PerfSignals &signals) noexcept
{
    return signals.tlb_refill ? 1U : 0U;
}
export inline std::size_t Sample_fpu_req(const PerfSignals &signals) noexcept
{
    return signals.fpu_req ? 1U : 0U;
}
export inline std::size_t Sample_fpu_done(const PerfSignals &signals) noexcept
{
    return signals.fpu_done ? 1U : 0U;
}
export inline std::size_t Sample_axi_ar(const PerfSignals &signals) noexcept
{
    return signals.axi_ar ? 1U : 0U;
}
export inline std::size_t Sample_axi_aw(const PerfSignals &signals) noexcept
{
    return signals.axi_aw ? 1U : 0U;
}
export inline std::size_t Sample_axi_r(const PerfSignals &signals) noexcept
{
    return signals.axi_r ? 1U : 0U;
}
export inline std::size_t Sample_axi_w(const PerfSignals &signals) noexcept
{
    return signals.axi_w ? 1U : 0U;
}
export inline std::size_t Sample_axi_b(const PerfSignals &signals) noexcept
{
    return signals.axi_b ? 1U : 0U;
}
export inline std::size_t Sample_load_op(const PerfSignals &signals) noexcept
{
    return signals.load_op ? 1U : 0U;
}
export inline std::size_t Sample_store_op(const PerfSignals &signals) noexcept
{
    return signals.store_op ? 1U : 0U;
}
export inline std::size_t Sample_amo_op(const PerfSignals &signals) noexcept
{
    return signals.amo_op ? 1U : 0U;
}
export inline std::size_t Sample_branch_taken(const PerfSignals &signals) noexcept
{
    return signals.branch_taken ? 1U : 0U;
}
export inline std::size_t Sample_branch_not_taken(const PerfSignals &signals) noexcept
{
    return signals.branch_not_taken ? 1U : 0U;
}
export inline std::size_t Sample_tlb_flush(const PerfSignals &signals) noexcept
{
    return signals.tlb_flush ? 1U : 0U;
}
export inline std::size_t Sample_fpu_active(const PerfSignals &signals) noexcept
{
    return signals.fpu_active ? 1U : 0U;
}
export inline std::size_t Sample_fence_op(const PerfSignals &signals) noexcept
{
    return signals.fence_op ? 1U : 0U;
}
export inline std::size_t Sample_rvc_inst(const PerfSignals &signals) noexcept
{
    return signals.rvc_inst ? 1U : 0U;
}
export inline std::size_t Sample_system_op(const PerfSignals &signals) noexcept
{
    return signals.system_op ? 1U : 0U;
}
export inline std::size_t Sample_icache_refill(const PerfSignals &signals) noexcept
{
    return signals.icache_refill ? 1U : 0U;
}
export inline std::size_t Sample_dcache_refill(const PerfSignals &signals) noexcept
{
    return signals.dcache_refill ? 1U : 0U;
}
export inline std::size_t Sample_timer_irq(const PerfSignals &signals) noexcept
{
    return signals.timer_irq ? 1U : 0U;
}
export inline std::size_t Sample_external_irq(const PerfSignals &signals) noexcept
{
    return signals.external_irq ? 1U : 0U;
}
export inline std::size_t Sample_interrupt_taken(const PerfSignals &signals) noexcept
{
    return signals.interrupt_taken ? 1U : 0U;
}
export inline std::size_t Sample_wbuf_full(const PerfSignals &signals) noexcept
{
    return signals.wbuf_full ? 1U : 0U;
}
export inline std::size_t Sample_wbuf_drain(const PerfSignals &signals) noexcept
{
    return signals.wbuf_drain ? 1U : 0U;
}
export inline std::size_t Sample_csr_read(const PerfSignals &signals) noexcept
{
    return signals.csr_read ? 1U : 0U;
}
export inline std::size_t Sample_csr_write(const PerfSignals &signals) noexcept
{
    return signals.csr_write ? 1U : 0U;
}
export inline std::size_t Sample_mul_active(const PerfSignals &signals) noexcept
{
    return signals.mul_active ? 1U : 0U;
}
export inline std::size_t Sample_div_active(const PerfSignals &signals) noexcept
{
    return signals.div_active ? 1U : 0U;
}
export inline std::size_t Sample_ptw_walk(const PerfSignals &signals) noexcept
{
    return signals.ptw_walk ? 1U : 0U;
}
export inline std::size_t Sample_ptw_walk_cycle(const PerfSignals &signals) noexcept
{
    return signals.ptw_walk_cycle ? 1U : 0U;
}
export inline std::size_t Sample_page_fault(const PerfSignals &signals) noexcept
{
    return signals.page_fault ? 1U : 0U;
}
export inline std::size_t Sample_ras_miss(const PerfSignals &signals) noexcept
{
    return signals.ras_miss ? 1U : 0U;
}
export inline std::size_t Sample_redirect_branch(const PerfSignals &signals) noexcept
{
    return signals.redirect_branch ? 1U : 0U;
}
export inline std::size_t Sample_redirect_fence_i(const PerfSignals &signals) noexcept
{
    return signals.redirect_fence_i ? 1U : 0U;
}
export inline std::size_t Sample_redirect_trap(const PerfSignals &signals) noexcept
{
    return signals.redirect_trap ? 1U : 0U;
}
export inline std::size_t Sample_redirect_mret(const PerfSignals &signals) noexcept
{
    return signals.redirect_mret ? 1U : 0U;
}
export inline std::size_t Sample_fpu_stall(const PerfSignals &signals) noexcept
{
    return signals.fpu_stall ? 1U : 0U;
}
export inline std::size_t Sample_illegal_inst(const PerfSignals &signals) noexcept
{
    return signals.illegal_inst ? 1U : 0U;
}
export inline std::size_t Sample_axi_stall(const PerfSignals &signals) noexcept
{
    return signals.axi_stall ? 1U : 0U;
}
export inline std::size_t Sample_axi_error(const PerfSignals &signals) noexcept
{
    return signals.axi_error ? 1U : 0U;
}
export inline std::size_t Sample_fpu_divsqrt(const PerfSignals &signals) noexcept
{
    return signals.fpu_divsqrt ? 1U : 0U;
}
export inline std::size_t Sample_fpu_fma(const PerfSignals &signals) noexcept
{
    return signals.fpu_fma ? 1U : 0U;
}
export inline std::size_t Sample_fpu_exception(const PerfSignals &signals) noexcept
{
    return signals.fpu_exception ? 1U : 0U;
}
export inline std::size_t Sample_csr_illegal(const PerfSignals &signals) noexcept
{
    return signals.csr_illegal ? 1U : 0U;
}
export inline std::size_t Sample_plic_claim(const PerfSignals &signals) noexcept
{
    return signals.plic_claim ? 1U : 0U;
}
export inline std::size_t Sample_plic_complete(const PerfSignals &signals) noexcept
{
    return signals.plic_complete ? 1U : 0U;
}
export inline std::size_t Sample_flush_cycle(const PerfSignals &signals) noexcept
{
    return signals.flush_cycle ? 1U : 0U;
}
export inline std::size_t Sample_uncached_access(const PerfSignals &signals) noexcept
{
    return signals.uncached_access ? 1U : 0U;
}
export inline std::size_t Sample_wbuf_count(const PerfSignals &signals) noexcept
{
    return signals.wbuf_count;
}
export inline std::size_t Sample_tlb_superpage_hit(const PerfSignals &signals) noexcept
{
    return signals.tlb_superpage_hit ? 1U : 0U;
}
export inline std::size_t Sample_tlb_asid_hit(const PerfSignals &signals) noexcept
{
    return signals.tlb_asid_hit ? 1U : 0U;
}
export inline std::size_t Sample_icache_line_fill(const PerfSignals &signals) noexcept
{
    return signals.icache_line_fill ? 1U : 0U;
}
export inline std::size_t Sample_dcache_line_fill(const PerfSignals &signals) noexcept
{
    return signals.dcache_line_fill ? 1U : 0U;
}
export inline std::size_t Sample_dcache_writeback(const PerfSignals &signals) noexcept
{
    return signals.dcache_writeback ? 1U : 0U;
}
export inline std::size_t Sample_irq_pending(const PerfSignals &signals) noexcept
{
    return signals.irq_pending ? 1U : 0U;
}
export inline std::size_t Sample_wfi_inst(const PerfSignals &signals) noexcept
{
    return signals.wfi_inst ? 1U : 0U;
}
export inline std::size_t Sample_issue_occupancy(const PerfSignals &signals) noexcept
{
    return signals.issue_occupancy ? 1U : 0U;
}
export inline std::size_t Sample_retire_occupancy(const PerfSignals &signals) noexcept
{
    return signals.retire_occupancy ? 1U : 0U;
}
export inline std::size_t Sample_bubble_cycle(const PerfSignals &signals) noexcept
{
    return signals.bubble_cycle ? 1U : 0U;
}
export inline std::size_t Sample_div_done(const PerfSignals &signals) noexcept
{
    return signals.div_done ? 1U : 0U;
}
export inline std::size_t Sample_div_iterations(const PerfSignals &signals) noexcept
{
    return signals.div_iterations;
}
export inline std::size_t Sample_div_early_out(const PerfSignals &signals) noexcept
{
    return signals.div_early_out ? 1U : 0U;
}

// 派生采样：把旧 X-Macro 表中的组合表达式原样保留在这里，JSON 只引用 key。
export inline std::size_t Sample_MduMul(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 0U ? 1U : 0U;
}
export inline std::size_t Sample_MduMulh(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 1U ? 1U : 0U;
}
export inline std::size_t Sample_MduMulhsu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 2U ? 1U : 0U;
}
export inline std::size_t Sample_MduMulhu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 3U ? 1U : 0U;
}
export inline std::size_t Sample_MduDiv(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 4U ? 1U : 0U;
}
export inline std::size_t Sample_MduDivu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 5U ? 1U : 0U;
}
export inline std::size_t Sample_MduRem(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 6U ? 1U : 0U;
}
export inline std::size_t Sample_MduRemu(const PerfSignals &s) noexcept
{
    return s.mdu_done && s.mdu_op == 7U ? 1U : 0U;
}
// 类型活跃周期再排除 MDU 在途周期。
export inline std::size_t Sample_AluActive(const PerfSignals &s) noexcept
{
    return s.execution_active &&
                   (!PerfDicArchCounterMduActive || !s.mdu_active) &&
                   s.alu_op
               ? 1U
               : 0U;
}
export inline std::size_t Sample_MemActive(const PerfSignals &s) noexcept
{
    return s.execution_active &&
                   (!PerfDicArchCounterMduActive || !s.mdu_active) &&
                   s.mem_op
               ? 1U
               : 0U;
}
export inline std::size_t Sample_CSRActive(const PerfSignals &s) noexcept
{
    return s.execution_active &&
                   (!PerfDicArchCounterMduActive || !s.mdu_active) &&
                   s.csr_op
               ? 1U
               : 0U;
}
export inline std::size_t Sample_BranchActive(const PerfSignals &s) noexcept
{
    return s.execution_active &&
                   (!PerfDicArchCounterMduActive || !s.mdu_active) &&
                   s.branch_op
               ? 1U
               : 0U;
}
export inline std::size_t Sample_DivIterations(const PerfSignals &s) noexcept
{
    return s.div_done ? s.div_iterations : 0U;
}
export inline std::size_t Sample_DivEarlyOut(const PerfSignals &s) noexcept
{
    return s.div_done && s.div_early_out ? 1U : 0U;
}

// Kconfig 使能绑定：MDU 的乘法/除法子计数器同时受“完成”和“操作类型”开关控制。
export inline constexpr bool Enabled_MduDoneAndOp =
    PerfDicArchCounterMduDone && PerfDicArchCounterMduOp;

// 非 perf_ 端口或需要条件表达式的信号。Top 是 Verilator 顶层类型，
// 通过模板保持与 DUT 的编译期端口检测一致。
export template <typename Top>
unsigned ReadSpecial_exu_event_kind(const Top &dut) noexcept
{
    return npc::HasDicArchCounter
               ? static_cast<unsigned>(dut->perf_exu_event_kind)
               : 0U;
}
}
