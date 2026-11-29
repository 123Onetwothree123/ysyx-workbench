module npc.NPCSimResult;
import std;
import CSVEscape;
import npc.NPCConfig;
import npc.PerfCounterDescriptors;

namespace
{
using Metadata = std::unordered_map<std::string, std::string>;

Metadata LoadMetadata(const std::filesystem::path &path)
{
    Metadata metadata;
    auto input{std::ifstream{path}};
    for (std::string line; std::getline(input, line);)
    {
        const auto separator{line.find('=')};
        if (separator == std::string::npos || separator == 0)
            continue;
        metadata.insert_or_assign(
            line.substr(0, separator), line.substr(separator + 1));
    }
    return metadata;
}

std::string MetadataValue(
    const Metadata &metadata,
    std::string_view key,
    std::string_view fallback = "unknown")
{
    if (const auto found{metadata.find(std::string{key})}; found != metadata.end())
        return found->second;
    return std::string{fallback};
}

bool IsPositiveFiniteNumber(std::string_view text)
{
    if (text.empty())
        return false;
    double value{};
    const auto [end, error]{std::from_chars(
        text.data(), text.data() + text.size(), value, std::chars_format::general)};
    return error == std::errc{} && end == text.data() + text.size() &&
           std::isfinite(value) && value > 0.0;
}

std::filesystem::path CreateUniqueDirectory(
    const std::filesystem::path &root,
    std::string_view name,
    const char *message)
{
    for (std::size_t suffix{0};; ++suffix)
    {
        const auto directory_name{suffix == 0
            ? std::string{name}
            : std::format("{}-{}", name, suffix)};
        const auto candidate{root / directory_name};
        std::error_code error;
        if (std::filesystem::create_directory(candidate, error))
            return candidate;
        // 已存在（含未置错误码的情形）时换下一个后缀。
        if (error == std::errc::file_exists || !error)
            continue;
        throw std::filesystem::filesystem_error{
            std::string{message}, candidate, error};
    }
}
}

std::filesystem::path NPCSimResult::CreateDefaultResultDirectory()
{
    const auto now{std::chrono::system_clock::now()};
    const auto now_time{std::chrono::system_clock::to_time_t(now)};
    const auto *local_time{std::localtime(&now_time)};
    if (local_time == nullptr)
    {
        throw std::runtime_error{"无法生成性能结果时间戳"};
    }

    std::ostringstream timestamp_stream;
    timestamp_stream << std::put_time(local_time, "%Y%m%d-%H%M%S");
    if (!timestamp_stream)
    {
        throw std::runtime_error{"无法格式化性能结果时间戳"};
    }
    const auto timestamp{timestamp_stream.str()};

    const std::filesystem::path result_root{"NPCSimResult"};
    std::filesystem::create_directories(result_root);
    return CreateUniqueDirectory(
        result_root, timestamp, "无法创建默认性能结果目录");
}

void NPCSimResult::Save(
    std::filesystem::path result_dir,
    const DicArchCounterStats &stats,
    std::size_t total_cycles,
    std::size_t total_instructions)
{
    constexpr unsigned schema_version{9};
    double ipc{0.0};
    if (total_cycles > 0)
    {
        ipc = static_cast<double>(total_instructions) / static_cast<double>(total_cycles);
    }
    double mem_exu_residency_avg{0.0};
    if (stats[CounterId::MemoryAccessOperation] > 0)
    {
        mem_exu_residency_avg =
            static_cast<double>(stats[CounterId::MemoryAccessOperationActiveCycle]) /
            static_cast<double>(stats[CounterId::MemoryAccessOperation]);
    }
    double load_avg{0.0};
    if (stats[CounterId::LoadData] > 0)
    {
        load_avg = static_cast<double>(stats[CounterId::LoadStoreUnitLoadActiveCycle]) / static_cast<double>(stats[CounterId::LoadData]);
    }
    double store_avg{0.0};
    if (stats[CounterId::StoreData] > 0)
    {
        store_avg = static_cast<double>(stats[CounterId::LoadStoreUnitStoreActiveCycle]) / static_cast<double>(stats[CounterId::StoreData]);
    }
    const auto icache{EstimateCachePerformance(
        stats[CounterId::ICacheHit],
        stats[CounterId::ICacheMiss],
        stats[CounterId::InstructionFetchStallAR] + stats[CounterId::InstructionFetchStallR])};
    const auto dcache{EstimateCachePerformance(
        stats[CounterId::DCacheHit],
        stats[CounterId::DCacheMiss],
        stats[CounterId::DCacheRefillRequestCycle] + stats[CounterId::DCacheRefillResponseCycle])};
    std::filesystem::create_directories(result_dir);
    Metadata build_metadata;
    if (!npc::PerfBuildMetadataFile.empty())
    {
        build_metadata = LoadMetadata(
            std::filesystem::path{npc::PerfBuildMetadataFile});
    }
#ifdef VRISCV32E_NPC
    constexpr std::string_view rtl_target{"npc"};
    constexpr std::string_view rtl_hash_key{"rtl_npc_sha256"};
#else
    constexpr std::string_view rtl_target{"soc"};
    constexpr std::string_view rtl_hash_key{"rtl_soc_sha256"};
#endif
    const auto commit{MetadataValue(build_metadata, "commit")};
    const auto git_dirty{MetadataValue(build_metadata, "git_dirty")};
    const auto message{MetadataValue(build_metadata, "message", "")};
    const auto config_sha256{MetadataValue(build_metadata, "config_sha256")};
    const auto config_summary{MetadataValue(build_metadata, "config_summary")};
    const auto rtl_sha256{MetadataValue(build_metadata, rtl_hash_key)};
    const auto pdk{MetadataValue(build_metadata, "pdk", npc::PDK)};

    std::string freq{"0"};
    std::string area{"0"};
    bool synth_metadata_valid{false};
    if (!npc::PerfSynthFile.empty())
    {
        const auto synth_metadata{
            LoadMetadata(std::filesystem::path{npc::PerfSynthFile})};
        const auto synth_frequency{
            MetadataValue(synth_metadata, "frequency_mhz", "")};
        const auto synth_area{
            MetadataValue(synth_metadata, "area_um2", "")};
        synth_metadata_valid =
            MetadataValue(build_metadata, "format", "") == "1" &&
            MetadataValue(synth_metadata, "format", "") == "2" &&
            MetadataValue(synth_metadata, "target", "") == rtl_target &&
            MetadataValue(synth_metadata, "pdk", "") == pdk &&
            MetadataValue(synth_metadata, "config_sha256", "") == config_sha256 &&
            MetadataValue(synth_metadata, "rtl_sha256", "") == rtl_sha256 &&
            MetadataValue(synth_metadata, "measurement_valid", "") == "1" &&
            config_sha256 != "unknown" && rtl_sha256 != "unknown" &&
            IsPositiveFiniteNumber(synth_frequency) &&
            IsPositiveFiniteNumber(synth_area);
        if (synth_metadata_valid)
        {
            freq = synth_frequency;
            area = synth_area;
        }
    }

    struct CsvField
    {
        std::string_view name;
        std::function<std::string()> value;
    };
    // 计数器列的名字、顺序和值都由 npc.PerfCounterDescriptors 的同一张
    // descriptor/CSV 顺序表提供；这里只保留元数据列。
    const auto CounterColumn = [&stats](CounterId Id) {
        const auto &descriptor{npc::CounterDescriptorFor(Id)};
        return CsvField{
            descriptor.CSVLabel,
            [&stats, Id, format = descriptor.CSVFormat]() -> std::string {
                if (format == npc::CounterCSVFormat::Fixed2)
                {
                    return std::format(
                        "{:.2f}", static_cast<double>(stats[Id]));
                }
                return std::to_string(stats[Id]);
            }};
    };
    std::vector<CsvField> csv_fields{
        {"schema_version", [&] { return std::to_string(schema_version); }},
        {"commit", [&] { return commit; }},
        {"git_dirty", [&] { return git_dirty; }},
        {"config_sha256", [&] { return config_sha256; }},
        {"config_summary", [&] { return config_summary; }},
        {"rtl_target", [&] { return std::string{rtl_target}; }},
        {"rtl_sha256", [&] { return rtl_sha256; }},
        {"pdk", [&] { return pdk; }},
        {"synth_metadata_valid", [&] { return synth_metadata_valid ? "1" : "0"; }},
        {"说明", [&] { return message; }},
        {"仿真周期数", [&] { return std::to_string(total_cycles); }},
        {"退休指令数", [&] { return std::to_string(total_instructions); }},
        {"IPC", [&] { return std::format("{:.4f}", ipc); }},
        {"综合目标频率(MHz)", [&] { return freq; }},
        {"综合面积(um^2)", [&] { return area; }},
    };
    // 计数器/派生列顺序来自 PerfCounterList.def 的 CSV 顺序段；这里的
    // 元数据列固定在表头，不参与该顺序表。
    csv_fields.reserve(csv_fields.size() + npc::CSVColumnCount);
    for (const auto &column : npc::CSVColumnDescriptors)
    {
        switch (column.Kind)
        {
        case npc::CSVColumnKind::Counter:
            csv_fields.push_back(CounterColumn(column.Id));
            break;
        case npc::CSVColumnKind::ConditionalBranch:
            csv_fields.push_back(
                {column.Label,
                 [&] { return std::to_string(ConditionalBranchCount(stats)); }});
            break;
        case npc::CSVColumnKind::ClassifiedEXUOperation:
            csv_fields.push_back(
                {column.Label,
                 [&] {
                     return std::to_string(ClassifiedInstructionCount(stats));
                 }});
            break;
        case npc::CSVColumnKind::MemoryOperationEXUResidency:
            csv_fields.push_back(
                {column.Label,
                 [&] {
                     return std::format("{:.2f}", mem_exu_residency_avg);
                 }});
            break;
        case npc::CSVColumnKind::LoadStoreUnitReadAmortized:
            csv_fields.push_back(
                {column.Label,
                 [&] { return std::format("{:.2f}", load_avg); }});
            break;
        case npc::CSVColumnKind::LoadStoreUnitWriteAmortized:
            csv_fields.push_back(
                {column.Label,
                 [&] { return std::format("{:.2f}", store_avg); }});
            break;
        case npc::CSVColumnKind::InstructionCacheMissServiceCycle:
            csv_fields.push_back(
                {column.Label,
                 [&] {
                     return std::format(
                         "{:.2f}", icache.miss_service_cycle);
                 }});
            break;
        case npc::CSVColumnKind::InstructionCacheAMAT:
            csv_fields.push_back(
                {column.Label,
                 [&] { return std::format("{:.2f}", icache.amat); }});
            break;
        case npc::CSVColumnKind::DataCacheMissServiceCycle:
            csv_fields.push_back(
                {column.Label,
                 [&] {
                     return std::format(
                         "{:.2f}", dcache.miss_service_cycle);
                 }});
            break;
        case npc::CSVColumnKind::DataCacheAMAT:
            csv_fields.push_back(
                {column.Label,
                 [&] { return std::format("{:.2f}", dcache.amat); }});
            break;
        }
    }

    // 表头与数据行共用同一张 descriptor，避免两处列顺序漂移。
    std::vector<std::string_view> csv_header;
    std::vector<std::string> csv_row;
    csv_header.reserve(csv_fields.size());
    csv_row.reserve(csv_fields.size());
    for (const auto &field : csv_fields)
    {
        csv_header.push_back(field.name);
        csv_row.push_back(field.value());
    }

    auto csv_file{
#ifdef VRISCV32E_NPC
        result_dir / (std::string{"result_npc_"} + std::string{npc::PDK} + ".csv")
#else
        result_dir / (std::string{"result_ysyxsoc_"} + std::string{npc::PDK} + ".csv")
#endif
    };

    // 先写临时目录再 rename，避免留下半截 CSV。
    const auto staging_dir{CreateUniqueDirectory(
        result_dir, ".npc-result-tmp", "无法创建性能结果临时目录")};

    const auto staging_file{staging_dir / csv_file.filename()};
    try
    {
        {
            auto out{std::ofstream{staging_file.string(), std::ios::binary}};
            if (!out.is_open())
            {
                throw std::runtime_error{
                    std::format("无法打开性能结果文件 '{}'", csv_file.string())};
            }
            out << "\xEF\xBB\xBF";
            common::WriteCSVRow(out, csv_header);
            common::WriteCSVRow(out, csv_row);
            out.close();
            if (!out)
            {
                throw std::runtime_error{
                    std::format("无法写入性能结果文件 '{}'", csv_file.string())};
            }
        }
        std::filesystem::rename(staging_file, csv_file);
    }
    catch (...)
    {
        std::error_code ignored;
        std::filesystem::remove_all(staging_dir, ignored);
        throw;
    }
    {
        std::error_code ignored;
        std::filesystem::remove(staging_dir, ignored);
        if (std::filesystem::exists(staging_dir, ignored))
        {
            std::println(std::cerr, "警告：无法清理性能结果临时目录 '{}'",
                         staging_dir.string());
        }
    }

    std::println("");
    std::println("单次记录: {}", csv_file.string());
}
