module;
#include <cstdint>
module DCache;
import std;
import Math;
import DseRunner;
import DCacheConfig;
import AccessRecord;

namespace
{
auto MakeGeometry(const DCacheConfig& config) -> CacheGeometry
{
    const auto block_size{config.get_block_size()};
    const auto num_blocks{config.get_num_blocks()};
    const auto ways{config.get_ways()};
    if (!std::has_single_bit(block_size))
        throw std::runtime_error(std::format(
            "DCache block_size 必须是大于 0 的 2 的幂: {}", block_size));
    if (!std::has_single_bit(num_blocks))
        throw std::runtime_error(std::format(
            "DCache num_blocks 必须是大于 0 的 2 的幂: {}", num_blocks));
    if (ways == 0)
        throw std::runtime_error(std::format("DCache ways 必须大于 0: {}", ways));
    if (ways > num_blocks)
        throw std::runtime_error(std::format(
            "DCache ways ({}) 不能大于 num_blocks ({})", ways, num_blocks));
    if (num_blocks % ways != 0)
        throw std::runtime_error(std::format(
            "DCache num_blocks ({}) 必须能被 ways ({}) 整除", num_blocks, ways));
    return CacheGeometry{block_size, num_blocks, ways};
}
}

DCache::DCache(const DCacheConfig& config, common::ReplacementPolicy policy)
    : geometry{MakeGeometry(config)}
    , policy{policy}
{
    sets_flat.resize(geometry.num_sets * geometry.ways);
    sets = std::mdspan{sets_flat.data(), geometry.num_sets, geometry.ways};
}

void DCache::fill(entry& e, Addr tag)
{
    e.valid = true;
    e.tag = tag;
    e.time = tick;
}
AccessOutcome DCache::access(const AccessRecord& rec)
{
    ++tick;
    const auto tag{geometry.Tag(rec.GetAddr())};
    const auto index{geometry.Index(tag)};
    const std::span<entry> set{sets.data_handle() + index * geometry.ways, geometry.ways};

    if (const auto it{std::ranges::find_if(set, [tag](const entry& e) { return e.valid && e.tag == tag; })}; it != set.end())
    {
        if (policy == common::ReplacementPolicy::LRU)
        {
            it->time = tick;
        }
        return {true, false};
    }

    // write-through：写 miss 不分配，写 hit 仅更新镜像。
    if (rec.GetIsWrite())
    {
        return {false, false};
    }

    // FIFO 只在填充时写 time，LRU 命中时也更新，故两策略共用同一字段。
    const auto victim{common::SelectVictimIndex<entry>(
        set, policy, &entry::time, &entry::time,
        [this](std::size_t size)
        {
            return std::uniform_int_distribution<std::size_t>{0, size - 1}(rng_);
        })};
    fill(set[victim], tag);
    return {false, false};
}
std::string_view DCache::GetName() const
{
    return common::ReplacementPolicyName(std::to_underlying(policy));
}
