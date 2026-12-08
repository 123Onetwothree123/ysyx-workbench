export module npc.image.BoardImageLayout;

import std;
import npc.image.ImageLayout;

export ImageLayout MakeBoardImageLayout()
{
    return {
        .name = "ysyx-soc",
        .mode = ImagePlatformMode::SOC,
        .regions = {
            {"mrom", 0x20000000ULL, 0x00001000ULL, ImageRegionKind::ROM, true, true},
            {"flash", 0x30000000ULL, 0x10000000ULL, ImageRegionKind::Flash, true, true},
        },
        .ResetAddress = 0x20000000ULL,
        .EntryPolicy = ImageEntryPolicy::RequireResetAddress,
        .CachePadding = 0,
        .formats = {"elf", "raw", "c5"},
        .RawPlacement = {ImageRawPlacement::Mode::Mirror, {"mrom", "flash"}},
        .composite = ImageCompositeSpec{
            .StubBytes = 4096,
            .SizeOffset = 4080,
            .StubRegion = "mrom",
            .PayloadRegion = "flash",
        },
    };
}
