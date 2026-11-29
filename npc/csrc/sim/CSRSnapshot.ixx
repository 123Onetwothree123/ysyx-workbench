module;

// CSR 快照的共享字段定义。
//
// DiffTest 的 DifftestCSRState 与 NEMU REF 共享内存布局，不能把几套结构
// 合并成一个；这里只共享“字段名/顺序”这一层定义，由 constexpr 描述数组
// 导出，避免 X-macro（宏无法跨模块导出，且宏文件不会进 BMJ）。
//
// 全局模块片段只用标准头，不 import std：保持与其它共享模块一致的
// 编译方式（不需要 std 模块即可解析）。
#include <cstddef>
#include <string_view>

export module npc.CSRSnapshot;
import npc.NPCConfig;

export namespace npc::CSR
{

// 与 NEMU REF 共享的 CSR ABI：成员名/顺序/大小固定，禁止重排；
// 成员名保持小写以兼容 DiffTest 的 ABI。
struct CoreState
{
    npc::XWord mstatus{};
    npc::XWord mtvec{};
    npc::XWord mepc{};
    npc::XWord mcause{};

    [[nodiscard]] friend constexpr bool
    operator==(const CoreState &, const CoreState &) = default;
};

// 字段描述：显示名 + 成员指针。数组顺序即 ABI 顺序。
struct CoreField
{
    std::string_view Name;
    npc::XWord CoreState::*Member;
};

inline constexpr CoreField CoreFields[]{
    {"mstatus", &CoreState::mstatus},
    {"mtvec", &CoreState::mtvec},
    {"mepc", &CoreState::mepc},
    {"mcause", &CoreState::mcause},
};

} // namespace npc::CSR
