module;
module npc.SoCMemoryMap.AddressRange;
import Platform;
import npc.NPCConfig;
bool AddressRange::Contains(npc::XWord Address, npc::XWord Length) const
{
    // 先保证 Address - Base 不下溢，再复用统一的防下溢区间判定；
    // 零长度在 Address == Base + Size 时仍视为包含，与原判据一致。
    return Address >= Base && npc::FitsWithinCapacity(Address - Base, Length, Size);
}
AddressRange::AddressRange(npc::XWord base, npc::XWord size) : Base{base}, Size{size}
{
}
