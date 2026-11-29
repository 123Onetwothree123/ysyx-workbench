export module Math;
import std;

// 返回满足 2^result >= value 的最小 result；value 为 0 或 1 时返回 0。
export inline constexpr auto CeilingLog2(std::size_t value) -> std::size_t
{
    return value <= 1 ? 0 : std::bit_width(value - 1);
}
