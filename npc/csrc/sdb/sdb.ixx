export module npc.sdb.sdb;
import std;
import npc.DUT;
// MainLoop必须返回退出原因而不是bool，不然$finish之后才处理的q会把未完成的仿真误判为成功退出
export enum class SDBExitReason
{
    UserQuit,
    EndOfInput,
    BatchComplete,
    VerilatorFinish,
};
export class SDB final
{
public:
    SDB() = delete;
    [[nodiscard]] static SDBExitReason MainLoop(DUT &dut, bool batch_mode = false);
};
