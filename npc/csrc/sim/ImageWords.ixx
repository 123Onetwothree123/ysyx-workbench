module;

// 镜像字节流 → SoC RAM 字序列的共享打包器。
//
// DUT（Verilator，port 赋值）和 GSIM harness（set_*/step）只在写口协议上
// 不同，字节顺序、cache padding、尾部清零和窗口越界检查必须完全一致。
// 这里只负责生成 (RAM word index, word value) 序列，由调用方决定怎么写入
// RTL，因此不依赖 Verilator/GSIM 任一侧的类型。
//
// 全局模块片段只用标准头，不 import std：GSIM 侧用 clang 编译本模块，
// 没有可用的 std 模块。
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>

export module npc.ImageWords;

export namespace npc::image
{

inline std::string FormatHex(std::uint64_t Value)
{
    constexpr char Digits[]{"0123456789abcdef"};
    std::string Text;
    do
    {
        Text.insert(Text.begin(), Digits[Value & 0xfU]);
        Value >>= 4U;
    } while (Value != 0);
    return Text;
}

struct Layout
{
    std::uint64_t RAMBase{0};
    // 0 表示未知窗口；未知时不检查镜像是否越界。
    std::uint64_t RAMSize{0};
    std::uint64_t ImageBase{0};
    // 镜像整体后移的字节数；GSIM 用它对齐 cache line，Verilator 为 0。
    std::size_t CachePaddingBytes{0};
    // 镜像之后额外清零的字节数；Verilator 的 64 KiB 尾部边距，GSIM 为 0。
    std::size_t ZeroMarginBytes{0};
    // SoC host 写口字宽（字节）。
    std::size_t WordWidth{0};
};

// 在写任何 RAM 字之前校验窗口/对齐；返回空字符串表示成功。
[[nodiscard]] inline std::string ValidateImage(std::size_t ImageBytes,
                                               const Layout &layout)
{
    const std::size_t Width{layout.WordWidth};
    if (Width == 0 || Width > sizeof(std::uint64_t) ||
        (Width & (Width - 1U)) != 0)
    {
        return "不支持的 SoC RAM 字宽：" + std::to_string(Width);
    }
    if (layout.ImageBase < layout.RAMBase)
    {
        return "镜像起始地址 0x" + FormatHex(layout.ImageBase) +
               " 低于 RAM 基址 0x" + FormatHex(layout.RAMBase);
    }
    const std::uint64_t WindowOffset{layout.ImageBase - layout.RAMBase};
    if (WindowOffset >
        std::numeric_limits<std::uint64_t>::max() - layout.CachePaddingBytes)
    {
        return "镜像起始偏移溢出";
    }
    const std::uint64_t StartOffset{
        WindowOffset + static_cast<std::uint64_t>(layout.CachePaddingBytes)};
    if (StartOffset % Width != 0)
    {
        return "镜像起始偏移 " + std::to_string(StartOffset) +
               " 未按 RAM 字宽 " + std::to_string(Width) + " 对齐";
    }
    // 与 Platform::FitsWithinCapacity 是同一判据的展开写法；本模块要在
    // GSIM 构建中单独预编译（只带 ImageWords/ResetSequencer），不能
    // import Platform，因此这里保留展开形式，语义必须保持一致：
    // RAMSize != 0 时，零字节镜像允许落在 RAMSize 末尾。
    if (layout.RAMSize != 0 &&
        (StartOffset > layout.RAMSize ||
         ImageBytes > layout.RAMSize - StartOffset))
    {
        return "镜像 " + std::to_string(ImageBytes) + " 字节 + " +
               std::to_string(layout.CachePaddingBytes) +
               " 字节填充，超过 RAM " + std::to_string(layout.RAMSize) +
               " 字节";
    }
    return {};
}

// 输入字节流，按 SoC 字宽小端打包并逐字回调 emit(index, word)。
// 返回空字符串表示成功；否则返回可直接展示的错误原因。
// 所有校验在第一次 emit 之前完成，失败时不会写出半个镜像。
template <typename Word, typename Emit>
[[nodiscard]] std::string PackImageWords(const std::uint8_t *image,
                                         std::size_t ImageBytes,
                                         const Layout &layout,
                                         Emit &&emit)
{
    static_assert(std::is_unsigned_v<Word>,
                  "SoC RAM 字必须是无符号整数类型");
    if (auto error{ValidateImage(ImageBytes, layout)}; !error.empty())
    {
        return error;
    }
    const std::size_t Width{layout.WordWidth};
    const std::uint64_t StartOffset{
        layout.ImageBase - layout.RAMBase + layout.CachePaddingBytes};

    std::uint64_t EndBytes{StartOffset + ImageBytes};
    if (layout.ZeroMarginBytes >
        std::numeric_limits<std::uint64_t>::max() - EndBytes)
    {
        EndBytes = std::numeric_limits<std::uint64_t>::max();
    }
    else
    {
        EndBytes += layout.ZeroMarginBytes;
    }
    if (layout.RAMSize != 0 && EndBytes > layout.RAMSize)
    {
        EndBytes = layout.RAMSize;
    }
    std::uint64_t EndIndex{EndBytes / Width +
                           (EndBytes % Width != 0 ? 1U : 0U)};
    if (layout.RAMSize != 0)
    {
        const std::uint64_t RAMWords{layout.RAMSize / Width};
        if (EndIndex > RAMWords)
        {
            EndIndex = RAMWords;
        }
    }

    const std::uint64_t StartIndex{StartOffset / Width};
    for (std::uint64_t WordIndex{StartIndex}; WordIndex < EndIndex;
         ++WordIndex)
    {
        std::uint64_t Value{0};
        const std::uint64_t ByteBase{WordIndex * Width};
        for (std::size_t ByteIndex{0}; ByteIndex < Width; ++ByteIndex)
        {
            const std::uint64_t Absolute{ByteBase + ByteIndex};
            if (Absolute < StartOffset)
            {
                continue;
            }
            const std::uint64_t ImageIndex{Absolute - StartOffset};
            if (ImageIndex < ImageBytes)
            {
                Value |= static_cast<std::uint64_t>(
                             image[static_cast<std::size_t>(ImageIndex)])
                         << (ByteIndex * 8U);
            }
        }
        emit(WordIndex, static_cast<Word>(Value));
    }
    return {};
}

} // namespace npc::image
