// 固定性能信号表（手写维护，单一来源）。
// 每项同时生成 PerfSignals 字段和 RTL 端口绑定；构建链不依赖 JSON/PerfGen。
export module npc.PerfSignals;

#define NPC_PERF_SIGNALS_PRE(X)                                                                                                                                                \
    X(ifu_fetch, bool, perf_ifu_fetch)                                                                                                                                         \
    X(exu_done, bool, perf_exu_done)                                                                                                                                           \
    X(lsu_load, bool, perf_lsu_load)                                                                                                                                           \
    X(lsu_store, bool, perf_lsu_store)                                                                                                                                         \
    X(exu_event_kind, unsigned, perf_exu_event_kind)                                                                                                                           \
    #define NPC_PERF_SIGNALS_POST(X)                                                                                                                                           \
        X(ifu_stall_pipeline, bool, perf_ifu_stall_pipeline)                                                                                                                   \
            X(ifu_stall_ar, bool, perf_ifu_stall_ar)                                                                                                                           \
                X(ifu_stall_r, bool, perf_ifu_stall_r)                                                                                                                         \
                    X(ifu_stall_idle, bool, perf_ifu_stall_idle)                                                                                                               \
                        X(lsu_load_active, bool, perf_lsu_load_active)                                                                                                         \
                            X(lsu_store_active, bool, perf_lsu_store_active)                                                                                                   \
                                X(lsu_stall_read_ar, bool, perf_lsu_stall_read_ar)                                                                                             \
                                    X(lsu_stall_read_r, bool, perf_lsu_stall_read_r)                                                                                           \
                                        X(lsu_stall_write_b, bool, perf_lsu_stall_write_b)                                                                                     \
                                            X(icache_hit, bool, perf_icache_hit)                                                                                               \
                                                X(icache_miss, bool, perf_icache_miss)                                                                                         \
                                                    X(idu_stall_raw, bool, perf_idu_stall_raw)                                                                                 \
                                                        X(idu_stall_raw_loaduse, bool, perf_idu_stall_raw_loaduse)                                                             \
                                                            X(branch_taken, bool, perf_branch_taken)                                                                           \
                                                                X(fence_op, bool, perf_fence_op)                                                                               \
                                                                    X(system_op, bool, perf_system_op)                                                                         \
                                                                        X(icache_refill, bool, perf_icache_refill)                                                             \
                                                                            X(external_irq, bool, perf_external_irq)                                                           \
                                                                                X(interrupt_taken, bool, perf_interrupt_taken)                                                 \
                                                                                    X(csr_write, bool, perf_csr_write)                                                         \
                                                                                        X(redirect_branch, bool, perf_redirect_branch)                                         \
                                                                                            X(redirect_fence_i, bool, perf_redirect_fence_i)                                   \
                                                                                                X(redirect_trap, bool, perf_redirect_trap)                                     \
                                                                                                    X(redirect_mret, bool, perf_redirect_mret)                                 \
                                                                                                        X(illegal_inst, bool, perf_illegal_inst)                               \
                                                                                                            X(axi_stall, bool, perf_axi_stall)                                 \
                                                                                                                X(axi_error, bool, perf_axi_error)                             \
                                                                                                                    X(csr_illegal, bool, perf_csr_illegal)                     \
                                                                                                                        X(icache_line_fill, bool, perf_icache_line_fill)       \
                                                                                                                            X(irq_pending, bool, perf_irq_pending)             \
                                                                                                                                X(issue_occupancy, bool, perf_issue_occupancy) \
                                                                                                                                    X(retire_occupancy, bool, perf_retire_occupancy) namespace npc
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
