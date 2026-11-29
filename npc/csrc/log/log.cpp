module;
module npc.log;
import npc.NPCConfig;
import npc.Output;

std::expected<void, std::string> log_init(Output &out) noexcept
{
    if constexpr (npc::HasLogToFile)
    {
        try
        {
            std::filesystem::create_directories(std::filesystem::path{npc::LogDir});
            auto now{std::chrono::zoned_time{std::chrono::current_zone(), std::chrono::system_clock::now()}};
            auto filename{std::format("{}/{:%Y%m%d-%H%M%S}.log", npc::LogDir, now)};
            auto result{out.OpenFile(filename)};
            if (!result)
            {
                return result;
            }
        }
        catch (const std::exception &error)
        {
            return std::unexpected{
                std::format("无法初始化日志目录 {}：{}", npc::LogDir, error.what())};
        }
    }
    return {};
}

void log_close(Output &out)
{
    if constexpr (npc::HasLogToFile)
    {
        out.CloseFile();
    }
}

namespace
{
struct LogLevelDescription
{
    LogLevel Level;
    std::string_view Text;
    OutputLevel Output;
};
// 日志文本和输出级别过滤由同一张表派生，避免两处分别维护。
constexpr LogLevelDescription LogLevelDescriptions[]{
    {LogLevel::Error, "ERROR", OutputLevel::Error},
    {LogLevel::Warn, "WARN", OutputLevel::Warn},
    {LogLevel::Info, "INFO", OutputLevel::Info},
    {LogLevel::Debug, "DEBUG", OutputLevel::Debug},
};
LogLevelDescription DescribeLogLevel(LogLevel level) noexcept
{
    for (const auto &description : LogLevelDescriptions)
    {
        if (description.Level == level)
        {
            return description;
        }
    }
    return {level, "???", OutputLevel::Debug};
}
}

void log_write(Output &out, LogLevel level, std::string_view msg, std::source_location loc) {
    const auto description{DescribeLogLevel(level)};
    std::string line;
    if constexpr (npc::HasLogTimestamp)
    {
        auto now{std::chrono::zoned_time{std::chrono::current_zone(), std::chrono::system_clock::now()}};
        line += std::format("[{:%H:%M:%S}] ", now);
    }
    line += std::format("[{}] ", description.Text);
    if constexpr (npc::HasLogSourceLocation)
    {
        line += std::format("{}:{} ", loc.file_name(), loc.line());
    }
    line += msg;
    static_cast<void>(loc);
    out.Write(description.Output, line);
}
