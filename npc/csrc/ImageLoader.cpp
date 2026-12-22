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
    // RV32E 固定 ysyxSoC：复位从 Flash 取指，同时允许 ELF 段填充 MROM。
    constexpr npc::XWord kImageBase{npc::SocFlashBase};
    constexpr std::uintmax_t kImageCapacity{npc::SocFlashSize};
    constexpr npc::XWord kMromBase{npc::SocMBase};
    constexpr std::uintmax_t kMromCapacity{npc::SocMSize};
    bool InWindow(npc::XWord Address, std::uintmax_t Size, npc::XWord Base, std::uintmax_t Capacity)
    {
        if (Address < Base)
        {
            return false;
        }
        const auto Offset{static_cast<std::uintmax_t>(Address - Base)};
        return Offset <= Capacity && Size <= Capacity - Offset;
    }
    // PT_LOAD 段按 p_paddr 分别落入 Flash 或 MROM。
    std::expected<std::size_t, std::string> LoadELFImage(const std::filesystem::path &Path, npc::elf::ELFFile &File, std::uintmax_t FileSize, SimulationContext &Context)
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

        npc::XWord FlashEnd{kImageBase};
        npc::XWord MromEnd{kMromBase};
        bool HasFlash{false};
        bool HasMrom{false};
        for (std::size_t Index{0}; Index < segments.size(); ++Index)
        {
            const auto &Segment{segments[Index]};
            if (Segment.Type != PT_LOAD)
            {
                continue;
            }
            if (Segment.FileSize > Segment.MemorySize)
            {
                return std::unexpected{std::format(
                    "ELF 程序头 {} 非法（p_filesz > p_memsz）", Index)};
            }
            if (Segment.MemorySize == 0)
            {
                continue;
            }
            const auto paddr{Segment.PhysicalAddress};
            const auto memsz{Segment.MemorySize};
            if (InWindow(paddr, memsz, kImageBase, kImageCapacity))
            {
                HasFlash = true;
                FlashEnd = std::max(
                    FlashEnd, static_cast<npc::XWord>(paddr + memsz));
                continue;
            }
            if (InWindow(paddr, memsz, kMromBase, kMromCapacity))
            {
                HasMrom = true;
                MromEnd = std::max(
                    MromEnd, static_cast<npc::XWord>(paddr + memsz));
                continue;
            }
            return std::unexpected{std::format(
                "ELF 程序头 {} 的地址 [{:#x}, {:#x}) 不在 Flash/MROM 窗口内",
                Index,
                static_cast<std::uintmax_t>(paddr),
                static_cast<std::uintmax_t>(paddr) + memsz)};
        }
        if (header.Entry != static_cast<std::uint64_t>(npc::SocResetPC))
        {
            return std::unexpected{std::format(
                "ELF 入口 0x{:x} 与仿真复位 PC 0x{:x} 不一致",
                static_cast<std::uint64_t>(header.Entry),
                static_cast<std::uintmax_t>(npc::SocResetPC))};
        }
        if (!HasFlash)
        {
            return std::unexpected{
                "ELF 没有 Flash 段，复位入口 0x30000000 无指令"};
        }
        std::vector<std::uint8_t> flashImage(static_cast<std::size_t>(FlashEnd - kImageBase), 0);
        std::vector<std::uint8_t> mromImage(static_cast<std::size_t>(MromEnd - kMromBase), 0);
        for (std::size_t Index{0}; Index < segments.size(); ++Index)
        {
            const auto &Segment{segments[Index]};
            if (Segment.Type != PT_LOAD || Segment.FileSize == 0)
            {
                continue;
            }
            if (!npc::FitsWithinCapacity(static_cast<std::uint64_t>(Segment.Offset), static_cast<std::uint64_t>(Segment.FileSize), static_cast<std::uint64_t>(FileSize)))
            {
                return std::unexpected{std::format("ELF 段 {} 的文件范围超出镜像大小", Index)};
            }
            const auto paddr{Segment.PhysicalAddress};
            const auto memsz{Segment.MemorySize};
            std::vector<std::uint8_t> *Image{nullptr};
            npc::XWord Base{0};
            if (InWindow(paddr, memsz, kImageBase, kImageCapacity))
            {
                Image = &flashImage;
                Base = kImageBase;
            }
            else
            {
                Image = &mromImage;
                Base = kMromBase;
            }
            const auto destination{static_cast<std::size_t>(paddr - Base)};
            auto ReadResult{File.read_at(Segment.Offset, Image->data() + destination, static_cast<std::size_t>(Segment.FileSize), std::format("ELF 段 {}", Index))};
            if (!ReadResult)
            {
                return std::unexpected{ReadResult.error()};
            }
        }
        Context.Flash() = std::move(flashImage);
        Context.Mrom() = std::move(mromImage);
        Context.Out().Info("ELF 镜像加载完成: {}，{} 个程序头，Flash {} 字节，MROM {} 字节",
                           Path.string(),
                           static_cast<unsigned>(header.ProgramHeaderCount),
                           Context.Flash().size(),
                           Context.Mrom().size());
        return Context.Flash().size();
    }
    std::expected<std::size_t, std::string> LoadRawImage(const std::filesystem::path &Path, std::uintmax_t FileSize, SimulationContext &Context)
    {
        if (!npc::ImageFitsWindow(FileSize, 0, kImageCapacity))
        {
            return std::unexpected{std::format("镜像过大：{} 字节，超出 Flash 的 {} 字节", FileSize, kImageCapacity)};
        }
        std::ifstream Stream(Path, std::ios::binary);
        if (!Stream)
        {
            return std::unexpected{std::format("文件打不开{}", Path.string())};
        }
        std::vector<std::uint8_t> image(static_cast<std::size_t>(FileSize));
        Stream.read(reinterpret_cast<char *>(image.data()), static_cast<std::streamsize>(image.size()));
        if (!Stream)
        {
            return std::unexpected{std::format("读取文件失败{}", Path.string())};
        }
        Context.Flash() = std::move(image);
        Context.Mrom().clear();
        Context.Out().Info("文件加载了: {0}, size = {1} bytes", Path.string(), FileSize);
        return static_cast<std::size_t>(FileSize);
    }
    std::expected<std::size_t, std::string> LoadImage(const std::filesystem::path &Path, std::uintmax_t FileSize, SimulationContext &Context)
    {
        auto ELFResult{npc::elf::ELFFile::open(Path)};
        if (ELFResult)
        {
            std::array<unsigned char, EI_NIDENT> identification{};
            auto IdentificationResult{ELFResult->read_at(0, identification.data(), identification.size(), "ELF标识(ELF identification)")};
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
std::expected<std::size_t, std::string> ImageLoader::LoadFromCLI(const CLIOptions &Options, SimulationContext &Context)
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
            return std::unexpected{std::format("无法查询镜像文件状态{}: {}", path.string(), error.message())};
        }
        if (!std::filesystem::exists(fileStatus))
        {
            return std::unexpected{std::format("他妈的文件路径没找到文件{0}", path.string())};
        }
        if (!std::filesystem::is_regular_file(fileStatus))
        {
            return std::unexpected{std::format("fuck，不是普通文件{0}", path.string())};
        }
        const auto FileSize{std::filesystem::file_size(path, error)};
        if (error)
        {
            return std::unexpected{std::format("无法获取镜像文件大小{}: {}", path.string(), error.message())};
        }
        // 固定 ysyxSoC：Flash XIP，ELF/raw 都由 LoadImage 直接加载到 Flash。
        return LoadImage(path, FileSize, Context);
    }
    return std::unexpected("没有指定镜像文件");
}
