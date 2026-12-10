export module npc.image.ImageLayout;
import std;

// 纯数据描述：不依赖 npc.NPCConfig，布局常量由 BoardImageLayout 注入。
export enum class ImageRegionKind
{
    RAM,
    ROM,
    Flash,
};

export struct ImageRegion
{
    std::string_view name;
    std::uint64_t base;
    std::uint64_t size;
    ImageRegionKind kind;
    bool HostLoadable;
    bool executable;
};

export enum class ImageEntryPolicy
{
    RequireResetAddress,
    RequireInExecutableRegion,
    AllowAny,
};

export struct ImageRawPlacement
{
    std::string_view region;
};

export struct ImageLayout
{
    std::string_view name;
    std::vector<ImageRegion> regions;
    std::uint64_t ResetAddress;
    ImageEntryPolicy EntryPolicy;
    std::size_t CachePadding;
    std::vector<std::string_view> formats;
    ImageRawPlacement RawPlacement;
};
