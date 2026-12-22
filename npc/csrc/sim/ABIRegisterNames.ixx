module;
// 保留fp也是x8寄存器的别名
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
export module npc.ABIRegisterNames;
export namespace npc::ABI
{
    inline constexpr std::array<std::string_view, 16> RegisterNames{
        "zero",
        "ra",
        "sp",
        "gp",
        "tp",
        "t0",
        "t1",
        "t2",
        "s0",
        "s1",
        "a0",
        "a1",
        "a2",
        "a3",
        "a4",
        "a5",
    };
    [[nodiscard]] constexpr std::string_view Name(std::size_t Index) noexcept
    {
        return Index < RegisterNames.size() ? RegisterNames[Index] : std::string_view{};
    }
    // 别名不参与显示，只用于反查寄存器编号
    inline constexpr std::array<std::string_view, 1> FramePointerAliases{"fp"};
    [[nodiscard]] constexpr std::span<const std::string_view>
    AliasNames(std::size_t Index) noexcept
    {
        if (Index == 8)
        {
            return FramePointerAliases;
        }
        return {};
    }
    [[nodiscard]] constexpr std::optional<std::uint32_t> IndexFromAbiName(std::string_view RegisterName) noexcept
    {
        for (std::size_t index{0}; Index < RegisterNames.size(); ++index)
        {
            if (RegisterNames[index] == RegisterName)
            {
                return static_cast<std::uint32_t>(index);
            }
            for (const auto alias : AliasNames(index))
            {
                if (alias == RegisterName)
                {
                    return static_cast<std::uint32_t>(index);
                }
            }
        }
        return std::nullopt;
    }
}
