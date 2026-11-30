module DTraceReader;
import std;
import TraceLineReader;
import AccessRecord;

struct DTraceReader::Impl
{
    common::LineReader reader;
    explicit Impl(const std::string& path) : reader{path} {}
};

DTraceReader::DTraceReader(const std::string& path)
    : impl{std::make_unique<Impl>(path)}
{
}

DTraceReader::~DTraceReader() = default;

std::optional<AccessRecord> DTraceReader::next()
{
    if (!impl)
    {
        return std::nullopt;
    }
    return common::ReadNextRecord(impl->reader, count,
                                  [this](const std::string& line) { return TryParse(line); });
}

std::optional<AccessRecord> DTraceReader::TryParse(std::string_view line)
{
    const auto record{common::ParseTraceRecord<Addr>(
        line, common::TraceParseOptions{
                  common::TraceDialect::Access, true, false})};
    if (!record)
    {
        return std::nullopt;
    }
    return AccessRecord{record->address, record->is_write};
}

std::size_t DTraceReader::GetCount() const
{
    return count;
}
