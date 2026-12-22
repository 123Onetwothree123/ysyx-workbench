module;
module npc.DebugStateMirror;
import std;
import npc.NPCConfig;
namespace npc
{
    std::expected<void, std::string> CheckGPRIndex(std::uint32_t index)
    {
        if (index >= GprCount)
        {
            return std::unexpected{std::format("GPR编号超出 RV32E 的 x0-x15: {0}", index)};
        }
        return {};
    }
    void DebugStateMirror::SetGPR(std::uint32_t index, XWord value)
    {
        if (index > 0 && index < gpr_.size())
        {
            gpr_[index] = value;
        }
        gpr_[0] = 0;
    }
    void DebugStateMirror::SetPC(XWord pc)
    {
        pc_ = pc;
    }
    std::expected<XWord, std::string>
    DebugStateMirror::ReadCachedGPR(std::uint32_t index) const
    {
        if (const auto check{CheckGPRIndex(index)}; !check)
        {
            return std::unexpected{check.error()};
        }
        return gpr_[index];
    }
    XWord DebugStateMirror::ReadCachedPC() const noexcept
    {
        return pc_;
    }
    void DebugStateMirror::RefreshGPR(
        const std::function<XWord(std::uint32_t)> &read)
    {
        for (std::uint32_t index{0}; index < gpr_.size(); ++index)
        {
            gpr_[index] = read(index);
        }
        gpr_[0] = 0;
    }
}
