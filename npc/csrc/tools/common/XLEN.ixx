export module XLEN;
import std;

// CONFIG_XLEN 由构建系统注入，地址宽度随目标 XLEN 变化。
export inline constexpr unsigned XLEN = CONFIG_XLEN;
static_assert(XLEN == 32 || XLEN == 64, "CONFIG_XLEN 必须是 32 或 64");

export using Address = std::conditional_t<XLEN == 64, std::uint64_t, std::uint32_t>;
