module;
export module npc.SoCMemoryMap.SoCMemoryMap;
import npc.NPCConfig;
import npc.SoCMemoryMap.AddressRange;
export class SoCMemoryMap
{
public:
    SoCMemoryMap() = delete;
    ~SoCMemoryMap() = default;
    static inline const AddressRange MROM{npc::PmaMromBase, npc::PmaMromSize};
    static inline const AddressRange SRAM{npc::PmaSramBase, npc::PmaSramSize};
    static inline const AddressRange PSRAM{npc::PmaPsramBase, npc::PmaPsramSize};
    static inline const AddressRange SDRAM{npc::PmaSdramBase, npc::PmaSdramSize};
    // SDB live-memory shadow 的窗口：SRAM/PSRAM/SDRAM 与 ChipLinkMem。
    // 要求整段访问完整落在同一窗口内；拒绝零长度访问。
    static bool IsShadowRam(npc::XWord address, npc::XWord length);
    // DiffTest REF 能建模的数据窗口：SRAM/MROM/PSRAM/SDRAM。
    // 与 shadow 集合有意不同：MROM 属于 REF 数据窗口但不建 shadow，
    // ChipLinkMem 不进 REF 模型。要求整段访问完整落在窗口内。
    static bool IsReferenceModeledRam(npc::XWord address, npc::XWord length);
};
