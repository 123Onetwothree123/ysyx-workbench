module DCachesType;
import std;
import DseRunner;
import DCache;
import DCacheConfig;

DCachesType::DCachesType(const DCacheConfig& config)
{
    caches.reserve(common::ReplacementPolicyCount);
    for (const auto& info : common::ReplacementPolicyTable)
        caches.push_back(std::make_unique<DCache>(config, info.policy));
}
auto DCachesType::Count() noexcept -> std::size_t
{
    return common::ReplacementPolicyCount;
}
std::size_t DCachesType::size() const noexcept
{
    return caches.size();
}
DCache& DCachesType::operator[](std::size_t i) const
{
    return *caches[i];
}
