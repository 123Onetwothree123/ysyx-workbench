// 固定性能信号表（手写维护）。
// 直接修改本文件；构建链不依赖 JSON/PerfGen。

export module npc.PerfSignals;

namespace npc
{
export struct PerfSignals
{
    bool ifu_fetch{};
    bool exu_done{};
    bool lsu_load{};
    bool lsu_store{};
    unsigned exu_event_kind{};
    bool ifu_stall_redirect{};
    bool ifu_stall_pipeline{};
    bool ifu_stall_axi{};
    bool ifu_stall_ar{};
    bool ifu_stall_r{};
    bool ifu_stall_idle{};
    bool execution_active{};
    bool exu_stall_lsu{};
    bool mem_waitslot{};
    bool alu_op{};
    bool mem_op{};
    bool csr_op{};
    bool branch_op{};
    bool lsu_active{};
    bool lsu_load_active{};
    bool lsu_store_active{};
    bool lsu_stall_read_ar{};
    bool lsu_stall_read_r{};
    bool lsu_stall_write_req{};
    bool lsu_stall_write_b{};
    bool icache_hit{};
    bool icache_miss{};
    bool idu_stall_raw{};
    bool idu_stall_raw_loaduse{};
    bool idu_stall_raw_alu{};
    bool exu_idle_noinput{};
    bool trap_valid{};
    bool btb_hit{};
    bool btb_miss{};
    bool jal_btb_hit{};
    bool ras_hit{};
    bool branch_mispredict{};
    bool axi_ar{};
    bool axi_aw{};
    bool axi_r{};
    bool axi_w{};
    bool axi_b{};
    bool load_op{};
    bool store_op{};
    bool branch_taken{};
    bool branch_not_taken{};
    bool fence_op{};
    bool system_op{};
    bool icache_refill{};
    bool timer_irq{};
    bool external_irq{};
    bool interrupt_taken{};
    bool wbuf_full{};
    bool wbuf_drain{};
    bool csr_read{};
    bool csr_write{};
    bool ras_miss{};
    bool redirect_branch{};
    bool redirect_fence_i{};
    bool redirect_trap{};
    bool redirect_mret{};
    bool illegal_inst{};
    bool axi_stall{};
    bool axi_error{};
    bool csr_illegal{};
    bool plic_claim{};
    bool plic_complete{};
    bool flush_cycle{};
    bool uncached_access{};
    unsigned wbuf_count{};
    bool icache_line_fill{};
    bool irq_pending{};
    bool wfi_inst{};
    bool issue_occupancy{};
    bool retire_occupancy{};
    bool bubble_cycle{};
};
}
