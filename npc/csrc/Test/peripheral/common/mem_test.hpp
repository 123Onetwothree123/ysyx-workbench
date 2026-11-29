#ifndef PERIPHERAL_COMMON_MEM_TEST_HPP
#define PERIPHERAL_COMMON_MEM_TEST_HPP
#include <cstddef>
#include <cstdint>
#include <expected>

namespace npc_test {

// 单个宽度的走查结果。带日志回调的 mem_test 每完成一个宽度就发送一条，
// 让调用方可以在不复制算法的情况下保留自己的 PASS/FAIL 输出格式。
struct MemTestStep
{
    std::size_t Width;        // 本次走查的访问宽度（sizeof(T)）
    std::size_t Bytes;        // 实际参与走查的字节数
    bool Passed;
    std::uintptr_t Address;   // 失败地址；通过时为 0
    std::uint64_t Expected;   // 失败时的期望值
    std::uint64_t Actual;     // 失败时的实际值
};

namespace detail {

template <typename T, typename Log>
std::expected<void, std::uintptr_t> test_width(std::uintptr_t begin, std::size_t length, Log &&log)
{
    const std::size_t bytes{(length / sizeof(T)) * sizeof(T)};
    for (std::size_t offset{0}; offset + sizeof(T) <= length; offset += sizeof(T))
    {
        const std::uintptr_t address{begin + offset};
        auto *memory{reinterpret_cast<volatile T *>(address)};
        *memory = static_cast<T>(address);
    }
    for (std::size_t offset{0}; offset + sizeof(T) <= length; offset += sizeof(T))
    {
        const std::uintptr_t address{begin + offset};
        auto *memory{reinterpret_cast<volatile T *>(address)};
        const auto expected{static_cast<T>(address)};
        const auto actual{*memory};
        if (actual != expected)
        {
            log(MemTestStep{sizeof(T), bytes, false, address,
                            static_cast<std::uint64_t>(expected),
                            static_cast<std::uint64_t>(actual)});
            return std::unexpected(address);
        }
    }
    log(MemTestStep{sizeof(T), bytes, true, 0, 0, 0});
    return {};
}

struct NoLog
{
    void operator()(const MemTestStep &) const noexcept {}
};

} // namespace detail

// 原有接口：遇到第一个错误立即返回，不产生日志。
inline std::expected<void, std::uintptr_t> mem_test(std::uintptr_t begin, std::size_t length)
{
    detail::NoLog log;
    if (auto result{detail::test_width<std::uint8_t>(begin, length, log)}; !result)
    {
        return result;
    }
    if (auto result{detail::test_width<std::uint16_t>(begin, length, log)}; !result)
    {
        return result;
    }
    if (auto result{detail::test_width<std::uint32_t>(begin, length, log)}; !result)
    {
        return result;
    }
    return detail::test_width<std::uint64_t>(begin, length, log);
}

// 带日志接口：8/16/32/64 位四个宽度全部走完，每个宽度结束时调用一次
// log(MemTestStep)；返回第一个失败的地址。
template <typename Log>
std::expected<void, std::uintptr_t> mem_test(std::uintptr_t begin, std::size_t length, Log &&log)
{
    std::expected<void, std::uintptr_t> first_error{};
    auto run{[&](auto &&result) {
        if (!result && first_error)
        {
            first_error = result;
        }
    }};
    run(detail::test_width<std::uint8_t>(begin, length, log));
    run(detail::test_width<std::uint16_t>(begin, length, log));
    run(detail::test_width<std::uint32_t>(begin, length, log));
    run(detail::test_width<std::uint64_t>(begin, length, log));
    return first_error;
}

} // namespace npc_test

#endif
