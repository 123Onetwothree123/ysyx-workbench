module trace;
import std;
import TraceLineReader;
import types;

struct TraceReader::Impl
{
    common::LineReader reader;
    explicit Impl(const std::string& path) : reader{path} {}
};

TraceReader::TraceReader(const std::string& path)
    : impl_{std::make_unique<Impl>(path)}
{
}

TraceReader::~TraceReader() = default;

auto TraceReader::try_parse(const std::string& line) -> std::optional<Addr>
{
    if (common::IsCommentLine(line))
        return std::nullopt;

    // mtrace 格式: "Memory Read: PC=0x..., Addr=0x..., Data=..."
    if (line.starts_with("Memory Read") || line.starts_with("Memory Write")) {
        if (const auto address{common::ParseMtraceAddress<Addr>(
                line, "Addr=0x", common::MtraceAddressTerminator::RequireDelimiter)})
            return address;
        return common::ParseMtraceAddress<Addr>(
            line, "Addr=0X", common::MtraceAddressTerminator::RequireDelimiter);
    }

    if (line.starts_with("0x") || line.starts_with("0X"))
        return common::ParseFull<Addr>(std::string_view{line}.substr(2), 16);
    // 统一按十进制解析，避免 stoul(base 0) 把 "0123" 当八进制
    return common::ParseFull<Addr>(line, 10);
}

auto TraceReader::next() -> std::optional<Addr>
{
    if (!impl_)
        return std::nullopt;

    return common::ReadNextRecord(impl_->reader, count_,
                                  [this](const std::string& line) { return try_parse(line); });
}
