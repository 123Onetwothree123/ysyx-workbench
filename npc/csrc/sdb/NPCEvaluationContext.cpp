module npc.sdb.NPCEvaluationContext;
import npc.sdb.RegisterName;
import npc.expressions.ExpressionError;
NPCEvaluationContext::NPCEvaluationContext(DUT &InputDUT) : dut{InputDUT}
{
}
std::uint32_t NPCEvaluationContext::ReadMemory(std::uint32_t address, std::size_t size) const
{
    auto result{dut.ReadMemory(address, size)};
    if (!result)
    {
        throw ExpressionError(std::format("读取内存失败 0x{:08x}：{}", address, result.error()));
    }
    return static_cast<std::uint32_t>(*result);
}
std::uint32_t NPCEvaluationContext::GetPC() const
{
    return dut.ReadPC().value();
}
std::uint32_t NPCEvaluationContext::ReadRegister(std::string_view name) const
{
    if (IsProgramCounterName(name))
    {
        return dut.ReadPC().value();
    }
    auto index{RegisterNameToIndex(name)};
    if (!index)
    {
        throw ExpressionError(std::format("{}是无效的寄存器名字", std::string(name)));
    }
    return dut.ReadGPR(*index).value();
}
