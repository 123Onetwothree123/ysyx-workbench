module;
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

export module Platform;

export namespace ysyx_26030103
{
enum class LoadPolicy
{
    ZeroFill,
    RequireFull,
};

inline std::uint32_t LoadLittleEndian32(std::span<const std::uint8_t> memory,
                                        std::size_t offset,
                                        LoadPolicy policy)
{
    if (offset >= memory.size())
    {
        return 0;
    }
    const auto available{memory.size() - offset};
    if (policy == LoadPolicy::RequireFull &&
        available < sizeof(std::uint32_t))
    {
        return 0;
    }
    std::uint32_t value{0};
    std::memcpy(&value,
                memory.data() + offset,
                std::min<std::size_t>(sizeof(std::uint32_t), available));
    return value;
}

// 防下溢的“偏移 + 长度 <= 容量”判定：先比较偏移，确认减法安全后再算
// 剩余容量。参数必须为同一无符号整数类型。零长度允许落在容量末尾
// （Offset == Capacity 时为真），这是下面各调用点共同依赖的边界语义。
template <typename Number>
constexpr bool FitsWithinCapacity(Number Offset, Number Length, Number Capacity)
{
    return Offset <= Capacity && Length <= Capacity - Offset;
}

static_assert(FitsWithinCapacity<std::uintmax_t>(0, 0, 0));
static_assert(!FitsWithinCapacity<std::uintmax_t>(0, 1, 0));
static_assert(FitsWithinCapacity<std::uintmax_t>(4, 0, 4));
static_assert(!FitsWithinCapacity<std::uintmax_t>(5, 0, 4));

// 先比较padding，避免减法回绕
inline bool ImageFitsWindow(std::uintmax_t imageBytes,
                            std::uintmax_t paddingBytes,
                            std::uintmax_t windowBytes)
{
    return FitsWithinCapacity(paddingBytes, imageBytes, windowBytes);
}
}
