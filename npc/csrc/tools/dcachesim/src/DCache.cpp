module;
#include <cstdint>
module DCache;
import std;
import Math;
import DseRunner;
import DCacheConfig;
import AccessRecord;

DCache::DCache(const DCacheConfig& config, common::ReplacementPolicy policy)
    : index_bits{CeilingLog2(config.get_num_blocks() / config.get_ways())}
    , offset_bits{CeilingLog2(config.get_block_size())}
    , ways{config.get_ways()}
    , policy{policy}
{
    auto SetsNumber{std::size_t{1} << index_bits};
    sets_flat.resize(SetsNumber * ways);
    sets = std::mdspan{sets_flat.data(), SetsNumber, ways};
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
    const auto tag{rec.GetAddr() >> offset_bits};
    const auto index{static_cast<std::size_t>(tag & static_cast<Addr>((std::size_t{1} << index_bits) - 1))};
    const std::span<entry> set{sets.data_handle() + index * ways, ways};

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
