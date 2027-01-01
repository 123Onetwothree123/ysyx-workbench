module;
#include <elf.h>
module npc.elf.ELFFile;
import std;
namespace
{
    std::unexpected<std::string> make_error(std::string message)
    {
        return std::unexpected(std::move(message));
    }
    bool can_cast_to_streamoff(std::uint64_t value)
    {
        return value <= static_cast<std::uint64_t>(std::numeric_limits<std::streamoff>::max());
    }
    bool can_cast_to_streamsize(std::size_t value)
    {
        return value <= static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max());
    }
    std::expected<void, std::string> ValidateHeader(const Elf32_Ehdr &header)
    {
        if (header.e_ident[EI_MAG0] != ELFMAG0 ||
            header.e_ident[EI_MAG1] != ELFMAG1 ||
            header.e_ident[EI_MAG2] != ELFMAG2 ||
            header.e_ident[EI_MAG3] != ELFMAG3)
        {
            return make_error("不是ELF文件(not an ELF file)");
        }
        if (header.e_ident[EI_CLASS] != ELFCLASS32)
        {
            return make_error("ELF类别不匹配(ELF class mismatch)：仅支持 ELF32");
        }
        if (header.e_ident[EI_DATA] != ELFDATA2LSB)
        {
            return make_error("仅支持小端序ELF文件(only little-endian ELF files are supported)");
        }
        if (header.e_ident[EI_VERSION] != EV_CURRENT || header.e_version != EV_CURRENT)
        {
            return make_error("不支持的ELF版本(unsupported ELF version)");
        }
        if (header.e_machine != EM_RISCV)
        {
            return make_error(std::format("ELF目标架构不匹配(ELF machine mismatch)：仅支持RISC-V (expected EM_RISCV={}, actual e_machine={})", EM_RISCV, static_cast<unsigned>(header.e_machine)));
        }
        if (header.e_ehsize != sizeof(Elf32_Ehdr))
        {
            return make_error("ELF文件头大小不匹配(ELF header size mismatch)");
        }
        if (header.e_shoff != 0 && header.e_shentsize != sizeof(Elf32_Shdr))
        {
            return make_error("节头表项大小不匹配(section header entry size mismatch)");
        }
        if (header.e_phoff != 0 && header.e_phnum != 0 && header.e_phentsize != sizeof(Elf32_Phdr))
        {
            return make_error("程序头表项大小不匹配(program header entry size mismatch)");
        }
        return {};
    }
    std::expected<npc::elf::ELFImageHeader, std::string> ReadImageHeaderImpl(npc::elf::ELFFile &file)
    {
        auto header{file.read_object_at<Elf32_Ehdr>(0, "ELF文件头(ELF header)")};
        if (!header)
        {
            return make_error(std::move(header.error()));
        }
        auto check{ValidateHeader(*header)};
        if (!check)
        {
            return make_error(std::move(check.error()));
        }
        return npc::elf::ELFImageHeader{
            .Type = header->e_type,
            .Entry = header->e_entry,
            .ProgramHeaderOffset = header->e_phoff,
            .ProgramHeaderEntrySize = header->e_phentsize,
            .ProgramHeaderCount = header->e_phnum,
        };
    }
    std::expected<std::vector<npc::elf::ELFImageSegment>, std::string> ReadImageSegmentsImpl(npc::elf::ELFFile &file,
                                                                                             const npc::elf::ELFImageHeader &header)
    {
        auto segments{file.read_array_at<Elf32_Phdr>(header.ProgramHeaderOffset, static_cast<std::size_t>(header.ProgramHeaderCount), "程序头表(program header table)")};
        if (!segments)
        {
            return make_error(std::move(segments.error()));
        }
        std::vector<npc::elf::ELFImageSegment> result;
        result.reserve(segments->size());
        for (const auto &segment : *segments)
        {
            result.push_back(npc::elf::ELFImageSegment{
                .Type = segment.p_type,
                .Offset = segment.p_offset,
                .PhysicalAddress = segment.p_paddr,
                .FileSize = segment.p_filesz,
                .MemorySize = segment.p_memsz,
            });
        }
        return result;
    }
}
namespace npc::elf
{
    std::expected<ELFFile, std::string> ELFFile::open(std::filesystem::path path)
    {
        ELFFile file;
        file.path_ = std::move(path);
        file.file_.open(file.path_, std::ios::binary);
        if (!file.file_)
        {
            return make_error("无法打开ELF文件(failed to open ELF file)：" + file.path_.string());
        }
        file.file_.clear();
        file.file_.seekg(0, std::ios::end);
        const auto end{file.file_.tellg()};
        file.file_.clear();
        if (end >= 0)
        {
            file.size_ = static_cast<std::uint64_t>(end);
        }
        return file;
    }
    std::optional<std::uint64_t> ELFFile::size() const noexcept
    {
        return size_;
    }
    std::expected<void, std::string> ELFFile::read_at(std::uint64_t offset, void *buffer, std::size_t bytes, std::string_view what)
    {
        if (buffer == nullptr)
        {
            return make_error("内部错误：读取缓冲区为空(internal error: null read buffer)");
        }
        if (!can_cast_to_streamoff(offset))
        {
            return make_error(std::string(what) + "偏移过大(offset is too large)");
        }
        if (!can_cast_to_streamsize(bytes))
        {
            return make_error(std::string(what) + "大小过大(size is too large)");
        }
        file_.clear();
        file_.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
        if (!file_)
        {
            return make_error("无法定位到" + std::string(what) + "(failed to seek)");
        }
        file_.read(static_cast<char *>(buffer), static_cast<std::streamsize>(bytes));
        if (file_.gcount() != static_cast<std::streamsize>(bytes))
        {
            return make_error("无法完整读取" + std::string(what) + "(failed to read complete object)");
        }
        return {};
    }
    std::expected<ELFImageHeader, std::string> ReadImageHeader(ELFFile &file)
    {
        std::array<unsigned char, EI_NIDENT> identification{};
        auto result{file.read_at(0, identification.data(), identification.size(), "ELF标识(ELF identification)")};
        if (!result)
        {
            return make_error(std::move(result.error()));
        }
        if (identification[EI_CLASS] != ELFCLASS32)
        {
            return make_error("ELF类别不匹配(ELF class mismatch)：仅支持 ELF32");
        }
        return ReadImageHeaderImpl(file);
    }
    std::expected<std::vector<ELFImageSegment>, std::string> ReadImageSegments(ELFFile &file, const ELFImageHeader &header)
    {
        return ReadImageSegmentsImpl(file, header);
    }
}
