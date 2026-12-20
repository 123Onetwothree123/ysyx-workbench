export module DseRunner;
import std;
import CSVResult;
import ThreadPool;
export namespace common
{
    // 替换策略编号；与 cachesim 的 REPL_POLICY 数值一致。
    enum struct ReplacementPolicy : unsigned
    {
        FIFO = 0,
        LRU = 1,
        Random = 2,
    };
    struct ReplacementPolicyInfo
    {
        ReplacementPolicy policy;
        std::string_view name;     // 统计输出 / dcachesim CSV
        std::string_view csv_name; // cachesim DSE CSV 的小写标签
    };
    // 唯一策略清单：新增策略只改这里，数量与遍历顺序自动同步。
    inline constexpr auto ReplacementPolicyTable{std::to_array<ReplacementPolicyInfo>({
        {ReplacementPolicy::FIFO, "FIFO", "fifo"},
        {ReplacementPolicy::LRU, "LRU", "lru"},
        {ReplacementPolicy::Random, "Random", "random"},
    })};
    inline constexpr std::size_t ReplacementPolicyCount{ReplacementPolicyTable.size()};
    // 按表顺序导出策略编号，DSE 枚举时不需要再手工 transform。
    inline auto ReplacementPolicyValues() -> std::array<unsigned, ReplacementPolicyCount>
    {
        std::array<unsigned, ReplacementPolicyCount> values{};
        for (std::size_t index{0}; index < ReplacementPolicyCount; ++index)
        {
            values[index] = std::to_underlying(ReplacementPolicyTable[index].policy);
        }
        return values;
    }
    static_assert(std::to_underlying(ReplacementPolicy::Random) + 1 == ReplacementPolicyCount);
    // 名称表按编号索引，顺序必须与枚举值一致。
    static_assert([]
                  {
    for (std::size_t index{0}; index < ReplacementPolicyCount; ++index)
        {
            if (std::to_underlying(ReplacementPolicyTable[index].policy) != index)
            {
                return false;
            }
        }
    return true; }());
    // 命令行接受的写法；保持原 parse_repl 的可接受集合不变。
    // Random 是策略表显示名，额外接受该写法。
    inline constexpr std::array<std::pair<std::string_view, ReplacementPolicy>, 7>
        ReplacementPolicyAliases{{
            {"fifo", ReplacementPolicy::FIFO},
            {"FIFO", ReplacementPolicy::FIFO},
            {"lru", ReplacementPolicy::LRU},
            {"LRU", ReplacementPolicy::LRU},
            {"random", ReplacementPolicy::Random},
            {"RANDOM", ReplacementPolicy::Random},
            {"Random", ReplacementPolicy::Random},
        }};
    inline auto ParseReplacementPolicy(std::string_view text) -> std::optional<ReplacementPolicy>
    {
        for (const auto &[alias, policy] : ReplacementPolicyAliases)
        {
            if (text == alias)
            {
                return policy;
            }
        }
        return std::nullopt;
    }
    // 按编号取名字；越界直接失败。
    inline auto ReplacementPolicyName(std::size_t value) -> std::string_view
    {
        if (value >= ReplacementPolicyCount)
        {
            throw std::out_of_range(std::format("替换策略编号越界: {}", value));
        }
        return ReplacementPolicyTable[value].name;
    }
    inline auto ReplacementPolicyCsvName(std::size_t value) -> std::string_view
    {
        if (value >= ReplacementPolicyCount)
        {
            throw std::out_of_range(std::format("替换策略编号越界: {}", value));
        }
        return ReplacementPolicyTable[value].csv_name;
    }
    // 组内淘汰：优先填无效项；否则 FIFO 取填充时间最早、LRU 取最后访问时间最早。
    // Random 由调用方 random_index(size) 提供，保留各模型原有随机源。
    // fill_time/access_time 可指向同一字段（dcachesim 用单一 time 字段）。
    template <typename Entry, typename FillTime, typename AccessTime, typename RandomIndex>
    auto SelectVictimIndex(std::span<const Entry> set, ReplacementPolicy policy, FillTime fill_time, AccessTime access_time, RandomIndex random_index) -> std::size_t
    {
        const auto invalid{std::ranges::find_if(set, [](const Entry &entry)
                                                { return !entry.valid; })};
        if (invalid != set.end())
        {
            return static_cast<std::size_t>(invalid - set.begin());
        }
        switch (policy)
        {
        case ReplacementPolicy::FIFO:
            return static_cast<std::size_t>(std::ranges::min_element(set, std::ranges::less{}, fill_time) - set.begin());
        case ReplacementPolicy::LRU:
            return static_cast<std::size_t>(std::ranges::min_element(set, std::ranges::less{}, access_time) - set.begin());
        case ReplacementPolicy::Random:
            return random_index(set.size());
        default:
            throw std::invalid_argument(std::format("非法的替换策略编号: {}", std::to_underlying(policy)));
        }
    }
    // cache 合法相联度：不超过块数且整除块数
    inline auto ValidWays(std::size_t ways, std::size_t num_blocks) -> bool
    {
        return ways > 0 && ways <= num_blocks && num_blocks % ways == 0;
    }
    // 枚举笛卡尔积；make 由索引构造组合，keep 决定是否保留
    template <typename Combo, typename T, typename Make, typename Keep>
    auto EnumerateCombos(std::initializer_list<std::span<const T>> axes, Make make, Keep keep) -> std::vector<Combo>
    {
        std::vector<std::vector<T>> values{};
        values.reserve(axes.size());
        for (auto axis : axes)
        {
            values.emplace_back(axis.begin(), axis.end());
        }
        std::vector<Combo> combos{};
        if (values.empty())
        {
            return combos;
        }
        std::vector<T> index(values.size());
        auto recurse = [&](auto &&self, std::size_t depth) -> void
        {
            if (depth == values.size())
            {
                auto combo{make(std::span<const T>{index})};
                if (keep(combo))
                {
                    combos.push_back(std::move(combo));
                }
                return;
            }
            for (auto value : values[depth])
            {
                index[depth] = value;
                self(self, depth + 1);
            }
        };
        recurse(recurse, 0);
        return combos;
    }
    // 并行评估每个组合；eval(combo, rows) 填满该组合的 rows_per_combo 行
    template <typename Combo, typename Row, typename Eval>
    auto EvalCombos(std::span<const Combo> combos, std::size_t rows_per_combo, Eval eval) -> std::vector<Row>
    {
        std::vector<std::vector<Row>> groups(combos.size());
        ParallelFor(combos.size(), [&](std::size_t i)
                    {
        groups[i].resize(rows_per_combo);
        eval(combos[i], std::span<Row>{groups[i]}); });
        std::vector<Row> rows{};
        rows.reserve(combos.size() * rows_per_combo);
        for (auto &group : groups)
        {
            for (auto &row : group)
            {
                rows.push_back(std::move(row));
            }
        }
        return rows;
    }
    template <typename Row, typename Key>
    void SortByDescending(std::vector<Row> &rows, Key key)
    {
        std::ranges::sort(rows, [&key](const Row &a, const Row &b)
                          { return key(a) > key(b); });
    }
}
