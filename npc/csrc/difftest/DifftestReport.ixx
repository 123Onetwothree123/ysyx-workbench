export module npc.difftest.report;
import std;
import npc.ABIRegisterNames;
export namespace npc::difftest
{
    // 规范 ABI 名来自唯一表；x8 显示为 "s0"，"fp" 仅作为输入别名。
    inline constexpr std::array<std::string_view, 32> GPRNames = npc::ABI::RegisterNames;
    struct ReportGPRState
    {
        std::array<std::uint64_t, 32> GPR{};
        std::uint64_t PC{};
    };
    struct ReportCSRState
    {
        std::uint64_t Mstatus{};
        std::uint64_t Mtvec{};
        std::uint64_t Mepc{};
        std::uint64_t Mcause{};
    };
    // 报告侧 CSR 字段描述：显示名 + 报告成员。顺序必须与 npc::CSR::CoreFields
    // 一致；difftest_detail.cpp 在编译期逐项核对名称/顺序。
    struct ReportCSRField
    {
        std::string_view Name;
        std::uint64_t ReportCSRState::*Report;
    };
    inline constexpr ReportCSRField ReportCSRFields[]{
        {"mstatus", &ReportCSRState::Mstatus},
        {"mtvec", &ReportCSRState::Mtvec},
        {"mepc", &ReportCSRState::Mepc},
        {"mcause", &ReportCSRState::Mcause},
    };
    struct DifftestReport
    {
        std::string Event;
        std::uint64_t Cycle{};
        std::uint64_t DUTRetirePC{};
        std::uint64_t RefPC{};
        bool HasDUTInstruction{};
        std::uint64_t DUTInstructionPC{};
        std::uint32_t DUTInstruction{};
        std::string DUTAssembly;
        bool HasRefInstruction{};
        std::uint64_t RefInstructionPC{};
        std::uint32_t RefInstruction{};
        std::string RefAssembly;
        std::optional<ReportGPRState> RefState;
        std::optional<ReportGPRState> DUTState;
        std::optional<ReportCSRState> RefCSR;
        std::optional<ReportCSRState> DUTCSR;
        bool HasTrap{};
        std::uint32_t TrapCause{};
        std::uint64_t TrapEPC{};
        bool TrapTvalAvailable{};
        std::uint64_t TrapTval{};
        std::uint64_t TrapTarget{};
    };
    [[nodiscard]] inline std::string HexValue(std::uint64_t Value)
    {
        return std::format("0x{:08x}", Value);
    }
    // GPR 差异只用基串表示，CSR 差异追加 -csr。
    [[nodiscard]] inline std::string EventNameWithSuffix(std::string_view Base, bool CSROk)
    {
        std::string Event{Base};
        if (!CSROk)
        {
            Event += "-csr";
        }
        return Event;
    }
    [[nodiscard]] inline std::string FormatDifftestReport(const DifftestReport &Report)
    {
        std::string Out;
        Out.reserve(1024);
        const auto Add{[](std::string &Text, std::string_view Line)
                       {
                           Text.append(Line);
                           if (Text.back() != '\n')
                           {
                               Text.push_back('\n');
                           }
                       }};
        Add(Out, std::format("DiffTest 校验失败: event={}, cycle={}", Report.Event, Report.Cycle));
        Add(Out, std::format("  PC    DUT={}  REF={}", HexValue(Report.DUTRetirePC), HexValue(Report.RefPC)));
        if (Report.HasDUTInstruction)
        {
            std::string Line{std::format("  DUT   0x{:08x}: {:08x}", Report.DUTInstructionPC, Report.DUTInstruction)};
            if (!Report.DUTAssembly.empty())
            {
                Line += std::format("  {}", Report.DUTAssembly);
            }
            Add(Out, Line);
        }
        if (Report.HasRefInstruction)
        {
            std::string Line{std::format("  REF   0x{:08x}: {:08x}", Report.RefInstructionPC, Report.RefInstruction)};
            if (!Report.RefAssembly.empty())
            {
                Line += std::format("  {}", Report.RefAssembly);
            }
            Add(Out, Line);
        }
        else
        {
            Add(Out, "  REF   <不可用>");
        }
        if (Report.RefState && Report.DUTState)
        {
            for (std::size_t Index{0}; Index < 32; ++Index)
            {
                const auto Ref{Report.RefState->GPR[Index]};
                const auto Dut{Report.DUTState->GPR[Index]};
                if (Ref == Dut)
                {
                    continue;
                }
                Add(Out, std::format("  GPR   x{:<2} {:<7} DUT={}  REF={}", Index, GPRNames[Index], HexValue(Dut), HexValue(Ref)));
            }
        }
        if (Report.RefCSR && Report.DUTCSR)
        {
            for (const auto &Field : ReportCSRFields)
            {
                const auto Ref{(*Report.RefCSR).*Field.Report};
                const auto Dut{(*Report.DUTCSR).*Field.Report};
                if (Ref == Dut)
                {
                    continue;
                }
                Add(Out, std::format("  CSR   {:<9} DUT={}  REF={}", Field.Name, HexValue(Dut), HexValue(Ref)));
            }
        }
        if (Report.HasTrap)
        {
            std::string Line{std::format("  trap  cause=0x{:x} epc={}", Report.TrapCause, HexValue(Report.TrapEPC))};
            if (Report.TrapTvalAvailable)
            {
                Line += std::format(" tval={}", HexValue(Report.TrapTval));
            }
            Line += std::format(" target={}", HexValue(Report.TrapTarget));
            Add(Out, Line);
        }
        return Out;
    }
}
