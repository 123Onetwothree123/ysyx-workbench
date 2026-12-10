module;
#include <verilated_vcd_c.h>
#include <verilated_fst_c.h>
#if __has_include(<nvboard.h>)
#include <nvboard.h>
#else
void nvboard_update(void);
#endif
module npc.DUT;
import npc.DebugStateMirror;
import npc.ResetSequencer;
import npc.CSRSnapshot;
import Platform;
import npc.Output;
import npc.NPCConfig;
import npc.PerfTables;
import npc.trace.itrace;
import npc.trace.disasm;
import npc.trace.mtrace;
import npc.trace.ftrace;
import npc.difftest.difftest;
import npc.ysyxSoC;
import npc.SoCMemoryMap.SoCMemoryMap;
import npc.NPCTrap;
import npc.SimulationContext;
struct DUT::Tracer
{
#if defined(VM_TRACE_VCD) && VM_TRACE_VCD
    std::unique_ptr<VerilatedVcdC> vcd;
#elif defined(VM_TRACE_FST) && VM_TRACE_FST
    std::unique_ptr<VerilatedFstC> fst;
#endif
    ~Tracer() { Close(); }
    void Dump(std::uint64_t time)
    {
#if defined(VM_TRACE_VCD) && VM_TRACE_VCD
        vcd->dump(time);
#elif defined(VM_TRACE_FST) && VM_TRACE_FST
        fst->dump(time);
#else
        static_cast<void>(time);
#endif
    }
    void Close()
    {
#if defined(VM_TRACE_VCD) && VM_TRACE_VCD
        if (vcd && vcd->isOpen())
            vcd->close();
#elif defined(VM_TRACE_FST) && VM_TRACE_FST
        if (fst && fst->isOpen())
            fst->close();
#endif
    }
};
namespace
{
// CSR 快照字段 -> RTL 调试端口。字段的名字/顺序由 npc::CSR::CoreFields
// 唯一决定，这里只补端口映射；每行自带目标成员指针，下标对齐在编译期
// 与 CoreFields 逐项核对，重排端口行会直接编译失败。
struct CoreDebugPorts
{
    npc::XWord npc::CSR::CoreState::*Field;
    npc::XWord (*Retire)(const TargetTop &);
    npc::XWord (*Trap)(const TargetTop &);
};

constexpr CoreDebugPorts CoreDebugPortTable[]{
    {&npc::CSR::CoreState::mstatus,
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_csr_mstatus);
     },
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_trap_mstatus);
     }},
    {&npc::CSR::CoreState::mtvec,
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_csr_mtvec);
     },
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_trap_mtvec);
     }},
    {&npc::CSR::CoreState::mepc,
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_csr_mepc);
     },
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_trap_mepc);
     }},
    {&npc::CSR::CoreState::mcause,
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_csr_mcause);
     },
     +[](const TargetTop &top) {
         return static_cast<npc::XWord>(top.debug_trap_mcause);
     }},
};

consteval bool DebugPortsMatchCoreFields()
{
    if (std::size(CoreDebugPortTable) != std::size(npc::CSR::CoreFields))
        return false;
    for (std::size_t index{0}; index < std::size(CoreDebugPortTable); ++index)
    {
        if (CoreDebugPortTable[index].Field !=
            npc::CSR::CoreFields[index].Member)
            return false;
    }
    return true;
}

static_assert(std::size(CoreDebugPortTable) == std::size(npc::CSR::CoreFields),
              "CSR 字段表与调试端口表必须一一对应");
static_assert(DebugPortsMatchCoreFields(),
              "调试端口表的成员顺序必须与 npc::CSR::CoreFields 完全一致");

// 退休与 trap 两组 CSR 共用字段表和读取顺序，仅端口列不同。
npc::CSR::CoreState ReadCoreCSR(const TargetTop &top, bool UseTrapView)
{
    npc::CSR::CoreState state{};
    for (std::size_t index{0}; index < std::size(CoreDebugPortTable); ++index)
    {
        state.*CoreDebugPortTable[index].Field =
            UseTrapView ? CoreDebugPortTable[index].Trap(top)
                        : CoreDebugPortTable[index].Retire(top);
    }
    return state;
}

// 旧 RTL 缺浮点/tval 端口时降级而不阻断构建。
template <typename Top>
inline constexpr bool HasFPDebugPorts = requires(const Top &top) {
    top.debug_fpr_raddr;
    top.debug_fpr_rdata;
    top.debug_fpr_wen;
    top.debug_fpr_waddr;
    top.debug_fcsr;
    top.debug_fp_valid;
};

template <typename Top>
inline constexpr bool HasTrapTvalDebugPorts = requires(const Top &top) {
    top.debug_trap_tval;
};

template <typename Top>
std::uint64_t DebugFPR(const Top &top)
{
    return static_cast<std::uint64_t>(top.debug_fpr_rdata);
}
template <typename Top>
npc::XWord DebugPC(const Top &top) { return static_cast<npc::XWord>(top.debug_pc); }
template <typename Top>
npc::XWord DebugNextPC(const Top &top) { return static_cast<npc::XWord>(top.debug_next_pc); }
template <typename Top>
npc::XWord DebugArchPC(const Top &top) { return static_cast<npc::XWord>(top.debug_arch_pc); }
template <typename Top>
npc::XWord DebugGPR(const Top &top) { return static_cast<npc::XWord>(top.debug_gpr_rdata); }
template <typename Top>
npc::XWord DebugMtracePC(const Top &top) { return static_cast<npc::XWord>(top.debug_mtrace_pc); }
template <typename Top>
npc::XWord DebugMtraceAddr(const Top &top) { return static_cast<npc::XWord>(top.debug_mtrace_addr); }
template <typename Top>
npc::XWord DebugMtraceWdata(const Top &top) { return static_cast<npc::XWord>(top.debug_mtrace_wdata); }
template <typename Top>
npc::XWord DebugMtraceRdata(const Top &top) { return static_cast<npc::XWord>(top.debug_mtrace_rdata); }
template <typename Top>
npc::XWord DebugFaultPC(const Top &top) { return static_cast<npc::XWord>(top.debug_access_fault_pc); }
template <typename Top>
npc::XWord DebugTrapPC(const Top &top) { return static_cast<npc::XWord>(top.debug_trap_pc); }
template <typename Top>
npc::XWord DebugTrapTarget(const Top &top) { return static_cast<npc::XWord>(top.debug_trap_target); }
template <typename Top>
npc::XWord DebugTrapPCHalt(const Top &top) { return static_cast<npc::XWord>(top.trap_pc); }
}
static_assert(npc::NvBoardUpdateInterval > 0,
              "NVBoard刷新周期必须是正整数");
DUT::DUT(SimulationContext &Context) : context{Context}
{
    if constexpr (npc::HasTraceVCD || npc::HasTraceFST)
    {
        Verilated::traceEverOn(true);
        tracer = std::make_unique<Tracer>();
    }
    dut = std::make_unique<TargetTop>();
    heartbeat = std::getenv("NPC_HEARTBEAT") != nullptr;
    dut->debug_gpr_raddr = 0;
    if constexpr (HasFPDebugPorts<TargetTop>)
        dut->debug_fpr_raddr = 0;
    if constexpr (npc::HasITrace || npc::HasIRingBuf)
    {
        init_disasm();
    }
#if defined(VM_TRACE_VCD) && VM_TRACE_VCD
    tracer->vcd = std::make_unique<VerilatedVcdC>();
    dut->trace(tracer->vcd.get(),
               npc::TraceDepth == 0 ? 99 : static_cast<int>(npc::TraceDepth));
    {
        auto parent{std::filesystem::path{npc::TraceFile}.parent_path()};
        if (!parent.empty())
            std::filesystem::create_directories(parent);
    }
    tracer->vcd->open(std::string{npc::TraceFile}.c_str());
#elif defined(VM_TRACE_FST) && VM_TRACE_FST
    tracer->fst = std::make_unique<VerilatedFstC>();
    dut->trace(tracer->fst.get(),
               npc::TraceDepth == 0 ? 99 : static_cast<int>(npc::TraceDepth));
    {
        auto parent{std::filesystem::path{npc::TraceFile}.parent_path()};
        if (!parent.empty())
            std::filesystem::create_directories(parent);
    }
    tracer->fst->open(std::string{npc::TraceFile}.c_str());
#endif
}
DUT::~DUT()
{
    final();
}
SimulationContext &DUT::Context() noexcept
{
    return context;
}
TargetTop &DUT::operator*()
{
    return *dut;
}
TargetTop *DUT::operator->()
{
    return dut.get();
}
void DUT::eval()
{
    dut->eval();
}
void DUT::Tick()
{
    dut->clock = 0;
    dut->eval();
    dut->clock = 1;
    dut->eval();
}
npc::XWord DUT::ReadPhysicalGPR(std::uint32_t index)
{
    dut->debug_gpr_raddr = static_cast<CData>(index);
    dut->eval();
    return DebugGPR(*dut);
}
std::uint64_t DUT::ReadPhysicalFPR(std::uint32_t index)
{
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        dut->debug_fpr_raddr = static_cast<CData>(index);
        dut->eval();
        return DebugFPR(*dut);
    }
    else
    {
        static_cast<void>(index);
        return 0;
    }
}
void DUT::final()
{
    if (finalized)
        return;
    finalized = true;
    if (tracer)
        tracer->Close();
    dut->final();
}
void DUT::reset()
{
    dut->clock = 0;
    dut->reset = 1;
    dut->debug_gpr_raddr = 0;
    if constexpr (HasFPDebugPorts<TargetTop>)
        dut->debug_fpr_raddr = 0;
    // 同步复位需时钟沿；cpu_reset_chain 10 级，保持须明显超过 10 拍。
    for (std::size_t i{0}; i < npc::sim::ResetCycles; ++i)
    {
        Tick();
    }
    dut->reset = 0;
    cycle = 0;
    fault_count = 0;
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        mirror.SetFCSR(static_cast<std::uint64_t>(dut->debug_fcsr));
    }
    if constexpr (npc::HasSDB)
    {
        debug_memory_writes.clear();
    }
    instructions = 0;
    if constexpr (npc::HasDicArchCounter)
    {
        perf.Reset();
    }
}
void DUT::step()
{
    dut->clock = 0;
    dut->eval();
    // 写回在下一沿发生；无 --diff 时不增加 eval。
    const bool debug_gpr_write{
        DifftestIsEnabled() && static_cast<bool>(dut->debug_gpr_wen)};
    const auto debug_gpr_write_address{
        static_cast<std::size_t>(dut->debug_gpr_waddr)};
    // 浮点写口与 GPR 同沿；旧 RTL 无端口时不实例化。
    constexpr bool HasFP{HasFPDebugPorts<TargetTop>};
    bool debug_fpr_write{false};
    std::size_t debug_fpr_write_address{0};
    if constexpr (HasFP)
    {
        debug_fpr_write =
            DifftestIsEnabled() && static_cast<bool>(dut->debug_fpr_wen);
        debug_fpr_write_address =
            static_cast<std::size_t>(dut->debug_fpr_waddr);
    }
    if (tracer)
        tracer->Dump(cycle * 2);
    // pre-edge 事件沿前采样；只有 run-perf 构建才实例化 perf 端口读取。
    // 端口映射由 npc.PerfTables 的 FillPerfSignalsPre 从 perf JSON 生成。
    npc::PerfSignals perf_signals{};
    if constexpr (npc::HasDicArchCounter)
    {
        npc::FillPerfSignalsPre(dut, perf_signals);
    }
    dut->clock = 1;
    dut->eval();
    if (tracer)
        tracer->Dump(cycle * 2 + 1);
    ++cycle;
    if (heartbeat && cycle % 10000000U == 0U)
    {
        context.Out().Warn(
                     "[heartbeat] cycle={} pc=0x{:016x} arch_pc=0x{:016x}",
                     cycle, DebugPC(*dut), DebugArchPC(*dut));
    }
    if (debug_gpr_write)
    {
        if (debug_gpr_write_address > 0 &&
            debug_gpr_write_address < 32)
        {
            // 沿后回读物理 GPR，避免写数据错误被镜像掩盖。
            const auto debug_gpr_write_value{ReadPhysicalGPR(
                static_cast<std::uint32_t>(debug_gpr_write_address))};
            mirror.SetGPR(
                static_cast<std::uint32_t>(debug_gpr_write_address),
                debug_gpr_write_value);
        }
    }
    mirror.SetGPR(0, 0);
    if constexpr (HasFP)
    {
        if (debug_fpr_write)
        {
            if (debug_fpr_write_address < 32)
            {
                // 同样回读物理 FPR；FLEN=32 时高半区为 0。
                const auto debug_fpr_write_value{ReadPhysicalFPR(
                    static_cast<std::uint32_t>(debug_fpr_write_address))};
                mirror.SetFPR(
                    static_cast<std::uint32_t>(debug_fpr_write_address),
                    debug_fpr_write_value);
            }
        }
        mirror.SetFCSR(static_cast<std::uint64_t>(dut->debug_fcsr));
    }
    mirror.SetPC(DebugArchPC(*dut));
    if (dut->debug_commit)
    {
        ++instructions;
    }
    if constexpr (npc::HasDicArchCounter)
    {
        npc::FillPerfSignalsPost(dut, perf_signals);
        perf.Sample(perf_signals);
    }
    if constexpr (npc::HasITrace && !npc::HasITraceWriteFile)
    {
    if (dut->debug_commit)
    {
        const auto pc{DebugPC(*dut)};
        const auto instruction{static_cast<std::uint32_t>(dut->debug_instructions)};
        const auto assemblyText{DisassembleWord(pc, instruction)};
        std::println("[ITRACE] 0x{:0{}x}: {:08x}  {}",
                     pc,
                     npc::XHexDigits,
                     instruction,
                     assemblyText.empty()
                         ? std::string_view{"<unknown>"}
                         : std::string_view{assemblyText});
    }
    }
    if constexpr (npc::HasITraceWriteFile)
    {
    // itrace 只依赖退休信号，不受性能计数开关控制。
    if (dut->debug_commit)
    {
        static auto fp = std::ofstream("itrace.txt", std::ios::app);
        fp << std::hex << "0x" << DebugPC(*dut) << '\n'
           << std::dec;
    }
    }
    if constexpr (npc::HasIRingBuf)
    {
    if (dut->debug_commit)
    {
        Iringbuf.push(DebugPC(*dut), dut->debug_instructions, 4);
    }
    }
    if constexpr (npc::HasFTrace)
    {
    if (dut->debug_commit)
    {
        // next_pc 与 pc 同属一条退休记录。
        context.Trace().OnInstruction(
            DebugPC(*dut),
            static_cast<std::uint32_t>(dut->debug_instructions),
            DebugNextPC(*dut));
    }
    }
    if constexpr (npc::HasSDB)
    {
    // 仅成功退休的 store 进入 live-memory shadow。
    if (dut->debug_mtrace_valid && dut->debug_mtrace_wen)
    {
        const auto address{DebugMtraceAddr(*dut)};
        const auto data{DebugMtraceWdata(*dut)};
        const auto width{static_cast<unsigned>(dut->debug_mtrace_width)};
        // width 表示访问字节数。
        const auto bytes{width <= 3 ? (1U << width) : 0U};
        const bool trackable{SoCMemoryMap::IsShadowRam(address, bytes)};
        if (trackable && bytes != 0 &&
            address <= std::numeric_limits<std::uint64_t>::max() - (bytes - 1U))
        {
            for (unsigned index{0}; index < bytes; ++index)
            {
                debug_memory_writes[address + index] =
                    static_cast<std::uint8_t>(data >> (index * 8U));
            }
        }
    }
    }
    if constexpr (npc::HasMTrace)
    {
    if (dut->debug_mtrace_valid)
    {
        MtraceRecord(
            DebugMtracePC(*dut),
            DebugMtraceAddr(*dut),
            DebugMtraceWdata(*dut),
            DebugMtraceRdata(*dut),
            dut->debug_mtrace_width,
            dut->debug_mtrace_wen);
    }
    }
    if constexpr (npc::HasDiffTest)
    {
    // 同拍先比对退休，再同步 trap。
    if (dut->debug_commit)
    {
        DifftestStep(*this);
    }
    if (dut->debug_trap_valid)
    {
        DifftestTrapStep(*this);
    }
    }
    if (dut->debug_access_fault)
    {
        // 连续 fault 只打前几条，防止日志撑爆磁盘。
        if (fault_count++ < 20)
        {
        auto resp{static_cast<unsigned>(dut->debug_access_fault_resp)};
        auto pc{DebugFaultPC(*dut)};
        if (resp == 2)
        {
            context.Out().Error("Access Fault [SLVERR] at PC=0x{:0{}x}, cycle={}",
                                pc, npc::XHexDigits, cycle);
            context.Out().Error("  从设备报错了，可能是访问了不该访问的偏移或者往只读的地方写东西了");
        }
        else if (resp == 3)
        {
            context.Out().Error("Access Fault [DECERR] at PC=0x{:0{}x}, cycle={}",
                                pc, npc::XHexDigits, cycle);
            context.Out().Error("  地址译码错误，鬼知道你访问了什么地址，AXI总线根本找不到对应的从设备");
        }
        else
        {
            context.Out().Error("Access Fault [RESP={}] at PC=0x{:0{}x}, cycle={}",
                                resp, pc, npc::XHexDigits, cycle);
            context.Out().Error("  这什么AXI响应码，我也不认识");
        }
        }
    }
    if constexpr (npc::HasNvBoard)
    {
        // 所有运行模式共用 step，GUI 服务在此统一刷新。
        if (cycle % npc::NvBoardUpdateInterval == 0)
        {
            nvboard_update();
        }
    }
}
bool DUT::StepWithHaltPriority()
{
    // $finish 与 halt 同拍时先结算 halt。
    if (Verilated::gotFinish())
    {
        static_cast<void>(PollSimulationHalt());
        return true;
    }
    step();
    // DiffTest 可能在本沿标记 BAD，勿让 custom halt 覆盖。
    if (NPCTrap::HasHalted())
        return true;
    return PollSimulationHalt();
}
bool DUT::PollSimulationHalt()
{
    // 失败优先；trap_valid 是单拍脉冲，须在推进前结算。
    if (!dut->trap_valid || NPCTrap::HasHalted())
        return false;
    context.Out().Info("收到仿真 halt 请求");
    const auto halt_code{ReadGPR(10).value()}; // x10 = a0
    // custom halt 返回码是 32 位 ABI；地址部分保持完整 XWord。
    NPCTrap::Halt(ReadHaltPC(),
                  static_cast<std::uint32_t>(halt_code));
    return true;
}
std::size_t DUT::GetCycle() const
{
    return cycle;
}
std::size_t DUT::GetInstructions() const
{
    return instructions;
}
const DicArchCounterStats &DUT::GetDicArchCounterStats() const noexcept
{
    return perf.Stats();
}
std::expected<npc::XWord, std::string> DUT::ReadGPR(std::uint32_t index)
{
    if (const auto check{npc::CheckGPRIndex(index)}; !check)
    {
        return std::unexpected{check.error()};
    }
    return ReadPhysicalGPR(index);
}
std::expected<npc::XWord, std::string> DUT::ReadPC()
{
    dut->eval();
    return DebugArchPC(*dut);
}
std::expected<npc::XWord, std::string>
DUT::ReadCachedGPR(std::uint32_t index) const
{
    return mirror.ReadCachedGPR(index);
}
npc::XWord DUT::ReadCachedPC() const noexcept
{
    return mirror.ReadCachedPC();
}
bool DUT::HasFPDebugState() const
{
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        return static_cast<bool>(dut->debug_fp_valid);
    }
    else
    {
        // 旧 RTL 无浮点调试口，告警后降级为整数/CSR 比对。
        static bool warned{false};
        if (!warned)
        {
            context.Out().Warn(
                "DUT: 警告：当前 RTL 未导出 debug_fpr/fcsr/fp_valid 端口，"
                "f0-f31/fcsr 不参与 DiffTest；请重新生成 ysyxSoCFull");
            warned = true;
        }
        return false;
    }
}
std::expected<std::uint64_t, std::string>
DUT::ReadCachedFPR(std::uint32_t index) const
{
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        return mirror.ReadCachedFPR(index);
    }
    else
    {
        static_cast<void>(index);
        return std::unexpected{
            "当前 RTL 顶层未导出浮点调试端口（旧 RTL）"};
    }
}
std::uint64_t DUT::ReadCachedFCSR() const noexcept
{
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        return mirror.ReadCachedFCSR();
    }
    else
    {
        return 0;
    }
}
npc::XWord DUT::ReadRetirePC() const
{
    return DebugPC(*dut);
}
npc::XWord DUT::ReadNextPC() const
{
    return DebugNextPC(*dut);
}
npc::XWord DUT::ReadMtracePC() const
{
    return DebugMtracePC(*dut);
}
npc::XWord DUT::ReadMtraceAddress() const
{
    return DebugMtraceAddr(*dut);
}
npc::XWord DUT::ReadHaltPC() const
{
    return DebugTrapPCHalt(*dut);
}
npc::XWord DUT::ReadTrapPC() const
{
    return DebugTrapPC(*dut);
}
npc::XWord DUT::ReadTrapTarget() const
{
    return DebugTrapTarget(*dut);
}
DUT::RetireCSRState DUT::ReadRetireCSR() const
{
    return ReadCoreCSR(*dut, false);
}
DUT::TrapCSRState DUT::ReadTrapCSR() const
{
    return ReadCoreCSR(*dut, true);
}
bool DUT::HasTrapTvalDebugState() const noexcept
{
    return HasTrapTvalDebugPorts<TargetTop>;
}
npc::XWord DUT::ReadTrapTval() const
{
    if constexpr (HasTrapTvalDebugPorts<TargetTop>)
    {
        return static_cast<npc::XWord>(dut->debug_trap_tval);
    }
    else
    {
        return 0;
    }
}
std::uint32_t DUT::ReadTrapCause() const
{
    return static_cast<std::uint32_t>(dut->debug_trap_cause);
}
void DUT::RefreshCachedArchitecturalState()
{
    mirror.RefreshGPR([this](std::uint32_t index) {
        return ReadPhysicalGPR(index);
    });
    dut->debug_gpr_raddr = 0;
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        if (static_cast<bool>(dut->debug_fp_valid))
        {
            mirror.RefreshFPR([this](std::uint32_t index) {
                return ReadPhysicalFPR(index);
            });
            dut->debug_fpr_raddr = 0;
        }
    }
    dut->eval();
    if constexpr (HasFPDebugPorts<TargetTop>)
    {
        mirror.SetFCSR(static_cast<std::uint64_t>(dut->debug_fcsr));
    }
    mirror.SetPC(DebugArchPC(*dut));
}
std::expected<std::uint64_t, std::string> DUT::ReadMemory(std::uint64_t addr, std::size_t size)
{
    if (size != 1 && size != 2 && size != 4)
    {
        return std::unexpected{std::format("不支持的内存读取长度：{}", size)};
    }
    if (addr > std::numeric_limits<std::uint64_t>::max() - (size - 1U))
    {
        return std::unexpected{std::format("内存读取地址溢出：0x{:x}", addr)};
    }

    constexpr std::uint64_t MromBase{npc::SocMBase};
    constexpr std::uint64_t MromWindowSize{npc::SocMSize};
    constexpr std::uint64_t FlashBase{npc::SocFlashBase};
    constexpr std::uint64_t FlashWindowSize{npc::SocFlashSize};
    std::uint64_t value{0};
    for (std::size_t index{0}; index < size; ++index)
    {
        const auto current{addr + static_cast<std::uint64_t>(index)};
        std::optional<std::uint8_t> byte;
        if constexpr (npc::HasSDB)
        {
            if (const auto written{debug_memory_writes.find(current)};
                written != debug_memory_writes.end())
            {
                byte = written->second;
            }
        }
        // SoC 调试视图分别覆盖 MROM 与 Flash 窗口；不猜测 PSRAM/SDRAM。
        if (!byte && current >= MromBase)
        {
            const auto offset{static_cast<std::size_t>(current - MromBase)};
            if (offset < static_cast<std::size_t>(MromWindowSize))
            {
                const auto &mrom{context.Mrom()};
                byte = offset < mrom.size() ? mrom[offset] : std::uint8_t{0};
            }
        }
        if (!byte && current >= FlashBase)
        {
            const auto offset{static_cast<std::size_t>(current - FlashBase)};
            if (offset < static_cast<std::size_t>(FlashWindowSize))
            {
                const auto &flash{context.Flash()};
                byte = offset < flash.size() ? flash[offset] : std::uint8_t{0};
            }
        }
        if (!byte)
        {
            return std::unexpected{std::format("地址 0x{:x} 没有可验证的实时 RAM 数据；" "调试器只能读取初始镜像或已退休 store 的 shadow", current)};
        }
        value |= static_cast<std::uint64_t>(*byte) << (index * 8U);
    }
    return value;
}
