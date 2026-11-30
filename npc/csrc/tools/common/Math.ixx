export module Math;
import std;

// 返回满足 2^result >= value 的最小 result；value 为 0 或 1 时返回 0。
export inline constexpr auto CeilingLog2(std::size_t value) -> std::size_t
{
    return value <= 1 ? 0 : std::bit_width(value - 1);
}

// 组相联 cache 的地址切分：偏移位、组索引位、组数。
export struct CacheGeometry
{
    std::size_t block_size{};
    std::size_t num_blocks{};
    std::size_t ways{};
    std::size_t offset_bits{};
    std::size_t index_bits{};
    std::size_t num_sets{};

    CacheGeometry(std::size_t blockSize, std::size_t numBlocks, std::size_t waysCount)
        : block_size{blockSize}
        , num_blocks{numBlocks}
        , ways{waysCount}
        , offset_bits{CeilingLog2(blockSize)}
        , index_bits{CeilingLog2(numBlocks / waysCount)}
        , num_sets{std::size_t{1} << CeilingLog2(numBlocks / waysCount)}
    {}

    template <typename Address>
    [[nodiscard]] auto Tag(Address address) const -> Address
    {
        return static_cast<Address>(address >> offset_bits);
    }

    template <typename Address>
    [[nodiscard]] auto Index(Address tag) const -> std::size_t
    {
        return num_sets > 1 ? static_cast<std::size_t>(tag) & (num_sets - 1) : 0;
    }
};
