module;
#include <charconv>
#include <system_error>
module npc.sdb.RegisterName;
import npc.ABIRegisterNames;
import npc.NPCConfig;
std::string_view StripRegisterPrefix(std::string_view name)
{
    if (!name.empty() && name.front() == '$')
    {
        name.remove_prefix(1);
    }
    return name;
}
bool IsProgramCounterName(std::string_view name)
{
    name = StripRegisterPrefix(name);
    return name == "pc";
}
std::optional<std::uint32_t> RegisterNameToIndex(std::string_view name)
{
    name = StripRegisterPrefix(name);
    if (name.empty() || name == "pc")
    {
        return std::nullopt;
    }
    // "0" 是寄存器零的额外数字写法；"zero" 由 ABI 名称表提供，不在此重复。
    if (name == "0")
    {
        return 0;
    }
    if (name.size() >= 2 && name.front() == 'x')
    {
        auto Index{std::uint32_t{0}};
        const auto *Begin{name.data() + 1};
        const auto End{name.data() + name.size()};
        const auto [Ptr, Ec]{std::from_chars(Begin, End, Index, 10)};
        if (Ec == std::errc{} && Ptr == End && Index < npc::GprCount)
        {
            return Index;
        }
        return std::nullopt;
    }
    // 唯一 ABI 名称表（模块 npc.ABIRegisterNames）同时接受规范名和
    // s0/fp 这类别名；输出显示只使用规范名。
    return npc::ABI::IndexFromAbiName(name);
}
