module;
export module npc.DebugStateMirror;
import std;
import npc.NPCConfig;
export namespace npc
{
    // GPR 共 16 个：RV32E 的 x0-x15。
    [[nodiscard]] std::expected<void, std::string>
    CheckGPRIndex(std::uint32_t index);
    // GPR/PC 的软件退休镜像。
    class DebugStateMirror
    {
    public:
        void SetGPR(std::uint32_t index, XWord value);
        void SetPC(XWord pc);
        [[nodiscard]] std::expected<XWord, std::string>
        ReadCachedGPR(std::uint32_t index) const;
        [[nodiscard]] XWord ReadCachedPC() const noexcept;
        // 复位后/最终边界的一次性物理寄存器扫描。
        void RefreshGPR(const std::function<XWord(std::uint32_t)> &read);

    private:
        std::array<XWord, GprCount> gpr_{};
        XWord pc_{0};
    };
}
