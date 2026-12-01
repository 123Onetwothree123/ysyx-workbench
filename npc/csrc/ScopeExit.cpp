module npc.ScopeExit;
import std;

ScopeExit::ScopeExit(std::function<void()> action) : action{std::move(action)} {}

ScopeExit::~ScopeExit()
{
    Run();
}

void ScopeExit::Run()
{
    if (done)
    {
        return;
    }
    done = true;
    action();
}
