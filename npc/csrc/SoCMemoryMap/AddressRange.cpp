module;
module npc.SoCMemoryMap.AddressRange;
import Platform;
import npc.NPCConfig;
std::string_view AddressRange::GetName() const
{
    return Name;
}
npc::XWord AddressRange::GetSize() const
{
    return Size;
}
npc::XWord AddressRange::GetBase() const
{
    return Base;
}
npc::XWord AddressRange::GetEnd() const
{
    return Base + Size;
}
npc::XWord AddressRange::OffsetOf(npc::XWord Address) const
{
    return Address - Base;
}
bool AddressRange::Contains(npc::XWord Address, npc::XWord Length) const
{
    // 先保证 Address - Base 不下溢，再复用统一的防下溢区间判定；
    // 零长度在 Address == GetEnd() 时仍视为包含，与原判据一致。
    return Address >= Base &&
           ysyx_26030103::FitsWithinCapacity(Address - Base, Length, Size);
}
AddressRange::AddressRange(std::string_view name, npc::XWord base, npc::XWord size)
    : Name{name}, Base{base}, Size{size}
{
}
