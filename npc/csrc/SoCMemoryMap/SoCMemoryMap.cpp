module;
module npc.SoCMemoryMap.SoCMemoryMap;
import npc.NPCConfig;
import Platform;
std::optional<AddressRange> SoCMemoryMap::find(npc::XWord address, npc::XWord length)
{
    constexpr auto MaxAddress{std::numeric_limits<npc::XWord>::max()};
    if (length != 0 && address > MaxAddress - (length - 1))
    {
        return std::nullopt;
    }
    const auto it{std::ranges::find_if(Ranges, [address, length](const AddressRange &range)
                                       { return range.Contains(address, length); })};
    if (it != Ranges.end())
    {
        return *it;
    }
    return std::nullopt;
}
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
