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

constexpr std::size_t kCachePadding{0};
constexpr std::uintmax_t kImageCapacity{npc::SocFlashSize}; // ysyxSoC Flash window
namespace
{
// Flash XIP 复位：ELF 的 PT_LOAD LMA 从 Flash 基地址开始展开。
constexpr npc::XWord kImageBase{npc::SocFlashBase};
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
// PT_LOAD 段展开为从 Flash 基地址开始的连续镜像，使用 p_paddr。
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
    auto HeaderResult{npc::elf::ReadImageHeader(File)};
    if (!HeaderResult)
    {
        return std::unexpected{HeaderResult.error()};
    }
    const auto &header{*HeaderResult};
    if (header.Type != ET_EXEC)
    {
        return std::unexpected{"ELF 镜像必须是 ET_EXEC（固定地址可执行文件）"};
    }
    constexpr auto ProgramHeaderSize{sizeof(Elf32_Phdr)};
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
        const auto paddr{Segment.PhysicalAddress};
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
                static_cast<std::uint64_t>(Segment.Offset),
                static_cast<std::uint64_t>(Segment.FileSize),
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
        if (header.Entry != ResetAddress)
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
    // Flash XIP 复位后 MROM 不再参与启动，清掉旧内容避免误读。
    Context.Mrom().clear();
    return Context.Flash().size();
}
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
    auto RegionResult{FindImageRegion(Layout, Layout.RawPlacement.region)};
    if (!RegionResult)
    {
        return std::unexpected{RegionResult.error()};
    }
    const auto &Region{*RegionResult};
    const auto Padding{static_cast<std::uintmax_t>(Layout.CachePadding)};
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
    Context.Out().Info(
        "文件加载了: {0}, size = {1} bytes, padding = {2} bytes",
        Path.string(),
        FileSize,
        Layout.CachePadding);
    return static_cast<std::size_t>(FileSize);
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
    if (!LayoutSupportsFormat(Layout, "raw"))
    {
        return std::unexpected{std::format(
            "镜像布局 {} 不允许 raw 镜像（formats 未包含 raw）",
            Layout.name)};
    }
    return LoadSOCRawImage(Path, FileSize, Layout, Context);
}
}

std::expected<std::size_t, std::string> ImageLoader::LoadFromCLI(
    const CLIOptions &Options, SimulationContext &Context)
{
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
        // 固定 ysyxSoC 板级布局：Flash XIP 下由 LoadSOCImage 加载 ELF/raw。
        return LoadSOCImage(path, FileSize, MakeBoardImageLayout(), Context);
    }
    return std::unexpected("没有指定镜像文件");
}
