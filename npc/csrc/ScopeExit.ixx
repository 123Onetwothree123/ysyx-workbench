export module npc.ScopeExit;
import std;

export class ScopeExit final
{
public:
    explicit ScopeExit(std::function<void()> action);
    ScopeExit(const ScopeExit &) = delete;
    ScopeExit &operator=(const ScopeExit &) = delete;
    ~ScopeExit();
    void Run();

private:
    std::function<void()> action;
    bool done{false};
};
