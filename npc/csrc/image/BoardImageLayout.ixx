export module npc.image.BoardImageLayout;

import std;
import npc.image.ImageLayout;

export ImageLayout MakeBoardImageLayout()
{
    return {
        .name = "ysyx-soc",
        .regions = {
            {"mrom", 0x20000000ULL, 0x00001000ULL, ImageRegionKind::ROM, true, true},
            {"flash", 0x30000000ULL, 0x10000000ULL, ImageRegionKind::Flash, true, true},
        },
        // Flash XIP：复位入口就是 Flash 基地址，raw 也只加载到 Flash。
        .ResetAddress = 0x30000000ULL,
        .EntryPolicy = ImageEntryPolicy::RequireResetAddress,
        .CachePadding = 0,
        .formats = {"elf", "raw"},
        .RawPlacement = {ImageRawPlacement::Mode::Single, {"flash"}},
    };
}
