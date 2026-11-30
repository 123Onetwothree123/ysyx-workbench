module;
#include <cstdint>
module DCache;
import std;
import Math;
import DseRunner;
import DCacheConfig;
import AccessRecord;

DCache::DCache(const DCacheConfig& config, common::ReplacementPolicy policy)
    : geometry{config.get_block_size(), config.get_num_blocks(), config.get_ways()}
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
