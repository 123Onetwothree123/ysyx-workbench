module;
export module npc.difftest.DifftestCPUState;
import npc.NPCConfig;
import std;
import npc.DUT;
export class DifftestCPUState
{
public:
    [[nodiscard]] npc::XWord GetGPR(std::size_t Index) const;
    void SetGPR(std::size_t Index, npc::XWord Value);
    [[nodiscard]] npc::XWord GetPC() const;
    /// @brief 设置程序计数器PC的值
    /// @param Value 要设置的PC值
    void SetPC(npc::XWord Value);
    /// @brief 从DUT顶层读出全部寄存器状态（32 槽 ABI + PC）
    /// @param Top Verilator生成的顶层模块引用
    /// @return 包含GPR和PC的CPU状态快照
    static DifftestCPUState ReadDUTState(DUT &dut);
    /// @brief 逐寄存器比对 REF（this）与 DUT 状态；只判定，不打印
    /// @param DUT DUT 寄存器状态
    /// @return 全部一致返回 true，否则返回 false
    [[nodiscard]] bool CheckRegs(const DifftestCPUState &DUT) const;
    /// @brief 获取DIFFTEST_TO_DUT方向值（用于difftest_regcpy）
    /// @return 方向常量 0
    [[nodiscard]] static int GetDirectionToDUT();
    /// @brief 获取DIFFTEST_TO_REF方向值（用于difftest_regcpy）
    /// @return 方向常量 1
    [[nodiscard]] static int GetDirectionToRef();

private:
    std::array<npc::XWord, 32> gpr{}; ///< 32 个 ABI 槽位；RV32E 物理上只有 x0-x15，x16-x31 固定为 0
    npc::XWord pc{};
    enum Direction
    {
        DIFFTEST_TO_DUT = 0,
        DIFFTEST_TO_REF = 1,
    };
};
