module npc.sdb.command.WatchpointPool;
import std;
import npc.Output;
import npc.sdb.RegisterName;

namespace
{
Output &OutOf(Output *Target)
{
    static Output fallback;
    return Target != nullptr ? *Target : fallback;
}
}

void WatchpointPool::SetOutput(Output &Out) noexcept
{
    output = &Out;
}
WatchpointPool::WatchpointPool()
{
    watchpoints.resize(MaxWatchpoints);
    FreeWatchpointIndices.resize(MaxWatchpoints);
    std::iota(FreeWatchpointIndices.begin(), FreeWatchpointIndices.end(), std::size_t{0});
    for (std::size_t i{0}; i < MaxWatchpoints; ++i)
    {
        watchpoints[i].SetNO(i);
    }
}
Watchpoint *WatchpointPool::GetWatchpoint(std::size_t NO)
{
    if (NO >= watchpoints.size())
    {
        OutOf(output).Error("GetWatchpoint的参数的监视点编号{0}都直接超出范围了", NO);
        return nullptr;
    }
    return &watchpoints[NO];
}
const std::vector<Watchpoint> &WatchpointPool::GetAllWatchpoints() const noexcept
{
    return watchpoints;
}
std::size_t WatchpointPool::GetMaxWatchpoints() const noexcept
{
    return watchpoints.size();
}
Watchpoint *WatchpointPool::CreateWatchpoint(const std::string &expression, std::size_t InitialValue)
{
    if (FreeWatchpointIndices.empty())
    {
        OutOf(output).Error("CreateWatchpoint失败了，因为vector里面没有空闲的监视点槽位了");
        return nullptr;
    }
    auto NO{FreeWatchpointIndices.back()};
    Watchpoint &wp{watchpoints[NO]};
    wp.SetNO(NO);
    wp.SetExpression(expression);
    wp.SetOldValue(InitialValue);
    wp.SetPC(0);
    wp.SetHasPC(false);
    wp.SetEnabled(true);
    FreeWatchpointIndices.pop_back();
    UsedWatchpointIndices.push_back(NO);
    return &wp;
}
bool WatchpointPool::DeleteWatchpoint(std::size_t NO)
{
    if (NO >= watchpoints.size())
    {
        OutOf(output).Error("DeleteWatchpoint监视点编号{0}超出范围", NO);
        return false;
    }
    auto it{std::ranges::find(UsedWatchpointIndices, NO)};
    if (it == UsedWatchpointIndices.end())
    {
        OutOf(output).Error("DeleteWatchpoint: 监视点{0}不在使用中", NO);
        return false;
    }
    // 保险起见，手动复位
    watchpoints[NO].SetEnabled(false);
    watchpoints[NO].SetExpression("");
    watchpoints[NO].SetOldValue(0);
    watchpoints[NO].SetPC(0);
    watchpoints[NO].SetHasPC(0);
    UsedWatchpointIndices.erase(it);
    FreeWatchpointIndices.push_back(NO);
    return true;
}
bool WatchpointPool::CheckAll(const EvaluationContext &context)
{
    // The normal fast path has no watchpoints.  In particular, do not call
    // GetPC(), which reaches DUT::eval(), once per retired instruction merely
    // because WATCHPOINT support was compiled in.
    if (UsedWatchpointIndices.empty() ||
        std::ranges::none_of(UsedWatchpointIndices,
                            [&](std::size_t no) {
                                return watchpoints[no].IsEnabled();
                            }))
        return false;

    expressions expression;
    auto CurrentPC{context.GetPC()};
    bool triggered{false};
    for (std::size_t NO : UsedWatchpointIndices
                          | std::views::filter([&](std::size_t no) { return watchpoints[no].IsEnabled(); }))
    {
        auto &wp{watchpoints[NO]};
        auto result{expression.evaluate(wp.GetExpression(), context)};
        if (!result)
        {
            OutOf(output).Error("监视点{}表达式求值失败：{}", NO, result.error());
            continue;
        }
        auto newValue{*result};
        if (newValue != static_cast<std::uint64_t>(wp.GetOldValue()))
        {
            OutOf(output).Info("监视点{}触发：{} = 0x{:x}（旧值 0x{:x}）", NO, wp.GetExpression(), newValue, static_cast<std::uint64_t>(wp.GetOldValue()));
            wp.SetOldValue(newValue);
            wp.SetPC(CurrentPC);
            wp.SetHasPC(true);
            triggered = true;
        }
    }
    return triggered;
}
static const char *skip_leading_spaces(const char *s)
{
    while (*s != '\0' && std::isspace(static_cast<unsigned char>(*s)))
    {
        s++;
    }
    return s;
}
static const char *get_watchpoint_type_name(const char *expr)
{
    auto p{skip_leading_spaces(expr)};
    if (*p == '*')
    {
        return "解引用";
    }
    const bool HasDollarPrefix{*p == '$'};
    const auto *NameStart{p + (HasDollarPrefix ? 1 : 0)};
    auto *NameEnd{NameStart};
    while (*NameEnd != '\0' &&
           (std::isalnum(static_cast<unsigned char>(*NameEnd)) || *NameEnd == '_'))
    {
        NameEnd++;
    }
    const std::string_view name{NameStart, static_cast<std::size_t>(NameEnd - NameStart)};
    const auto *AfterName{skip_leading_spaces(NameEnd)};
    if (*AfterName == '\0' && !name.empty())
    {
        const bool IsNumeric{std::isdigit(static_cast<unsigned char>(name.front())) != 0};
        if (HasDollarPrefix ||
            (!IsNumeric && (IsProgramCounterName(name) || RegisterNameToIndex(name).has_value())))
        {
            return "寄存器";
        }
    }
    for (p = NameEnd; *p != '\0'; p++)
    {
        if (std::strchr("+-*/()=!&|%^<>", *p) != nullptr)
        {
            return "表达式";
        }
    }
    return "常量";
}
void WatchpointPool::PrintAllWatchpoints(const EvaluationContext &context) const
{
    auto &out{OutOf(output)};
    if (UsedWatchpointIndices.empty())
    {
        out.Info("没有监视点。");
        return;
    }
    std::vector<const Watchpoint *> wps;
    wps.reserve(UsedWatchpointIndices.size());
    for (std::size_t no : UsedWatchpointIndices)
    {
        wps.push_back(&watchpoints[no]);
    }
    std::ranges::sort(wps, {}, [](const Watchpoint *wp)
                      { return wp->GetNO(); });
    expressions ExpressionEvaluate;
    struct EvalResult
    {
        bool success{false};
        std::uint64_t current_val{0};
        bool changed{false};
    };
    std::vector<EvalResult> evals(wps.size());
    for (std::size_t i{0}; i < wps.size(); i++)
    {
        const auto *wp{wps[i]};
        if (!wp->IsEnabled())
        {
            evals[i] = {false, static_cast<std::uint64_t>(wp->GetOldValue()), false};
            continue;
        }
        auto result{ExpressionEvaluate.evaluate(wp->GetExpression(), context)};
        if (result)
        {
            const auto val{result.value()};
            evals[i] = {true, val, val != static_cast<std::uint64_t>(wp->GetOldValue())};
        }
        else
        {
            evals[i] = {false, static_cast<std::uint64_t>(wp->GetOldValue()), false};
        }
    }

    out.Info("监视点状态：");
    for (std::size_t i{0}; i < wps.size(); i++)
    {
        const auto *wp{wps[i]};
        const auto &eval{evals[i]};
        const auto type_name{get_watchpoint_type_name(wp->GetExpression().c_str())};
        const auto old_val{static_cast<std::uint64_t>(wp->GetOldValue())};

        out.Info("");
        out.Info("[{}] {}  ({})", wp->GetNO(), wp->GetExpression(), type_name);
        out.Info("    旧值  0x{:08x}", old_val);
        if (!wp->IsEnabled())
        {
            out.Info("    新值  -");
            out.Info("    变化  N/A");
            out.Info("    状态  停用");
            out.Info("    触发  -");
        }
        else if (!eval.success)
        {
            const auto trigger{wp->HasValidPC()
                                   ? std::format("0x{:08x}", wp->GetPC())
                                   : std::string{"-"}};
            out.Info("    新值  N/A");
            out.Info("    变化  N/A");
            out.Info("    状态  无效");
            out.Info("    触发  {}", trigger);
        }
        else
        {
            const auto trigger{wp->HasValidPC()
                                   ? std::format("0x{:08x}", wp->GetPC())
                                   : std::string{"-"}};
            out.Info("    新值  0x{:08x}", eval.current_val);
            if (eval.current_val >= old_val)
            {
                out.Info("    变化  +0x{:08x}", eval.current_val - old_val);
            }
            else
            {
                out.Info("    变化  -0x{:08x}", old_val - eval.current_val);
            }
            out.Info("    状态  {}", eval.changed ? "已变化" : "正常");
            out.Info("    触发  {}", trigger);
        }
    }
    out.Info("");
}
