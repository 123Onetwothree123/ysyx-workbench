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
    const auto record{common::ParseTraceRecord<Addr>(
        line, common::TraceParseOptions{
                  common::TraceDialect::AddressOnly, false, true})};
    if (!record)
        return std::nullopt;
    return record->address;
}

auto TraceReader::next() -> std::optional<Addr>
{
    if (!impl_)
        return std::nullopt;

    return common::ReadNextRecord(impl_->reader, count_,
                                  [this](const std::string& line) { return try_parse(line); });
}
