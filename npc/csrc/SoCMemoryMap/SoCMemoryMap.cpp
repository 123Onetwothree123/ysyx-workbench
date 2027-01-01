module;
module npc.SoCMemoryMap.SoCMemoryMap;
import npc.NPCConfig;
import Platform;
bool SoCMemoryMap::IsShadowRam(npc::XWord address, npc::XWord length)
{
    return length != 0 &&
           (SRAM.Contains(address, length) ||
            PSRAM.Contains(address, length) ||
            SDRAM.Contains(address, length) ||
            (address >= npc::PmaChipLinkMemBase &&
             npc::FitsWithinCapacity(address - npc::PmaChipLinkMemBase, length, npc::PmaChipLinkMemSize)));
}
bool SoCMemoryMap::IsReferenceModeledRam(npc::XWord address, npc::XWord length)
{
    // REF 只接收完整落在可建模窗口内的访问；ChipLinkMem 不在 REF 模型内。
    return length != 0 &&
           (SRAM.Contains(address, length) ||
            MROM.Contains(address, length) ||
            PSRAM.Contains(address, length) ||
            SDRAM.Contains(address, length));
}
