module;

// 唯一 ABI 寄存器名称表。
//
// 规范名选 "s0"（RISC-V psABI 的整数 ABI 名）；"fp" 只是 x8 的别名，
// 仍可被 SDB 解析器接受。显示处统一使用规范名，避免出现 "s0/fp" 这类
// 只存在于一处输出里的合成名称。
//
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
export module npc.ABIRegisterNames;
export namespace npc::ABI
{
    // RV32E 寄存器名称表：x0-x15。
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
    // 别名不参与显示，只用于反查寄存器编号。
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
    [[nodiscard]] constexpr std::optional<std::uint32_t>
    IndexFromAbiName(std::string_view RegisterName) noexcept
    {
        for (std::size_t Index{0}; Index < RegisterNames.size(); ++Index)
        {
            if (RegisterNames[Index] == RegisterName)
            {
                return static_cast<std::uint32_t>(Index);
            }
            for (const auto Alias : AliasNames(Index))
            {
                if (Alias == RegisterName)
                {
                    return static_cast<std::uint32_t>(Index);
                }
            }
        }
        return std::nullopt;
    }
}
