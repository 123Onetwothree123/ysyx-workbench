module;
export module npc.SoCMemoryMap.AddressRange;
import npc.NPCConfig;
export class AddressRange
{
private:
    npc::XWord Base;
    npc::XWord Size;

public:
    AddressRange() = delete;
    ~AddressRange() = default;
    AddressRange(npc::XWord base, npc::XWord size);
    bool Contains(npc::XWord Address, npc::XWord Length = 1) const;
};
