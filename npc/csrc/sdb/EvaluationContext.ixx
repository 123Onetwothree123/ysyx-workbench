export module npc.sdb.EvaluationContext;
import std;

export class EvaluationContext
{
public:
    virtual ~EvaluationContext() = default;
    virtual std::uint64_t ReadRegister(std::string_view name) const = 0;
    virtual std::uint64_t ReadMemory(std::uint64_t address, std::size_t size) const = 0;
    virtual std::uint64_t GetPC() const = 0;
};
