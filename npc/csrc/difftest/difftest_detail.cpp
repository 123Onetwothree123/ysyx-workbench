module npc.difftest.difftest;
import std;
import npc.CSRSnapshot;
import npc.NPCConfig;
import npc.difftest.DifftestCPUState;
import npc.difftest.report;
import npc.NPCTrap;
import npc.trace.disasm;
import npc.DUT;
import npc.Output;
import npc.SimulationContext;
import npc.SoCMemoryMap.SoCMemoryMap;
import :detail;
namespace npc::difftest::detail
{
    DiffTestState &State()
    {
        static DiffTestState state;
        return state;
    }

    npc::XWord ReadTrapTval(DUT &dut) { return dut.ReadTrapTval(); }
    DifftestCPUState ReadReferenceState()
    {
        DifftestCPUState state;
        State().ref.REFRegcpy(&state, DifftestCPUState::GetDirectionToDUT());
        return state;
    }
    DifftestCPUState ReadDUTStateAtPC(DUT &dut, npc::XWord pc)
    {
        auto state{DifftestCPUState::ReadDUTState(dut)};
        state.SetPC(pc);
        return state;
    }
    DifftestCSRState ReadDUTRetireCSR(DUT &dut)
    {
        return dut.ReadRetireCSR();
    }
    DifftestCSRState ReadDUTTrapCSR(DUT &dut)
    {
        return dut.ReadTrapCSR();
    }
    DifftestCSRState ReadReferenceCSR()
    {
        DifftestCSRState state{};
        State().ref.REFCSRcpy(&state, DifftestCPUState::GetDirectionToDUT());
        return state;
    }
    bool CheckCSR(const DifftestCSRState &reference,
                  const DifftestCSRState &dut)
    {
        return reference == dut;
    }
    bool ReferenceModelsDataAccess(DUT &dut)
    {
#ifdef NPC_ENABLE_DEBUG
        if (!dut->debug_mtrace_valid ||
            dut.ReadMtracePC() != dut.ReadRetirePC())
            return true;
        const auto width{static_cast<unsigned>(dut->debug_mtrace_width)};
        if (width > 3U)
            return false;
        const auto bytes{static_cast<npc::XWord>(1U << width)};
        const auto address{dut.ReadMtraceAddress()};
        return SoCMemoryMap::IsReferenceModeledRam(address, bytes);
#else
        static_cast<void>(dut);
        return true;
#endif
    }
    bool IsNondeterministicCSR(DUT &dut)
    {
#ifdef NPC_ENABLE_DEBUG
        const auto instruction{static_cast<std::uint32_t>(dut->debug_instructions)};
        if ((instruction & 0x7fU) != 0x73U || ((instruction >> 12) & 7U) == 0U)
            return false;
        const auto address{instruction >> 20};
        return address == 0xb00U || address == 0xb80U;
#else
        static_cast<void>(dut);
        return false;
#endif
    }
    std::string DisassembleWord(std::uint64_t pc, std::uint32_t instruction)
    {
        auto assembly{::DisassembleWord(pc, instruction)};
        if (assembly.empty())
            return "<反汇编失败>";
        return assembly;
    }
    npc::difftest::ReportGPRState MakeReportGPRState(
        const DifftestCPUState &state)
    {
        npc::difftest::ReportGPRState result{};
        for (std::size_t index{0}; index < result.GPR.size(); ++index)
            result.GPR[index] = state.GetGPR(index);
        result.PC = state.GetPC();
        return result;
    }
    // REF/DUT 的 CSR 快照成员 -> 报告结构成员。不再维护第二份“Ref 成员”
    // 列表：直接按下标从 npc::CSR::CoreFields 取源成员、从报告表取目标
    // 成员；两表的字段名/顺序在编译期逐项核对。
    consteval bool CSRReportFieldNamesMatch()
    {
        if (std::size(npc::CSR::CoreFields) !=
            std::size(npc::difftest::ReportCSRFields))
            return false;
        for (std::size_t index{0};
             index < std::size(npc::CSR::CoreFields);
             ++index)
        {
            if (npc::CSR::CoreFields[index].Name !=
                npc::difftest::ReportCSRFields[index].Name)
                return false;
        }
        return true;
    }
    static_assert(CSRReportFieldNamesMatch(),
                  "报告 CSR 字段名/顺序必须与 npc::CSR::CoreFields 一致");

    npc::difftest::ReportCSRState MakeReportCSRState(
        const DifftestCSRState &state)
    {
        npc::difftest::ReportCSRState result{};
        for (std::size_t index{0};
             index < std::size(npc::CSR::CoreFields);
             ++index)
        {
            result.*npc::difftest::ReportCSRFields[index].Report =
                state.*npc::CSR::CoreFields[index].Member;
        }
        return result;
    }
    std::string PostEvent(bool regsOk, bool csrOk)
    {
        // regsOk不参与命名，GPR差异由基串"retire-post"表示
        static_cast<void>(regsOk);
        return npc::difftest::EventNameWithSuffix("retire-post", csrOk);
    }
    void FillDUTInstruction(npc::difftest::DifftestReport &report, DUT &dut)
    {
        report.HasDUTInstruction = true;
        report.DUTInstructionPC = dut.ReadRetirePC();
#ifdef NPC_ENABLE_DEBUG
        report.DUTInstruction =
            static_cast<std::uint32_t>(dut->debug_instructions);
#else
        report.DUTInstruction = 0;
#endif
        report.DUTAssembly =
            DisassembleWord(report.DUTInstructionPC, report.DUTInstruction);
    }
    void FillRefInstruction(npc::difftest::DifftestReport &report)
    {
        if (State().ref.REFLastInstruction == nullptr)
            return;
        std::uint64_t pc{0};
        std::uint64_t instruction{0};
        State().ref.REFLastInstruction(&pc, &instruction);
        report.HasRefInstruction = true;
        report.RefInstructionPC = pc;
        report.RefInstruction = static_cast<std::uint32_t>(instruction);
        report.RefAssembly = DisassembleWord(pc, report.RefInstruction);
    }
    void FillTrapReport(npc::difftest::DifftestReport &report, DUT &dut)
    {
        report.HasTrap = true;
        report.TrapCause = dut.ReadTrapCause();
        report.TrapEPC = dut.ReadTrapPC();
        report.TrapTarget = dut.ReadTrapTarget();
        report.TrapTvalAvailable = dut.HasTrapTvalDebugState();
        if (report.TrapTvalAvailable)
            report.TrapTval = ReadTrapTval(dut);
    }
    npc::difftest::DifftestReport MakeBaseReport(DUT &dut,
                                                 std::string_view event,
                                                 bool trapEvent)
    {
        npc::difftest::DifftestReport report{};
        report.Event = std::string{event};
        report.Cycle = dut.GetCycle();
        report.DUTRetirePC = dut.ReadRetirePC();
        FillDUTInstruction(report, dut);
        if (trapEvent)
            FillTrapReport(report, dut);
        return report;
    }
    void ReportMismatch(DUT &dut,
                        std::string_view event,
                        npc::XWord dutPC,
                        npc::difftest::DifftestReport report)
    {
        State().Failed = true;
        report.Event = std::string{event};
        const auto text{npc::difftest::FormatDifftestReport(report)};
        auto &out{dut.Context().Out()};
        out.WriteRaw(OutputLevel::Error, text);
        if (text.back() != '\n')
            out.WriteRaw(OutputLevel::Error, "\n");
        NPCTrap::Halt(dutPC, 1);
    }
}
