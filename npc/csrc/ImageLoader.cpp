module;
#include <elf.h>
module npc.ImageLoader;
import Platform;
import npc.Output;
import npc.NPCConfig;
import npc.SimulationContext;
import npc.elf.ELFFile;
import npc.image.ImageLayout;
import npc.image.BoardImageLayout;

// CACHE_PADDING 仅 direct-NPC 生效，ResetPC 同步加 padding。
#ifdef VRISCV32E_NPC
constexpr std::size_t kCachePadding{npc::CachePadding};
// 镜像容量须与 direct-NPC 的 AXI RAM 窗口一致。
constexpr std::uintmax_t kImageCapacity{npc::MSize};
#else
constexpr std::size_t kCachePadding{0};
constexpr std::uintmax_t kImageCapacity{npc::SocFlashSize}; // ysyxSoC Flash window
constexpr std::size_t kSocStubBytes{0x1000};
constexpr std::size_t kSocStubSizeOffset{0xff0};
#endif
namespace
{
// RV32 不允许把 64 位地址截断。
// SoC 使用 Flash XIP 复位，ELF 的 PT_LOAD LMA 从 Flash 基地址展开；
// direct-NPC 仍从自己的 RAM 基地址展开。
#ifdef VRISCV32E_NPC
constexpr npc::XWord kImageBase{npc::MBase};
#else
constexpr npc::XWord kImageBase{npc::SocFlashBase};
#endif
#ifndef VRISCV32E_NPC
std::expected<std::vector<std::uint8_t>, std::string> ReadFileBytes(
    const std::filesystem::path &Path,
    std::uintmax_t Bytes)
{
    std::ifstream ifs(Path, std::ios::binary);
    if (!ifs)
    {
        return std::unexpected{std::format("文件打不开{}", Path.string())};
    }
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(Bytes));
    if (!bytes.empty())
    {
        ifs.read(reinterpret_cast<char *>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    }
    if (!ifs)
    {
        return std::unexpected{std::format("读取文件失败{}", Path.string())};
    }
    return bytes;
}
#endif
#ifdef VRISCV32E_NPC
// direct-NPC 只允许一个 RAM region，基址和容量都从这里取。
std::expected<ImageRegion, std::string> FindRAMRegion(
    const ImageLayout &Layout)
{
    const ImageRegion *RAMRegion{nullptr};
    for (const auto &region : Layout.regions)
    {
        if (region.kind != ImageRegionKind::RAM)
        {
            continue;
        }
        if (RAMRegion != nullptr)
        {
            return std::unexpected{std::format("镜像布局 {} 包含多个 RAM region", Layout.name)};
        }
        RAMRegion = &region;
    }
    if (RAMRegion == nullptr)
    {
        return std::unexpected{std::format("镜像布局 {} 缺少 RAM region", Layout.name)};
    }
    return *RAMRegion;
}
#endif
bool EntryInExecutableRegion(
    std::uint64_t EntryAddress,
    const std::vector<ImageRegion> &ExecutableRegions)
{
    for (const auto &region : ExecutableRegions)
    {
        if (!region.executable || EntryAddress < region.base)
        {
            continue;
        }
        if (EntryAddress - region.base < region.size)
        {
            return true;
        }
    }
    return false;
}
// PT_LOAD 段展开为从镜像基地址开始的连续镜像，使用 p_paddr。
std::expected<std::size_t, std::string> LoadELFImage(
    const std::filesystem::path &Path,
    npc::elf::ELFFile &File,
    std::uintmax_t FileSize,
    SimulationContext &Context,
    npc::XWord ImageBase,
    std::uintmax_t ImageCapacity,
    std::size_t CachePadding,
    npc::XWord ResetAddress,
    ImageEntryPolicy EntryPolicy,
    const std::vector<ImageRegion> &ExecutableRegions)
{
    auto HeaderResult{npc::elf::ReadImageHeader(
        File, npc::elf::ELFClassPolicy::FollowFileClass)};
    if (!HeaderResult)
    {
        return std::unexpected{HeaderResult.error()};
    }
    const auto &header{*HeaderResult};
    if (header.Type != ET_EXEC)
    {
        return std::unexpected{"ELF 镜像必须是 ET_EXEC（固定地址可执行文件）"};
    }
    const auto ProgramHeaderSize{
        header.FileClass == ELFCLASS64 ? sizeof(Elf64_Phdr) : sizeof(Elf32_Phdr)};
    if (header.ProgramHeaderEntrySize != ProgramHeaderSize ||
        header.ProgramHeaderCount == 0)
    {
        return std::unexpected{std::format("ELF 程序头格式不匹配：e_phentsize={}，期望 {}", static_cast<unsigned>(header.ProgramHeaderEntrySize), ProgramHeaderSize)};
    }
    auto SegmentsResult{npc::elf::ReadImageSegments(File, header)};
    if (!SegmentsResult)
    {
        return std::unexpected{SegmentsResult.error()};
    }
    const auto &segments{*SegmentsResult};
    npc::XWord ImageEnd{ImageBase};
    const auto hasLoadSegment{[&](const npc::elf::ELFImageSegment &Segment) {
        if (Segment.Type != PT_LOAD)
        {
            return true;
        }
        if (Segment.FileSize > Segment.MemorySize)
        {
            return false;
        }
        if (Segment.MemorySize == 0)
        {
            return true;
        }
        // RV32 收到高位 ELF64 段必须报错，不能截断。
        if (!npc::FitsXWord(Segment.PhysicalAddress) ||
            !npc::FitsXWord(Segment.MemorySize))
        {
            return false;
        }
        const auto paddr{static_cast<npc::XWord>(Segment.PhysicalAddress)};
        const auto memsz{static_cast<npc::XWord>(Segment.MemorySize)};
        if (paddr < ImageBase ||
            paddr > std::numeric_limits<npc::XWord>::max() - memsz)
        {
            return false;
        }
        ImageEnd = std::max(ImageEnd, paddr + memsz);
        return true;
    }};
    for (std::size_t Index{0}; Index < segments.size(); ++Index)
    {
        if (!hasLoadSegment(segments[Index]))
        {
            return std::unexpected{std::format("ELF 程序头 {} 非法（p_filesz/p_memsz/p_paddr 越界）", Index)};
        }
    }
    if (!ysyx_26030103::ImageFitsWindow(
            static_cast<std::uintmax_t>(ImageEnd - ImageBase),
            CachePadding,
            ImageCapacity))
    {
        return std::unexpected{std::format("ELF 镜像末端 0x{:x} 超出仿真内存窗口 [{:#x}, {:#x})",
            ImageEnd,
            ImageBase,
            ImageBase + ImageCapacity)};
    }
    std::vector<std::uint8_t> image(
        static_cast<std::size_t>(ImageEnd - ImageBase + CachePadding), 0);
    for (std::size_t Index{0}; Index < segments.size(); ++Index)
    {
        const auto &Segment{segments[Index]};
        if (Segment.Type != PT_LOAD || Segment.FileSize == 0)
        {
            continue;
        }
        if (!ysyx_26030103::FitsWithinCapacity(
                Segment.Offset,
                Segment.FileSize,
                static_cast<std::uint64_t>(FileSize)))
        {
            return std::unexpected{std::format("ELF 段 {} 的文件范围超出镜像大小", Index)};
        }
        // 镜像从 padding 之后开始，ResetPC 也含 padding。
        const auto destination{static_cast<std::size_t>(
            static_cast<npc::XWord>(Segment.PhysicalAddress) - ImageBase +
            CachePadding)};
        auto ReadResult{File.read_at(
            Segment.Offset,
            image.data() + destination,
            static_cast<std::size_t>(Segment.FileSize),
            std::format("ELF 段 {}", Index))};
        if (!ReadResult)
        {
            return std::unexpected{ReadResult.error()};
        }
    }
    switch (EntryPolicy)
    {
    case ImageEntryPolicy::RequireResetAddress:
        // 入口须等于 RTL 的 ResetPC。
        if (!npc::FitsXWord(header.Entry) ||
            static_cast<npc::XWord>(header.Entry) != ResetAddress)
        {
            return std::unexpected{std::format("ELF 入口 0x{:x} 与仿真复位 PC 0x{:x} 不一致", static_cast<std::uint64_t>(header.Entry), static_cast<std::uintmax_t>(ResetAddress))};
        }
        break;
    case ImageEntryPolicy::RequireInExecutableRegion:
        if (!EntryInExecutableRegion(header.Entry, ExecutableRegions))
        {
            return std::unexpected{std::format("ELF 入口 0x{:x} 不在可执行 region 内", static_cast<std::uint64_t>(header.Entry))};
        }
        break;
    case ImageEntryPolicy::AllowAny:
        break;
    }
    Context.Out().Info("ELF 镜像加载完成: {}，{} 个程序头，镜像 {} 字节",
                       Path.string(),
                       static_cast<unsigned>(header.ProgramHeaderCount),
                       image.size());
    Context.Flash() = std::move(image);
#ifndef VRISCV32E_NPC
    // Flash XIP 复位后 MROM 不再参与启动，清掉旧内容避免误读。
    Context.Mrom().clear();
#else
    Context.Mrom() = Context.Flash();
#endif
    return Context.Flash().size();
}
#ifndef VRISCV32E_NPC
// SOC 布局按 region 名称查找目标；名称重复视为布局错误。
std::expected<ImageRegion, std::string> FindImageRegion(
    const ImageLayout &Layout,
    std::string_view Name)
{
    const ImageRegion *Found{nullptr};
    for (const auto &region : Layout.regions)
    {
        if (region.name != Name)
        {
            continue;
        }
        if (Found != nullptr)
        {
            return std::unexpected{std::format(
                "镜像布局 {} 包含重复 region {}", Layout.name, Name)};
        }
        Found = &region;
    }
    if (Found == nullptr)
    {
        return std::unexpected{std::format(
            "镜像布局 {} 缺少 region {}", Layout.name, Name)};
    }
    return *Found;
}
bool LayoutSupportsFormat(const ImageLayout &Layout, std::string_view Format)
{
    return std::ranges::find(Layout.formats, Format) != Layout.formats.end();
}
// 当前 SoC 只有 MROM/Flash 两个 storage；RAM 复用 Flash 通道。
std::vector<std::uint8_t> &StorageForImageRegion(
    SimulationContext &Context,
    ImageRegionKind Kind)
{
    switch (Kind)
    {
    case ImageRegionKind::ROM:
        return Context.Mrom();
    case ImageRegionKind::Flash:
    case ImageRegionKind::RAM:
        return Context.Flash();
    }
    return Context.Flash();
}
std::expected<void, std::string> CheckImageRegionCapacity(
    const ImageRegion &Region,
    std::uintmax_t Bytes,
    std::uintmax_t Padding)
{
    if (!ysyx_26030103::ImageFitsWindow(Bytes, Padding, Region.size))
    {
        return std::unexpected{std::format(
            "镜像过大：{} 字节 + {} 字节填充，超出 region {} 的 {} 字节",
            Bytes, Padding, Region.name, Region.size)};
    }
    return {};
}
// 裸镜像按布局的 CachePadding 在头部补零，返回的向量包含 padding。
std::expected<std::vector<std::uint8_t>, std::string> ReadRawImage(
    const std::filesystem::path &Path,
    std::uintmax_t FileSize,
    std::size_t Padding)
{
    if (FileSize >
        std::numeric_limits<std::uintmax_t>::max() - Padding)
    {
        return std::unexpected{"镜像大小加 padding 溢出"};
    }
    const auto TotalSize{FileSize + Padding};
    std::ifstream Stream(Path, std::ios::binary);
    if (!Stream)
    {
        return std::unexpected{std::format("文件打不开{}", Path.string())};
    }
    std::vector<std::uint8_t> image(static_cast<std::size_t>(TotalSize), 0);
    Stream.read(reinterpret_cast<char *>(image.data() + Padding),
                static_cast<std::streamsize>(FileSize));
    if (!Stream)
    {
        return std::unexpected{std::format("读取文件失败{}", Path.string())};
    }
    return image;
}
std::expected<std::size_t, std::string> LoadSOCRawImage(
    const std::filesystem::path &Path,
    std::uintmax_t FileSize,
    const ImageLayout &Layout,
    SimulationContext &Context)
{
    if (Layout.RawPlacement.regions.empty())
    {
        return std::unexpected{std::format(
            "镜像布局 {} 的 raw 没有指定目标 region", Layout.name)};
    }
    std::vector<ImageRegion> RawRegions;
    for (const auto &Name : Layout.RawPlacement.regions)
    {
        auto RegionResult{FindImageRegion(Layout, Name)};
        if (!RegionResult)
        {
            return std::unexpected{RegionResult.error()};
        }
        RawRegions.push_back(*RegionResult);
    }
    const auto Padding{static_cast<std::uintmax_t>(Layout.CachePadding)};
    if (Layout.RawPlacement.mode == ImageRawPlacement::Mode::Single)
    {
        if (RawRegions.size() != 1)
        {
            return std::unexpected{std::format(
                "镜像布局 {} 的 raw single 必须恰好指定一个 region",
                Layout.name)};
        }
        const auto &Region{RawRegions.front()};
        if (auto Check{CheckImageRegionCapacity(Region, FileSize, Padding)};
            !Check)
        {
            return std::unexpected{Check.error()};
        }
        auto Image{ReadRawImage(Path, FileSize, Layout.CachePadding)};
        if (!Image)
        {
            return std::unexpected{Image.error()};
        }
        StorageForImageRegion(Context, Region.kind) = std::move(*Image);
    }
    else
    {
        // mirror：Flash/RAM 等非 ROM region 存完整镜像，ROM 只存前缀。
        bool HasFullRegion{false};
        std::size_t FullRegionIndex{0};
        for (std::size_t Index{0}; Index < RawRegions.size(); ++Index)
        {
            const auto &Region{RawRegions[Index]};
            if (Region.kind == ImageRegionKind::ROM)
            {
                continue;
            }
            HasFullRegion = true;
            FullRegionIndex = Index;
            if (auto Check{CheckImageRegionCapacity(Region, FileSize, Padding)};
                !Check)
            {
                return std::unexpected{Check.error()};
            }
        }
        if (!HasFullRegion)
        {
            return std::unexpected{std::format(
                "镜像布局 {} 的 raw mirror 没有可容纳完整镜像的 region",
                Layout.name)};
        }
        auto Image{ReadRawImage(Path, FileSize, Layout.CachePadding)};
        if (!Image)
        {
            return std::unexpected{Image.error()};
        }
        // 先写 ROM 前缀，再处理完整镜像，避免 move 后前缀读到空向量。
        for (const auto &Region : RawRegions)
        {
            if (Region.kind != ImageRegionKind::ROM)
            {
                continue;
            }
            const auto PrefixBytes{static_cast<std::size_t>(
                std::min<std::uintmax_t>(Region.size, Image->size()))};
            StorageForImageRegion(Context, Region.kind)
                .assign(Image->begin(), Image->begin() + PrefixBytes);
        }
        for (std::size_t Index{0}; Index < RawRegions.size(); ++Index)
        {
            const auto &Region{RawRegions[Index]};
            if (Region.kind == ImageRegionKind::ROM)
            {
                continue;
            }
            auto &Storage{StorageForImageRegion(Context, Region.kind)};
            if (Index == FullRegionIndex)
            {
                Storage = std::move(*Image);
            }
            else
            {
                Storage = *Image;
            }
        }
    }
    Context.Out().Info(
        "文件加载了: {0}, size = {1} bytes, padding = {2} bytes",
        Path.string(),
        FileSize,
        Layout.CachePadding);
    return static_cast<std::size_t>(FileSize);
}
std::expected<std::size_t, std::string> LoadSOCCompositeImage(
    const std::filesystem::path &Path,
    std::uintmax_t FileSize,
    const ImageLayout &Layout,
    const ImageCompositeSpec &Composite,
    std::vector<std::uint8_t> Stub,
    std::uintmax_t PayloadSize,
    SimulationContext &Context)
{
    auto StubRegionResult{FindImageRegion(Layout, Composite.StubRegion)};
    if (!StubRegionResult)
    {
        return std::unexpected{StubRegionResult.error()};
    }
    auto PayloadRegionResult{FindImageRegion(Layout, Composite.PayloadRegion)};
    if (!PayloadRegionResult)
    {
        return std::unexpected{PayloadRegionResult.error()};
    }
    const auto &StubRegion{*StubRegionResult};
    const auto &PayloadRegion{*PayloadRegionResult};
    if (auto Check{CheckImageRegionCapacity(
            StubRegion, Stub.size(), 0)};
        !Check)
    {
        return std::unexpected{Check.error()};
    }
    if (auto Check{CheckImageRegionCapacity(
            PayloadRegion, PayloadSize, Layout.CachePadding)};
        !Check)
    {
        return std::unexpected{Check.error()};
    }
    auto File{ReadFileBytes(Path, FileSize)};
    if (!File)
    {
        return std::unexpected{File.error()};
    }
    if (Composite.StubBytes > File->size())
    {
        return std::unexpected{std::format(
            "C5 stub {} 字节超过镜像文件 {} 字节",
            Composite.StubBytes, FileSize)};
    }
    std::vector<std::uint8_t> Payload(
        File->begin() + Composite.StubBytes, File->end());
    auto &StubStorage{StorageForImageRegion(Context, StubRegion.kind)};
    auto &PayloadStorage{StorageForImageRegion(Context, PayloadRegion.kind)};
    if (&StubStorage == &PayloadStorage)
    {
        return std::unexpected{std::format(
            "镜像布局 {} 的 C5 stub/payload region 映射到同一 storage",
            Layout.name)};
    }
    StubStorage = std::move(Stub);
    PayloadStorage = std::move(Payload);
    Context.Out().Info(
        "SoC 镜像拆分: MROM stub {} 字节 @0x{:x}, "
        "Flash payload {} 字节 @0x{:x}",
        StubStorage.size(), StubRegion.base,
        PayloadStorage.size(), PayloadRegion.base);
    return static_cast<std::size_t>(PayloadSize);
}
std::expected<std::size_t, std::string> LoadSOCImage(
    const std::filesystem::path &Path,
    std::uintmax_t FileSize,
    const ImageLayout &Layout,
    SimulationContext &Context)
{
    // SOC 的 ELF 本阶段仍走旧常量单镜像路径，不引入多 region ELF。
    {
        auto ELFResult{npc::elf::ELFFile::open(Path)};
        if (ELFResult)
        {
            std::array<unsigned char, EI_NIDENT> identification{};
            auto IdentificationResult{ELFResult->read_at(
                0, identification.data(), identification.size(), "ELF标识(ELF identification)")};
            if (IdentificationResult && identification[EI_MAG0] == ELFMAG0 &&
                identification[EI_MAG1] == ELFMAG1 && identification[EI_MAG2] == ELFMAG2 &&
                identification[EI_MAG3] == ELFMAG3)
            {
                if (!LayoutSupportsFormat(Layout, "elf"))
                {
                    return std::unexpected{std::format(
                        "镜像布局 {} 不允许 ELF 镜像（formats 未包含 elf）",
                        Layout.name)};
                }
                constexpr npc::XWord ImageBase{kImageBase};
                constexpr std::uintmax_t ImageCapacity{kImageCapacity};
                constexpr std::size_t CachePadding{kCachePadding};
                constexpr npc::XWord ResetAddress{
                    static_cast<npc::XWord>(npc::ResetPC)};
                constexpr auto EntryPolicy{
                    ImageEntryPolicy::RequireResetAddress};
                const std::vector<ImageRegion> ExecutableRegions{};
                return LoadELFImage(
                    Path,
                    *ELFResult,
                    FileSize,
                    Context,
                    ImageBase,
                    ImageCapacity,
                    CachePadding,
                    ResetAddress,
                    EntryPolicy,
                    ExecutableRegions);
            }
        }
    }
    // C5 仅在布局声明 c5 + composite 时识别，size 必须与文件长度严格对应。
    if (LayoutSupportsFormat(Layout, "c5") && Layout.composite)
    {
        const auto &Composite{*Layout.composite};
        if (Composite.StubBytes != 0 &&
            Composite.StubBytes <= FileSize &&
            ysyx_26030103::FitsWithinCapacity(
                Composite.SizeOffset,
                sizeof(std::uint32_t),
                Composite.StubBytes))
        {
            auto Stub{ReadFileBytes(Path, Composite.StubBytes)};
            if (!Stub)
            {
                return std::unexpected{Stub.error()};
            }
            const auto PayloadSize{ysyx_26030103::LoadLittleEndian32(
                *Stub,
                Composite.SizeOffset,
                ysyx_26030103::LoadPolicy::RequireFull)};
            if (PayloadSize == FileSize - Composite.StubBytes)
            {
                return LoadSOCCompositeImage(
                    Path,
                    FileSize,
                    Layout,
                    Composite,
                    std::move(*Stub),
                    PayloadSize,
                    Context);
            }
        }
    }
    if (!LayoutSupportsFormat(Layout, "raw"))
    {
        return std::unexpected{std::format(
            "镜像布局 {} 不允许 raw 镜像（formats 未包含 raw）",
            Layout.name)};
    }
    return LoadSOCRawImage(Path, FileSize, Layout, Context);
}
#endif
}

std::expected<std::size_t, std::string> ImageLoader::LoadFromCLI(
    const CLIOptions &Options, SimulationContext &Context)
{
    auto &flash{Context.Flash()};
    auto &mrom{Context.Mrom()};
    auto &out{Context.Out()};
    const auto &ImageFile{Options.GetImageFile()};
    if (ImageFile)
    {
        out.Info("现在指定了镜像文件");
        const auto &path{*ImageFile};
        std::error_code error;
        const auto fileStatus{std::filesystem::status(path, error)};
        if (error)
        {
            return std::unexpected(std::format("无法查询镜像文件状态{}: {}", path.string(), error.message()));
        }
        if (!std::filesystem::exists(fileStatus))
        {
            return std::unexpected(std::format("他妈的文件路径没找到文件{0}", path.string()));
        }
        if (!std::filesystem::is_regular_file(fileStatus))
        {
            return std::unexpected(std::format("fuck，不是普通文件{0}", path.string()));
        }
        const auto FileSize{std::filesystem::file_size(path, error)};
        if (error)
        {
            return std::unexpected(std::format("无法获取镜像文件大小{}: {}", path.string(), error.message()));
        }
#ifndef VRISCV32E_NPC
        // 完整 SoC：SOC 板级布局按 ImageLayout 分发；Direct 板保持下面的旧常量路径。
        if (const auto BoardLayout{MakeBoardImageLayout()};
            BoardLayout.mode == ImagePlatformMode::SOC)
        {
            return LoadSOCImage(path, FileSize, BoardLayout, Context);
        }
#endif
#ifdef VRISCV32E_NPC
        // direct-NPC 从板级布局取镜像窗口；非 direct 保持旧常量。
        const auto BoardLayout{MakeBoardImageLayout()};
        auto RAMRegionResult{FindRAMRegion(BoardLayout)};
        if (!RAMRegionResult)
        {
            return std::unexpected{RAMRegionResult.error()};
        }
        const auto &RAMRegion{*RAMRegionResult};
        if (!npc::FitsXWord(RAMRegion.base) ||
            !npc::FitsXWord(RAMRegion.size))
        {
            return std::unexpected{"direct-NPC RAM region 超出 XLEN 地址范围"};
        }
        if (!npc::FitsXWord(BoardLayout.ResetAddress))
        {
            return std::unexpected{"direct-NPC 复位地址超出 XLEN 地址范围"};
        }
        const npc::XWord ImageBase{static_cast<npc::XWord>(RAMRegion.base)};
        const std::uintmax_t ImageCapacity{
            static_cast<std::uintmax_t>(RAMRegion.size)};
        const std::size_t CachePadding{BoardLayout.CachePadding};
        const npc::XWord ResetAddress{
            static_cast<npc::XWord>(BoardLayout.ResetAddress)};
        const auto EntryPolicy{BoardLayout.EntryPolicy};
        std::vector<ImageRegion> ExecutableRegions;
        for (const auto &region : BoardLayout.regions)
        {
            if (region.executable)
            {
                ExecutableRegions.push_back(region);
            }
        }
#else
        constexpr npc::XWord ImageBase{kImageBase};
        constexpr std::uintmax_t ImageCapacity{kImageCapacity};
        constexpr std::size_t CachePadding{kCachePadding};
        constexpr npc::XWord ResetAddress{
            static_cast<npc::XWord>(npc::ResetPC)};
        constexpr auto EntryPolicy{ImageEntryPolicy::RequireResetAddress};
        const std::vector<ImageRegion> ExecutableRegions{};
#endif
        const auto padding{static_cast<std::uintmax_t>(CachePadding)};
        // ELF 只按实际 PT_LOAD 范围校验；裸镜像在下面按目标窗口校验。
        // 按 ELF 魔数选择加载路径，保留裸 .bin。
        {
            auto ELFResult{npc::elf::ELFFile::open(path)};
            if (ELFResult)
            {
                std::array<unsigned char, EI_NIDENT> identification{};
                auto IdentificationResult{ELFResult->read_at(
                    0, identification.data(), identification.size(), "ELF标识(ELF identification)")};
                if (IdentificationResult && identification[EI_MAG0] == ELFMAG0 &&
                    identification[EI_MAG1] == ELFMAG1 && identification[EI_MAG2] == ELFMAG2 &&
                    identification[EI_MAG3] == ELFMAG3)
                {
                    return LoadELFImage(
                        path,
                        *ELFResult,
                        FileSize,
                        Context,
                        ImageBase,
                        ImageCapacity,
                        CachePadding,
                        ResetAddress,
                        EntryPolicy,
                        ExecutableRegions);
                }
            }
        }
#ifndef VRISCV32E_NPC
        // C5 SoC 启动镜像：4 KiB MROM stub + Flash payload。
        // C5 镜像在偏移 0xff0 写入 payload 字节数；这里
        // 只在 size 与文件长度严格对应时拆分，避免把普通裸镜像误判。
        if (FileSize > kSocStubBytes)
        {
            // 只读 4 KiB 判断 C5，避免超大裸镜像在容量检查前被整文件读入。
            auto stub{ReadFileBytes(path, kSocStubBytes)};
            if (!stub)
            {
                return std::unexpected{stub.error()};
            }
            const auto payloadSize{ysyx_26030103::LoadLittleEndian32(
                *stub,
                kSocStubSizeOffset,
                ysyx_26030103::LoadPolicy::RequireFull)};
            if (payloadSize == FileSize - kSocStubBytes)
            {
                if (!ysyx_26030103::ImageFitsWindow(payloadSize, padding, kImageCapacity))
                {
                    return std::unexpected{std::format("镜像过大：Flash payload {} 字节 + {} 字节填充，但当前仿真内存只有 {} 字节", payloadSize, kCachePadding, kImageCapacity)};
                }
                auto file{ReadFileBytes(path, FileSize)};
                if (!file)
                {
                    return std::unexpected{file.error()};
                }
                std::vector<std::uint8_t> payload(
                    file->begin() + kSocStubBytes, file->end());
                if (stub->size() > npc::SocMSize)
                {
                    return std::unexpected{std::format(
                        "MROM stub {} 字节超过 MROM 窗口 {} 字节",
                        stub->size(), npc::SocMSize)};
                }
                Context.Mrom() = std::move(*stub);
                Context.Flash() = std::move(payload);
                out.Info("SoC 镜像拆分: MROM stub {} 字节 @0x{:x}, "
                         "Flash payload {} 字节 @0x{:x}",
                         Context.Mrom().size(), npc::SocMBase,
                         Context.Flash().size(), npc::SocFlashBase);
                return Context.Flash().size();
            }
        }
#endif
        if (!ysyx_26030103::ImageFitsWindow(FileSize, padding, ImageCapacity))
        {
            return std::unexpected{std::format("镜像过大：{} 字节 + {} 字节填充，但当前仿真内存只有 {} 字节", FileSize, CachePadding, ImageCapacity)};
        }
        const auto allocationSize{static_cast<std::size_t>(FileSize + padding)};
        std::ifstream ifs(path, std::ios::binary);
        if (!ifs)
        {
            return std::unexpected{std::format("文件打不开{0}", path.string())};
        }
        flash.resize(allocationSize); // 前 kCachePadding 字节为零填充
        ifs.read(reinterpret_cast<char *>(flash.data() + CachePadding),
                 static_cast<std::streamsize>(FileSize));
        if (!ifs)
        {
            return std::unexpected{std::format("读取文件失败{0}", path.string())};
        }
        mrom = flash;
        out.Info("文件加载了: {0}, size = {1} bytes, padding = {2} bytes", path.string(), FileSize, CachePadding);
        return static_cast<std::size_t>(FileSize);
    }
    return std::unexpected("没有指定镜像文件");
}
