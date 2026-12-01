module;
#include <elf.h>
module npc.ImageLoader;
import Platform;
import npc.Output;
import npc.NPCConfig;
import npc.SimulationContext;
import npc.elf.ELFFile;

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
constexpr npc::XWord kImageBase{npc::MBase};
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
// PT_LOAD 段展开为从 MBase 开始的连续镜像，使用 p_paddr。
std::expected<std::size_t, std::string> LoadELFImage(
    const std::filesystem::path &Path,
    npc::elf::ELFFile &File,
    std::uintmax_t FileSize,
    SimulationContext &Context)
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
    npc::XWord imageEnd{kImageBase};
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
        if (paddr < kImageBase ||
            paddr > std::numeric_limits<npc::XWord>::max() - memsz)
        {
            return false;
        }
        imageEnd = std::max(imageEnd, paddr + memsz);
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
            static_cast<std::uintmax_t>(imageEnd - kImageBase),
            kCachePadding,
            kImageCapacity))
    {
        return std::unexpected{std::format("ELF 镜像末端 0x{:x} 超出仿真内存窗口 [{:#x}, {:#x})",
            imageEnd,
            kImageBase,
            kImageBase + kImageCapacity)};
    }
    std::vector<std::uint8_t> image(
        static_cast<std::size_t>(imageEnd - kImageBase + kCachePadding), 0);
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
            static_cast<npc::XWord>(Segment.PhysicalAddress) - kImageBase +
            kCachePadding)};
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
    // 入口须等于 RTL 的 ResetPC。
    if (!npc::FitsXWord(header.Entry) ||
        static_cast<npc::XWord>(header.Entry) !=
            static_cast<npc::XWord>(npc::ResetPC))
    {
        return std::unexpected{std::format("ELF 入口 0x{:x} 与仿真复位 PC 0x{:x} 不一致", static_cast<std::uint64_t>(header.Entry), static_cast<std::uint64_t>(npc::ResetPC))};
    }
    Context.Out().Info("ELF 镜像加载完成: {}，{} 个程序头，镜像 {} 字节",
                       Path.string(),
                       static_cast<unsigned>(header.ProgramHeaderCount),
                       image.size());
    Context.Flash() = std::move(image);
    Context.Mrom() = Context.Flash();
    return Context.Flash().size();
}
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
        const auto padding{static_cast<std::uintmax_t>(kCachePadding)};
        // ELF 只按实际 PT_LOAD 范围校验；裸镜像/C5 在下面按目标窗口校验。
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
                    return LoadELFImage(path, *ELFResult, FileSize, Context);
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
        if (!ysyx_26030103::ImageFitsWindow(FileSize, padding, kImageCapacity))
        {
            return std::unexpected{std::format("镜像过大：{} 字节 + {} 字节填充，但当前仿真内存只有 {} 字节", FileSize, kCachePadding, kImageCapacity)};
        }
        const auto allocationSize{static_cast<std::size_t>(FileSize + padding)};
        std::ifstream ifs(path, std::ios::binary);
        if (!ifs)
        {
            return std::unexpected{std::format("文件打不开{0}", path.string())};
        }
        flash.resize(allocationSize); // 前 kCachePadding 字节为零填充
        ifs.read(reinterpret_cast<char *>(flash.data() + kCachePadding),
                 static_cast<std::streamsize>(FileSize));
        if (!ifs)
        {
            return std::unexpected{std::format("读取文件失败{0}", path.string())};
        }
        mrom = flash;
        out.Info("文件加载了: {0}, size = {1} bytes, padding = {2} bytes", path.string(), FileSize, kCachePadding);
        return static_cast<std::size_t>(FileSize);
    }
    return std::unexpected("没有指定镜像文件");
}
