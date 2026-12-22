export module npc.ysyxSoC;
import std;
import npc.SimulationContext;
export extern "C" void flash_read(std::int32_t addr, std::int32_t *data);
export extern "C" void mrom_read(std::int32_t addr, std::int32_t *data);

// DPI-C 回调没有上下文参数，绑定仅作用于当前线程。
export class DpiContextScope final
{
public:
    explicit DpiContextScope(SimulationContext &Context) noexcept;
    ~DpiContextScope();
    DpiContextScope(const DpiContextScope &) = delete;
    DpiContextScope &operator=(const DpiContextScope &) = delete;

private:
    SimulationContext *Previous;
};
