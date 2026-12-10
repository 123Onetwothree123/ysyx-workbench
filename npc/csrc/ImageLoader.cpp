module;
#include <elf.h>
module npc.ImageLoader;
import Platform;
import npc.Output;
import npc.NPCConfig;
import npc.SimulationContext;
import npc.elf.ELFFile;

namespace
{
// RV32E 固定 ysyxSoC：Flash XIP 复位，ELF/raw 都只加载到 Flash。
constexpr npc::XWord kImageBase{npc::SocFlashBase};
constexpr std::uintmax_t kImageCapacity{npc::SocFlashSize};

// PT_LOAD 段展开为从 Flash 基地址开始的连续镜像，使用 p_paddr。
std::expected<std::size_t, std::string> LoadELFImage(
    const std::filesystem::path &Path,
    npc::elf::ELFFile &File,
    std::uintmax_t FileSize,
    SimulationContext &Context)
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
        return std::unexpected{std::format(
            "ELF 程序头格式不匹配：e_phentsize={}，期望 {}",
            static_cast<unsigned>(header.ProgramHeaderEntrySize),
            ProgramHeaderSize)};
    }
    auto SegmentsResult{npc::elf::ReadImageSegments(File, header)};
    if (!SegmentsResult)
    {
        return std::unexpected{SegmentsResult.error()};
    }
    const auto &segments{*SegmentsResult};
    npc::XWord ImageEnd{kImageBase};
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
        if (paddr < kImageBase ||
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
            return std::unexpected{std::format(
                "ELF 程序头 {} 非法（p_filesz/p_memsz/p_paddr 越界）", Index)};
        }
    }
    if (!ysyx_26030103::ImageFitsWindow(
            static_cast<std::uintmax_t>(ImageEnd - kImageBase),
            0,
            kImageCapacity))
    {
        return std::unexpected{std::format(
            "ELF 镜像末端 0x{:x} 超出 Flash 窗口 [{:#x}, {:#x})",
            ImageEnd,
            kImageBase,
            kImageBase + kImageCapacity)};
    }
    std::vector<std::uint8_t> image(
        static_cast<std::size_t>(ImageEnd - kImageBase), 0);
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
            return std::unexpected{std::format(
                "ELF 段 {} 的文件范围超出镜像大小", Index)};
        }
        const auto destination{static_cast<std::size_t>(
            static_cast<npc::XWord>(Segment.PhysicalAddress) - kImageBase)};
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
    if (header.Entry != static_cast<std::uint64_t>(npc::ResetPC))
    {
        return std::unexpected{std::format(
            "ELF 入口 0x{:x} 与仿真复位 PC 0x{:x} 不一致",
            static_cast<std::uint64_t>(header.Entry),
            static_cast<std::uintmax_t>(npc::ResetPC))};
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

std::expected<std::size_t, std::string> LoadRawImage(
    const std::filesystem::path &Path,
    std::uintmax_t FileSize,
    SimulationContext &Context)
{
    if (!ysyx_26030103::ImageFitsWindow(FileSize, 0, kImageCapacity))
    {
        return std::unexpected{std::format(
            "镜像过大：{} 字节，超出 Flash 的 {} 字节",
            FileSize,
            kImageCapacity)};
    }
    std::ifstream Stream(Path, std::ios::binary);
    if (!Stream)
    {
        return std::unexpected{std::format("文件打不开{}", Path.string())};
    }
    std::vector<std::uint8_t> image(static_cast<std::size_t>(FileSize));
    Stream.read(reinterpret_cast<char *>(image.data()),
                static_cast<std::streamsize>(image.size()));
    if (!Stream)
    {
        return std::unexpected{std::format("读取文件失败{}", Path.string())};
    }
    Context.Flash() = std::move(image);
    Context.Mrom().clear();
    Context.Out().Info("文件加载了: {0}, size = {1} bytes",
                       Path.string(),
                       FileSize);
    return static_cast<std::size_t>(FileSize);
}

std::expected<std::size_t, std::string> LoadImage(
    const std::filesystem::path &Path,
    std::uintmax_t FileSize,
    SimulationContext &Context)
{
    auto ELFResult{npc::elf::ELFFile::open(Path)};
    if (ELFResult)
    {
        std::array<unsigned char, EI_NIDENT> identification{};
        auto IdentificationResult{ELFResult->read_at(
            0,
            identification.data(),
            identification.size(),
            "ELF标识(ELF identification)")};
        if (IdentificationResult &&
            identification[EI_MAG0] == ELFMAG0 &&
            identification[EI_MAG1] == ELFMAG1 &&
            identification[EI_MAG2] == ELFMAG2 &&
            identification[EI_MAG3] == ELFMAG3)
        {
            return LoadELFImage(Path, *ELFResult, FileSize, Context);
        }
    }
    return LoadRawImage(Path, FileSize, Context);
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
            return std::unexpected{std::format(
                "无法查询镜像文件状态{}: {}", path.string(), error.message())};
        }
        if (!std::filesystem::exists(fileStatus))
        {
            return std::unexpected{std::format(
                "他妈的文件路径没找到文件{0}", path.string())};
        }
        if (!std::filesystem::is_regular_file(fileStatus))
        {
            return std::unexpected{std::format(
                "fuck，不是普通文件{0}", path.string())};
        }
        const auto FileSize{std::filesystem::file_size(path, error)};
        if (error)
        {
            return std::unexpected{std::format(
                "无法获取镜像文件大小{}: {}", path.string(), error.message())};
        }
        // 固定 ysyxSoC：Flash XIP，ELF/raw 都由 LoadImage 直接加载到 Flash。
        return LoadImage(path, FileSize, Context);
    }
    return std::unexpected("没有指定镜像文件");
}
