// 性能特殊采样与 Kconfig 使能绑定。
//
// port 型信号的 Sample_* 由 PerfGen 自动生成为 SampleField<>；
// 本文件只保留无法由单字段表达的 special/派生 sample、使能绑定和
// ReadSpecial_exu_event_kind。
export module npc.PerfBindings;
import std;
import npc.NPCConfig;
import npc.PerfSignals;

namespace npc::perf
{
// Kconfig 使能绑定：MDU 的乘法/除法子计数器同时受“完成”和“操作类型”开关控制。
export inline constexpr bool Enabled_MduDoneAndOp =
    PerfDicArchCounterMduDone && PerfDicArchCounterMduOp;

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
