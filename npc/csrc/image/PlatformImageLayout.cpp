module npc.image.PlatformImageLayout;
import std;
import npc.image.ImageLayout;
import npc.image.BoardImageLayout;

// 两个旧入口在 Phase 3 之前仍可能被调用，统一返回 Kconfig 选中的板级布局。
ImageLayout MakeDirectNpcLayout()
{
    return MakeBoardImageLayout();
}

ImageLayout MakeYsyxSocLayout()
{
    return MakeBoardImageLayout();
}
