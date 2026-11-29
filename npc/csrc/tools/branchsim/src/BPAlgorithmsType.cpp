module BPAlgorithmsType;
import std;
import BPAlgorithmBase;
import AlwaysJump;
import BTFN;
import BTFNSharedJal;
import BTFNSplitJal;
import BTFNSplitJalRAS;
import BPConfig;

namespace
{
using AlgorithmFactory = auto (*)(const BPConfig&) -> std::unique_ptr<BPAlgorithmBase>;
template <typename Algorithm>
auto MakeAlgorithm(const BPConfig& config) -> std::unique_ptr<BPAlgorithmBase>
{
    return std::make_unique<Algorithm>(config);
}
// 唯一算法清单：新增算法只改这里，Count() 自动同步。
constexpr AlgorithmFactory AlgorithmFactories[]{
    MakeAlgorithm<AlwaysJump>,
    MakeAlgorithm<BTFN>,
    MakeAlgorithm<BTFNSharedJal>,
    MakeAlgorithm<BTFNSplitJal>,
    MakeAlgorithm<BTFNSplitJalRAS>,
};
}
BPAlgorithmsType::BPAlgorithmsType(const BPConfig& config)
{
    algos.reserve(std::size(AlgorithmFactories));
    for (const auto make : AlgorithmFactories)
        algos.push_back(make(config));
}
auto BPAlgorithmsType::Count() noexcept -> std::size_t
{
    return std::size(AlgorithmFactories);
}
auto BPAlgorithmsType::begin() const noexcept
{
    return algos.begin();
}
auto BPAlgorithmsType::end() const noexcept
{
    return algos.end();
}
std::size_t BPAlgorithmsType::size() const noexcept
{
    return algos.size();
}
BPAlgorithmBase& BPAlgorithmsType::operator[](std::size_t i) const
{
    return *algos[i];
}
