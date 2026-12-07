export module npc.trace.mtrace;
import std;

export void MtraceRecord(std::uint64_t pc, std::uint64_t addr, std::uint64_t wdata,
                  std::uint64_t rdata, std::uint8_t widthEncoding, bool wen);
