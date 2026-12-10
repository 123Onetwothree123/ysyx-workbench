module;
module npc.sdb.command.infoCommand;
import std;
import npc.ABIRegisterNames;
import npc.Output;
import npc.NPCConfig;
import npc.DUT;
import npc.sdb.NPCEvaluationContext;
import npc.sdb.command.WatchpointPool;
import npc.SimulationContext;

static constexpr std::string_view get_reg_abi_name(std::size_t idx) noexcept
{
    return npc::ABI::Name(idx);
}
enum class RegisterClass
{
    ProgramCounter,
    Zero,
    ReturnAddress,
    StackPointer,
    GlobalPointer,
    ThreadPointer,
    Argument,
    Saved,
    Temporary,
    General,
};

static constexpr RegisterClass ClassifyRegister(std::string_view ArchName,
                                                std::string_view ABIName) noexcept
{
    if (ArchName == "pc")
    {
        return RegisterClass::ProgramCounter;
    }
    // GPR 行的 arch_name 与 abi_name 来自同一下标，二者等价；
    // 这里合并为 Zero，描述只用一次分类。
    if (ArchName == "x0" || ABIName == "zero")
    {
        return RegisterClass::Zero;
    }
    if (ABIName == "ra")
    {
        return RegisterClass::ReturnAddress;
    }
    if (ABIName == "sp")
    {
        return RegisterClass::StackPointer;
    }
    if (ABIName == "gp")
    {
        return RegisterClass::GlobalPointer;
    }
    if (ABIName == "tp")
    {
        return RegisterClass::ThreadPointer;
    }
    if (!ABIName.empty() && ABIName[0] == 'a')
    {
        return RegisterClass::Argument;
    }
    if (!ABIName.empty() && ABIName[0] == 's')
    {
        return RegisterClass::Saved;
    }
    if (!ABIName.empty() && ABIName[0] == 't')
    {
        return RegisterClass::Temporary;
    }
    return RegisterClass::General;
}

static constexpr std::string_view GetRegisterDescription(RegisterClass kind) noexcept
{
    // 数组顺序必须与 RegisterClass 的枚举值一一对应。
    constexpr std::array<std::string_view, 10> descriptions{{
        "程序计数器",
        "零寄存器",
        "返回地址",
        "栈指针",
        "全局指针",
        "线程指针",
        "参数寄存器",
        "保存寄存器",
        "临时寄存器",
        "通用寄存器",
    }};
    return descriptions[static_cast<std::size_t>(kind)];
}

static void PrintGPR(DUT &dut, Output &out)
{
    out.Info("寄存器状态：");

    const auto pc{dut.ReadPC()};
    const auto pc_value{pc ? pc.value() : 0U};
    out.Info("{:<8}  0x{:08x}  {:>10}  {}", "pc", pc_value, pc_value, "程序计数器");

    constexpr std::size_t GprCount{npc::HasE ? 16 : 32};
    for (std::size_t i{0}; i < GprCount; ++i)
    {
        const auto result{dut.ReadGPR(static_cast<std::uint32_t>(i))};
        const auto value{result ? result.value() : 0U};
        const auto abi{get_reg_abi_name(i)};
        const auto arch{std::format("x{}", i)};
        const auto name{std::format("{}/{}", arch, abi)};
        out.Info("{:<8}  0x{:08x}  {:>10}  {}", name, value, value,
                 GetRegisterDescription(ClassifyRegister(arch, abi)));
    }
}

std::string_view infoCommand::name() const noexcept
{
    return "info";
}
SDBCommandUsageList infoCommand::usage() const noexcept
{
    if constexpr (npc::HasWatchpoint)
    {
        static const SDBCommandUsage entries[]{
            {"r", "打印通用寄存器"},
            {"w", "打印监视点状态"}};
        return entries;
    }
    else
    {
        static const SDBCommandUsage entries[]{
            {"r", "打印通用寄存器"}};
        return entries;
    }
}
SDBCommandResult infoCommand::execute(SDBCommandContext &context, std::string_view args)
{
    auto &out{context.GetSimulation().Out()};
    if (args == "r")
    {
        PrintGPR(context.GetDUT(), out);
        return SDBCommandResult::Continue;
    }
    if constexpr (npc::HasWatchpoint)
    {
        if (args == "w")
        {
            NPCEvaluationContext EvalContext{context.GetDUT()};
            context.GetSimulation().Watchpoints().PrintAllWatchpoints(EvalContext);
            return SDBCommandResult::Continue;
        }
        out.Info("用法：info r 或 info w");
    }
    else
    {
        out.Info("用法：info r（监视点未启用）");
    }
    return SDBCommandResult::Continue;
}
