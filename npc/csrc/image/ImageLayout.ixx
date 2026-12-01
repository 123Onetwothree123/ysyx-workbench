export module npc.image.ImageLayout;
import std;

// 纯数据描述：不依赖 npc.NPCConfig，布局常量由 PlatformImageLayout 注入。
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

export enum class ImagePlatformMode
{
    Direct,
    SOC,
};

export struct ImageRawPlacement
{
    enum class Mode
    {
        Single,
        Mirror,
    };
    Mode mode{Mode::Single};
    std::vector<std::string_view> regions;
};

// C5 复合镜像：stub 放 StubRegion，payload 放 PayloadRegion。
export struct ImageCompositeSpec
{
    std::size_t StubBytes{0};
    std::size_t SizeOffset{0};
    std::string_view StubRegion;
    std::string_view PayloadRegion;
};

export struct ImageLayout
{
    std::string_view name;
    ImagePlatformMode mode;
    std::vector<ImageRegion> regions;
    std::uint64_t ResetAddress;
    ImageEntryPolicy EntryPolicy;
    std::size_t CachePadding;
    std::vector<std::string_view> formats;
    ImageRawPlacement RawPlacement;
    std::optional<ImageCompositeSpec> composite;
};
