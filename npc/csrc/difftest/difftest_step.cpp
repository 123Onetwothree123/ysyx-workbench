module npc.difftest.difftest;
import std;
import npc.Output;
import npc.NPCConfig;
import npc.difftest.DifftestCPUState;
import npc.difftest.report;
import :detail;
import npc.NPCTrap;
import npc.trace.disasm;
import npc.DUT;
import npc.SimulationContext;
using namespace npc::difftest::detail;
namespace
{
    struct Snapshot
    {
        DifftestCPUState regs;
        DifftestCSRState csr;
    };
    struct SnapshotDiff
    {
        bool regsOk{true};
        bool csrOk{true};
        [[nodiscard]] bool Ok() const { return regsOk && csrOk; }
    };
    SnapshotDiff CompareSnapshots(const Snapshot &ref, const Snapshot &dut)
    {
        SnapshotDiff diff;
        diff.regsOk = ref.regs.CheckRegs(dut.regs);
        diff.csrOk = CheckCSR(ref.csr, dut.csr);
        return diff;
    }
    void FillSnapshotReport(npc::difftest::DifftestReport &report,
                            const Snapshot &RefSnapshot,
                            const Snapshot &DUTSnapshot)
    {
        report.RefPC = RefSnapshot.regs.GetPC();
        report.RefState = MakeReportGPRState(RefSnapshot.regs);
        report.DUTState = MakeReportGPRState(DUTSnapshot.regs);
        report.RefCSR = MakeReportCSRState(RefSnapshot.csr);
        report.DUTCSR = MakeReportCSRState(DUTSnapshot.csr);
        FillRefInstruction(report);
    }
}
static void DifftestStepImpl(DUT &dut)
{
    if constexpr (!npc::HasDiffTest)
    {
        static_cast<void>(dut);
        return;
    }
    if (!State().Enabled || State().Failed)
        return;
    const auto retirePC{dut.ReadRetirePC()};
    const auto before{ReadReferenceState()};
    if (before.GetPC() != retirePC)
    {
        auto report{MakeBaseReport(dut, "retire-pre", false)};
        report.RefPC = before.GetPC();
        FillRefInstruction(report);
        ReportMismatch(dut, "retire-pre", retirePC, std::move(report));
        return;
    }

    const auto nextPC{dut.ReadNextPC()};
    const auto DUTState{ReadDUTStateAtPC(dut, nextPC)};
    const auto DUTCSR{ReadDUTRetireCSR(dut)};
    const bool injectResult{!ReferenceModelsDataAccess(dut) ||
                            IsNondeterministicCSR(dut)};
    if (injectResult)
    {
        auto injectedState{DUTState};
        auto injectedCSR{DUTCSR};
        State().ref.REFRegcpy(&injectedState, DifftestCPUState::GetDirectionToRef());
        State().ref.REFCSRcpy(&injectedCSR, DifftestCPUState::GetDirectionToRef());
        State().LastDUTCSR = DUTCSR;
        ++State().SkipCount;
        return;
    }

    State().ref.REFExec(1);
    const auto REFState{ReadReferenceState()};
    const auto REFCSR{ReadReferenceCSR()};
    const bool regsOk{REFState.CheckRegs(DUTState)};
    const bool csrOk{CheckCSR(REFCSR, DUTCSR)};
    if (!regsOk || !csrOk)
    {
        const auto event{PostEvent(regsOk, csrOk)};
        auto report{MakeBaseReport(dut, event, false)};
        const Snapshot RefSnapshot{REFState, REFCSR};
        const Snapshot DUTSnapshot{DUTState, DUTCSR};
        FillSnapshotReport(report, RefSnapshot, DUTSnapshot);
        ReportMismatch(dut, event, nextPC, std::move(report));
        return;
    }
    State().LastDUTCSR = DUTCSR;
}
void DifftestTrapStep(DUT &dut)
{
    if constexpr (!npc::HasDiffTest)
    {
        static_cast<void>(dut);
        return;
    }
    if (!State().Enabled || State().Failed)
        return;

    const auto trapPC{dut.ReadTrapPC()};
    const auto rawCause{dut.ReadTrapCause()};
    const std::uint64_t cause{rawCause};
    const auto before{ReadReferenceState()};
    if (before.GetPC() != trapPC)
    {
        auto report{MakeBaseReport(dut, "trap-pre", true)};
        report.RefPC = before.GetPC();
        FillRefInstruction(report);
        ReportMismatch(dut, "trap-pre", trapPC, std::move(report));
        return;
    }

    const auto tval{dut.ReadTrapTval()};
    if (dut.HasTrapTvalDebugState())
    {
        if (State().ref.REFTrap != nullptr)
        {
            State().ref.REFTrap(cause, trapPC, tval);
        }
        else if (tval != 0)
        {
            auto report{MakeBaseReport(dut, "trap-tval-unsupported", true)};
            report.RefPC = before.GetPC();
            FillRefInstruction(report);
            ReportMismatch(dut, "trap-tval-unsupported", trapPC,
                           std::move(report));
            return;
        }
        else
        {
            State().ref.REFRaiseIntr(cause);
        }
    }
    else
    {
        State().ref.REFRaiseIntr(cause);
    }

    const auto target{dut.ReadTrapTarget()};
    Snapshot refSnap{ReadReferenceState(), ReadReferenceCSR()};
    Snapshot dutSnap{ReadDUTStateAtPC(dut, target), ReadDUTTrapCSR(dut)};
    const auto diff{CompareSnapshots(refSnap, dutSnap)};
    if (!diff.Ok())
    {
        const auto event{npc::difftest::EventNameWithSuffix(
            "trap-post", diff.csrOk)};
        auto report{MakeBaseReport(dut, event, true)};
        FillSnapshotReport(report, refSnap, dutSnap);
        ReportMismatch(dut, event, target, std::move(report));
        return;
    }
    State().LastDUTCSR = dutSnap.csr;
}
void DifftestStep(DUT &dut)
{
    try
    {
        DifftestStepImpl(dut);
    }
    catch (const std::exception &error)
    {
        State().Failed = true;
        dut.Context().Out().Error("DiffTest step 异常：{}", error.what());
        NPCTrap::Halt(0, 1);
    }
}
bool DifftestIsEnabled()
{
    return npc::HasDiffTest && State().Enabled;
}
static bool DifftestFinalCheckImpl(DUT &dut)
{
    if constexpr (!npc::HasDiffTest)
    {
        static_cast<void>(dut);
        return true;
    }
    if (!State().Enabled)
    {
        return true;
    }
    if (State().Failed)
    {
        return false;
    }
    dut.RefreshCachedArchitecturalState();
    Snapshot refSnap{ReadReferenceState(), ReadReferenceCSR()};
    Snapshot dutSnap{DifftestCPUState::ReadDUTState(dut), State().LastDUTCSR};
    const auto diff{CompareSnapshots(refSnap, dutSnap)};
    if (!diff.Ok())
    {
        const auto event{npc::difftest::EventNameWithSuffix("final", diff.csrOk)};
        auto report{MakeBaseReport(dut, event, false)};
        FillSnapshotReport(report, refSnap, dutSnap);
        ReportMismatch(dut, event, dutSnap.regs.GetPC(), std::move(report));
        return false;
    }
    if (State().SkipCount != 0)
    {
        dut.Context().Out().Info("DiffTest: injected {} MMIO/nondeterministic result(s)", State().SkipCount);
    }
    dut.Context().Out().Info("DiffTest: final state PASS (pc=0x{:0{}x})", dutSnap.regs.GetPC(), npc::XHexDigits);
    return !State().Failed;
}
bool DifftestFinalCheck(DUT &dut)
{
    try
    {
        return DifftestFinalCheckImpl(dut);
    }
    catch (const std::exception &error)
    {
        State().Failed = true;
        dut.Context().Out().Error("DiffTest final check 异常：{}", error.what());
        return false;
    }
}
