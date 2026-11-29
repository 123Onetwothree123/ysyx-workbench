// Shared address-layout validation and configuration helpers for the NPC
// build tools (build_dtb, pack_linux_image).
//
// The tools used to carry private copies of the same range/overlap checks.
// Keeping them here makes the failure semantics identical: every message
// carries the concrete region name and the [start, end) pair involved.
//
// Default values still come from the generated NPCConfigDefaults.h at the
// call site; this module only centralises how a value is read (environment
// first, then the effective JSON config, then the caller-supplied fallback).

export module npc.AddressLayout;

import std;
import npc.buildtools;

export namespace npc::AddressLayout {

using npc::linux_image::ConfigReader;
using npc::linux_image::checkedAdd;
using npc::linux_image::hexU64;

// A named half-open address range [Start, Start + Length).
//
// Alignment == 0 means "no alignment constraint".  When Alignment is set,
// RequireAligned(Region) reports AlignmentLabel (for example "4 KiB") and
// appends AlignmentNote to the error message.
struct Region {
    std::string Name;
    std::uint64_t Start = 0;
    std::uint64_t Length = 0;
    std::uint64_t Alignment = 0;
    std::string AlignmentLabel;
    std::string AlignmentNote;

    [[nodiscard]] std::uint64_t End() const
    {
        return checkedAdd(Start, Length, Name);
    }

    [[nodiscard]] bool IsEmpty() const { return Length == 0; }
};

inline Region MakeRegion(std::string Name, std::uint64_t Start,
                         std::uint64_t Length, std::uint64_t Alignment = 0,
                         std::string AlignmentLabel = {},
                         std::string AlignmentNote = {})
{
    return {std::move(Name), Start, Length, Alignment,
            std::move(AlignmentLabel), std::move(AlignmentNote)};
}

inline std::string DescribeAlignment(std::uint64_t Alignment)
{
    switch (Alignment) {
    case 4096:
        return "4 KiB";
    case 8:
        return "8 字节";
    default:
        return std::to_string(Alignment) + " 字节";
    }
}

inline void RequirePositive(std::uint64_t Value, const std::string &Name)
{
    if (Value == 0)
        throw std::runtime_error(Name + " 必须为正");
}

inline void RequireAtLeast(std::uint64_t Value, std::uint64_t Minimum,
                           const std::string &Name,
                           const std::string &MinimumName)
{
    if (Value < Minimum)
        throw std::runtime_error(Name + "=" + hexU64(Value) + " 低于 " +
                                 MinimumName + " " + hexU64(Minimum));
}

inline void RequireAligned(std::uint64_t Value, std::uint64_t Alignment,
                           const std::string &Name,
                           std::string AlignmentLabel = {},
                           const std::string &AlignmentNote = {})
{
    if (Alignment == 0)
        return;
    if (AlignmentLabel.empty())
        AlignmentLabel = DescribeAlignment(Alignment);
    if (Value % Alignment != 0)
        throw std::runtime_error(Name + "=" + hexU64(Value) + " 必须按 " +
                                 AlignmentLabel + " 对齐" + AlignmentNote);
}

inline void RequireAligned(const Region &Range)
{
    RequireAligned(Range.Start, Range.Alignment, Range.Name,
                   Range.AlignmentLabel, Range.AlignmentNote);
}

inline void RequireWithin(const Region &Range, const Region &Container)
{
    const auto RangeEnd = Range.End();
    const auto ContainerEnd = Container.End();
    if (Range.Start < Container.Start || RangeEnd > ContainerEnd)
        throw std::runtime_error(
            Range.Name + " 范围 [" + hexU64(Range.Start) + ", " +
            hexU64(RangeEnd) + ") 超出 " + Container.Name + " [" +
            hexU64(Container.Start) + ", " + hexU64(ContainerEnd) + ")");
}

inline void RequireNoOverlap(const Region &Left, const Region &Right)
{
    const auto LeftEnd = Left.End();
    const auto RightEnd = Right.End();
    if (Left.Start < RightEnd && Right.Start < LeftEnd)
        throw std::runtime_error(
            Left.Name + " [" + hexU64(Left.Start) + ", " + hexU64(LeftEnd) +
            ") 与 " + Right.Name + " [" + hexU64(Right.Start) + ", " +
            hexU64(RightEnd) + ") 重叠");
}

inline std::string RequireYesNo(const std::string &Name,
                                const std::string &Value)
{
    if (Value != "y" && Value != "n")
        throw std::runtime_error(Name + "='" + Value +
                                 "' 非法（只允许 y/n）");
    return Value;
}

inline std::string EnvironmentOrConfig(const char *EnvironmentName,
                                       ConfigReader &Config,
                                       const char *Key,
                                       const std::string &Fallback)
{
    const auto EnvironmentValue = npc::linux_image::envValue(EnvironmentName);
    return !EnvironmentValue.empty() ? EnvironmentValue
                                     : Config.value(Key, Fallback);
}

inline std::string BooleanEnvironmentOrConfig(const char *EnvironmentName,
                                              ConfigReader &Config,
                                              const char *Key, bool Fallback)
{
    const auto EnvironmentValue = npc::linux_image::envValue(EnvironmentName);
    if (!EnvironmentValue.empty())
        return EnvironmentValue;
    return Config.boolean(Key, Fallback) ? "y" : "n";
}

inline std::string FallbackEnvironmentOrConfig(const char *PrimaryName,
                                               const char *SecondaryName,
                                               ConfigReader &Config,
                                               const char *Key,
                                               const std::string &Fallback)
{
    const auto Primary = npc::linux_image::envValue(PrimaryName);
    if (!Primary.empty())
        return Primary;
    const auto Secondary = npc::linux_image::envValue(SecondaryName);
    if (!Secondary.empty())
        return Secondary;
    return Config.value(Key, Fallback);
}

inline std::string
FallbackBooleanEnvironmentOrConfig(const char *PrimaryName,
                                   const char *SecondaryName,
                                   ConfigReader &Config, const char *Key,
                                   bool Fallback)
{
    const auto Primary = npc::linux_image::envValue(PrimaryName);
    if (!Primary.empty())
        return Primary;
    const auto Secondary = npc::linux_image::envValue(SecondaryName);
    if (!Secondary.empty())
        return Secondary;
    return Config.boolean(Key, Fallback) ? "y" : "n";
}

} // namespace npc::AddressLayout
