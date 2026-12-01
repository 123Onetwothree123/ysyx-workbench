module npc.configgen;
import std;
namespace npc::configgen {
namespace {
struct JsonValue {
    enum class Kind {
        Null,
        Boolean,
        Number,
        String,
        Array,
        Object,
    };
    Kind kind{Kind::Null};
    bool booleanValue{false};
    std::string scalar;
    std::vector<JsonValue> arrayValue;
    std::map<std::string, JsonValue> objectValue;
};
class JsonParser {
public:
    explicit JsonParser(std::string_view text) : text_(text) {}
    JsonValue parse()
    {
        skipWhitespace();
        auto value = parseValue();
        skipWhitespace();
        if (position_ != text_.size())
            fail("值之后还有多余字符");
        return value;
    }
private:
    [[noreturn]] void fail(const std::string &message) const
    {
        throw std::runtime_error("板级 JSON 解析失败（位置 " +
                                 std::to_string(position_) + "）：" + message);
    }
    char peek() const
    {
        return position_ < text_.size() ? text_[position_] : '\0';
    }
    void expect(char character)
    {
        if (peek() != character)
            fail(std::string{"期望 '"} + character + "'");
        ++position_;
    }
    void skipWhitespace()
    {
        while (position_ < text_.size() &&
               std::isspace(static_cast<unsigned char>(text_[position_])))
            ++position_;
    }
    static int hexDigit(char character)
    {
        if (character >= '0' && character <= '9')
            return character - '0';
        if (character >= 'a' && character <= 'f')
            return character - 'a' + 10;
        if (character >= 'A' && character <= 'F')
            return character - 'A' + 10;
        return -1;
    }
    static void appendUtf8(std::string &output, unsigned codepoint)
    {
        if (codepoint <= 0x7f) {
            output.push_back(static_cast<char>(codepoint));
        } else if (codepoint <= 0x7ff) {
            output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        } else {
            output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
            output.push_back(
                static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
            output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
        }
    }
    std::string parseString()
    {
        expect('"');
        std::string result;
        while (position_ < text_.size()) {
            const char character = text_[position_++];
            if (character == '"')
                return result;
            if (character != '\\') {
                result.push_back(character);
                continue;
            }
            if (position_ >= text_.size())
                fail("字符串转义不完整");
            const char escaped = text_[position_++];
            switch (escaped) {
            case '"': result.push_back('"'); break;
            case '\\': result.push_back('\\'); break;
            case '/': result.push_back('/'); break;
            case 'b': result.push_back('\b'); break;
            case 'f': result.push_back('\f'); break;
            case 'n': result.push_back('\n'); break;
            case 'r': result.push_back('\r'); break;
            case 't': result.push_back('\t'); break;
            case 'u': {
                unsigned codepoint = 0;
                for (int index = 0; index < 4; ++index) {
                    if (position_ >= text_.size())
                        fail("Unicode 转义不完整");
                    const int digit = hexDigit(text_[position_++]);
                    if (digit < 0)
                        fail("Unicode 转义含非法十六进制字符");
                    codepoint = (codepoint << 4) | static_cast<unsigned>(digit);
                }
                appendUtf8(result, codepoint);
                break;
            }
            default: fail("未知转义字符"); break;
            }
        }
        fail("字符串未闭合");
    }
    JsonValue parseNumber()
    {
        const auto start = position_;
        if (peek() == '-')
            ++position_;
        if (!std::isdigit(static_cast<unsigned char>(peek())))
            fail("非法数字");
        while (std::isdigit(static_cast<unsigned char>(peek())))
            ++position_;
        if (peek() == '.') {
            ++position_;
            if (!std::isdigit(static_cast<unsigned char>(peek())))
                fail("小数点后缺少数字");
            while (std::isdigit(static_cast<unsigned char>(peek())))
                ++position_;
        }
        if (peek() == 'e' || peek() == 'E') {
            ++position_;
            if (peek() == '+' || peek() == '-')
                ++position_;
            if (!std::isdigit(static_cast<unsigned char>(peek())))
                fail("指数部分缺少数字");
            while (std::isdigit(static_cast<unsigned char>(peek())))
                ++position_;
        }
        JsonValue value;
        value.kind = JsonValue::Kind::Number;
        value.scalar = std::string{text_.substr(start, position_ - start)};
        return value;
    }
    JsonValue parseArray()
    {
        expect('[');
        JsonValue value;
        value.kind = JsonValue::Kind::Array;
        skipWhitespace();
        if (peek() == ']') {
            ++position_;
            return value;
        }
        for (;;) {
            skipWhitespace();
            value.arrayValue.push_back(parseValue());
            skipWhitespace();
            if (peek() == ',') {
                ++position_;
                continue;
            }
            expect(']');
            break;
        }
        return value;
    }
    JsonValue parseObject()
    {
        expect('{');
        JsonValue value;
        value.kind = JsonValue::Kind::Object;
        skipWhitespace();
        if (peek() == '}') {
            ++position_;
            return value;
        }
        for (;;) {
            skipWhitespace();
            if (peek() != '"')
                fail("对象字段名必须是字符串");
            auto key = parseString();
            skipWhitespace();
            expect(':');
            skipWhitespace();
            auto field = parseValue();
            if (!value.objectValue.emplace(std::move(key), std::move(field))
                     .second)
                fail("对象字段重复");
            skipWhitespace();
            if (peek() == ',') {
                ++position_;
                continue;
            }
            expect('}');
            break;
        }
        return value;
    }
    JsonValue parseValue()
    {
        switch (peek()) {
        case '{': return parseObject();
        case '[': return parseArray();
        case '"': {
            JsonValue value;
            value.kind = JsonValue::Kind::String;
            value.scalar = parseString();
            return value;
        }
        case 't': {
            if (text_.substr(position_, 4) != "true")
                fail("非法字面量");
            position_ += 4;
            JsonValue value;
            value.kind = JsonValue::Kind::Boolean;
            value.booleanValue = true;
            return value;
        }
        case 'f': {
            if (text_.substr(position_, 5) != "false")
                fail("非法字面量");
            position_ += 5;
            JsonValue value;
            value.kind = JsonValue::Kind::Boolean;
            return value;
        }
        case 'n': {
            if (text_.substr(position_, 4) != "null")
                fail("非法字面量");
            position_ += 4;
            return JsonValue{};
        }
        default: return parseNumber();
        }
    }
    std::string_view text_;
    std::size_t position_{0};
};
std::string trimText(const std::string &text)
{
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
        return {};
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}
const JsonValue &requireField(const JsonValue &object, const std::string &key,
                              const std::string &where)
{
    const auto found = object.objectValue.find(key);
    if (found == object.objectValue.end())
        throw std::runtime_error(where + " 缺少字段 " + key);
    return found->second;
}
const JsonValue &requireObject(const JsonValue &value,
                               const std::string &where)
{
    if (value.kind != JsonValue::Kind::Object)
        throw std::runtime_error(where + " 必须是对象");
    return value;
}
std::string readText(const JsonValue &value, const std::string &where)
{
    if (value.kind != JsonValue::Kind::String)
        throw std::runtime_error(where + " 必须是字符串");
    const auto text = trimText(value.scalar);
    if (text.empty())
        throw std::runtime_error(where + " 不能为空");
    return text;
}
std::uint64_t readInteger(const JsonValue &value, const std::string &where,
                          const Config *configValues = nullptr)
{
    std::string text;
    int base = 0;
    if (value.kind == JsonValue::Kind::String) {
        text = trimText(value.scalar);
        base = 0;
    } else if (value.kind == JsonValue::Kind::Number) {
        text = value.scalar;
        base = 10;
    } else {
        throw std::runtime_error(where + " 必须是整数、0x 字符串或 $KEY 引用");
    }
    // $KEY 只从 flat/派生配置取值，解析后仍走原有整数校验。
    if (!text.empty() && text.front() == '$') {
        if (configValues == nullptr)
            throw std::runtime_error(where + " 引用 " + text +
                                     "，但当前调用没有提供 flat 配置");
        const auto referenceKey = trimText(text.substr(1));
        if (referenceKey.empty())
            throw std::runtime_error(where + " 的配置引用缺少键名");
        const auto found = configValues->find(referenceKey);
        if (found == configValues->end())
            throw std::runtime_error(where + " 引用的配置项 " +
                                     referenceKey + " 不存在");
        text = trimText(found->second);
        base = 0;
        if (text.empty())
            throw std::runtime_error(where + " 引用的配置项 " +
                                     referenceKey + " 为空");
    }
    if (text.empty() || text.front() == '-')
        throw std::runtime_error(where + " 必须是非负整数");
    if (base == 10 && text.find_first_of(".eE") != std::string::npos)
        throw std::runtime_error(where + " 必须是整数");
    try {
        std::size_t consumed = 0;
        const auto number = std::stoull(text, &consumed, base);
        if (consumed != text.size())
            throw std::invalid_argument{"trailing characters"};
        return number;
    } catch (const std::exception &) {
        throw std::runtime_error(where + " 不是合法整数: " + text);
    }
}
std::uint64_t readUnsignedField(const JsonValue &object, const std::string &key,
                                const std::string &where,
                                const Config *configValues = nullptr)
{
    return readInteger(requireField(object, key, where), where + "." + key,
                       configValues);
}
BoardRegionKind readRegionKind(const std::string &text, const std::string &where)
{
    if (text == "ram")
        return BoardRegionKind::RAM;
    if (text == "rom")
        return BoardRegionKind::ROM;
    if (text == "flash")
        return BoardRegionKind::Flash;
    throw std::runtime_error(where + " 只允许 ram/rom/flash，实际为 " + text);
}
BoardEntryPolicy readEntryPolicy(const std::string &text,
                                 const std::string &where)
{
    if (text == "require-reset")
        return BoardEntryPolicy::RequireReset;
    if (text == "require-in-executable")
        return BoardEntryPolicy::RequireInExecutable;
    if (text == "allow-any")
        return BoardEntryPolicy::AllowAny;
    throw std::runtime_error(
        where + " 只允许 require-reset/require-in-executable/allow-any，实际为 " +
        text);
}
BoardPlatformMode readPlatformMode(const std::string &text,
                                   const std::string &where)
{
    if (text == "direct")
        return BoardPlatformMode::Direct;
    if (text == "soc")
        return BoardPlatformMode::SOC;
    throw std::runtime_error(where + " 只允许 direct/soc，实际为 " + text);
}
BoardRawMode readRawMode(const std::string &text, const std::string &where)
{
    if (text == "single")
        return BoardRawMode::Single;
    if (text == "mirror")
        return BoardRawMode::Mirror;
    throw std::runtime_error(where + " 只允许 single/mirror，实际为 " + text);
}
bool regionExists(const BoardProfile &board, const std::string &name)
{
    for (const auto &region : board.regions) {
        if (region.name == name)
            return true;
    }
    return false;
}
bool formatExists(const BoardProfile &board, const std::string &format)
{
    for (const auto &item : board.formats) {
        if (item == format)
            return true;
    }
    return false;
}
bool regionExecutable(BoardRegionKind kind)
{
    return kind == BoardRegionKind::RAM || kind == BoardRegionKind::ROM ||
           kind == BoardRegionKind::Flash;
}
std::string EntryPolicyText(BoardEntryPolicy policy)
{
    switch (policy) {
    case BoardEntryPolicy::RequireReset: return "RequireResetAddress";
    case BoardEntryPolicy::RequireInExecutable:
        return "RequireInExecutableRegion";
    case BoardEntryPolicy::AllowAny: return "AllowAny";
    }
    throw std::runtime_error("未知 EntryPolicy");
}
const char *platformModeName(BoardPlatformMode mode)
{
    switch (mode) {
    case BoardPlatformMode::Direct: return "Direct";
    case BoardPlatformMode::SOC: return "SOC";
    }
    throw std::runtime_error("未知 mode");
}
const char *rawModeName(BoardRawMode mode)
{
    switch (mode) {
    case BoardRawMode::Single: return "Single";
    case BoardRawMode::Mirror: return "Mirror";
    }
    throw std::runtime_error("未知 raw mode");
}
const char *regionKindName(BoardRegionKind kind)
{
    switch (kind) {
    case BoardRegionKind::RAM: return "RAM";
    case BoardRegionKind::ROM: return "ROM";
    case BoardRegionKind::Flash: return "Flash";
    }
    throw std::runtime_error("未知 region kind");
}
void validateRegions(const BoardProfile &board, const std::string &where)
{
    if (board.regions.empty())
        throw std::runtime_error(where + " 不能为空");
    std::set<std::string> names;
    for (const auto &region : board.regions) {
        if (region.RegionSize == 0)
            throw std::runtime_error(where + " 的 " + region.name +
                                     " 大小必须为正");
        if (region.RegionSize >
            std::numeric_limits<std::uint64_t>::max() - region.BaseAddress)
            throw std::runtime_error(where + " 的 " + region.name +
                                     " 超出 64 位地址空间");
        if (!names.emplace(region.name).second)
            throw std::runtime_error(where + " 存在重复 region 名 " +
                                     region.name);
    }
    std::vector<const BoardRegion *> sorted;
    sorted.reserve(board.regions.size());
    for (const auto &region : board.regions)
        sorted.push_back(&region);
    std::sort(sorted.begin(), sorted.end(), [](const auto *left,
                                               const auto *right) {
        return left->BaseAddress < right->BaseAddress;
    });
    for (std::size_t index = 1; index < sorted.size(); ++index) {
        const auto &previous = *sorted[index - 1];
        if (sorted[index]->BaseAddress <
            previous.BaseAddress + previous.RegionSize)
            throw std::runtime_error(where + " 的 region " +
                                     previous.name + " 与 " +
                                     sorted[index]->name + " 重叠");
    }
}
bool containsExecutableAddress(const BoardProfile &board, std::uint64_t address)
{
    for (const auto &region : board.regions) {
        if (regionExecutable(region.kind) && address >= region.BaseAddress &&
            address - region.BaseAddress < region.RegionSize)
            return true;
    }
    return false;
}
std::string formatHex(std::uint64_t value)
{
    std::ostringstream out;
    out << "0x" << std::hex << std::setw(8) << std::setfill('0') << value
        << "ULL";
    return out.str();
}
std::filesystem::path resolveBoardPath(const std::string &configPath,
                                       const std::string &boardPath)
{
    const std::filesystem::path requested{boardPath};
    if (requested.is_absolute()) {
        if (std::filesystem::is_regular_file(requested))
            return requested;
        throw std::runtime_error("找不到板级 JSON " + boardPath);
    }
    std::vector<std::filesystem::path> roots;
    const auto addAncestors = [&](std::filesystem::path start) {
        std::error_code error;
        start = std::filesystem::absolute(start, error);
        if (error)
            return;
        for (;;) {
            roots.push_back(start);
            const auto parent = start.parent_path();
            if (parent.empty() || parent == start)
                break;
            start = parent;
        }
    };
    addAncestors(std::filesystem::current_path());
    if (!configPath.empty()) {
        const std::filesystem::path configFile{configPath};
        addAncestors(configFile.has_parent_path() ? configFile.parent_path()
                                                  : configFile);
    }
    for (const auto &root : roots) {
        const auto candidate = root / requested;
        if (std::filesystem::is_regular_file(candidate))
            return candidate;
    }
    throw std::runtime_error(
        "找不到板级 JSON " + boardPath +
        "（已按当前目录和 --config-json 所在目录逐级查找）");
}
std::vector<std::string> readFormats(const JsonValue &value,
                                     const std::string &where)
{
    if (value.kind != JsonValue::Kind::Array || value.arrayValue.empty())
        throw std::runtime_error(where + " 必须是非空数组");
    std::vector<std::string> formats;
    std::set<std::string> seen;
    for (std::size_t index = 0; index < value.arrayValue.size(); ++index) {
        const auto itemWhere = where + "[" + std::to_string(index) + "]";
        const auto text = readText(value.arrayValue[index], itemWhere);
        if (text != "elf" && text != "raw" && text != "c5")
            throw std::runtime_error(itemWhere + " 只允许 elf/raw/c5，实际为 " +
                                     text);
        if (!seen.emplace(text).second)
            throw std::runtime_error(itemWhere + " 重复: " + text);
        formats.push_back(text);
    }
    return formats;
}
BoardRawPlacement readRawPlacement(const JsonValue &value,
                                   const std::string &where,
                                   const BoardProfile &board)
{
    const auto &object = requireObject(value, where);
    BoardRawPlacement placement;
    placement.mode = readRawMode(
        readText(requireField(object, "mode", where), where + ".mode"),
        where + ".mode");
    const auto regionsValue = requireField(object, "regions", where);
    if (regionsValue.kind != JsonValue::Kind::Array ||
        regionsValue.arrayValue.empty())
        throw std::runtime_error(where + ".regions 必须是非空数组");
    std::set<std::string> seen;
    for (std::size_t index = 0; index < regionsValue.arrayValue.size();
         ++index) {
        const auto itemWhere =
            where + ".regions[" + std::to_string(index) + "]";
        const auto name = readText(regionsValue.arrayValue[index], itemWhere);
        if (!regionExists(board, name))
            throw std::runtime_error(itemWhere + " 引用的 region " + name +
                                     " 不存在");
        if (!seen.emplace(name).second)
            throw std::runtime_error(itemWhere + " 重复: " + name);
        placement.regions.push_back(name);
    }
    if (placement.mode == BoardRawMode::Single &&
        placement.regions.size() != 1)
        throw std::runtime_error(where +
                                 " 在 single 模式下必须恰好包含 1 个 region");
    return placement;
}
std::optional<BoardComposite> readComposite(const JsonValue &value,
                                            const std::string &where,
                                            const BoardProfile &board)
{
    if (value.kind == JsonValue::Kind::Null)
        return std::nullopt;
    const auto &object = requireObject(value, where);
    BoardComposite composite;
    composite.StubBytes = readUnsignedField(object, "StubBytes", where);
    composite.SizeOffset = readUnsignedField(object, "SizeOffset", where);
    if (composite.StubBytes == 0)
        throw std::runtime_error(where + ".StubBytes 必须为正");
    if (composite.SizeOffset >= composite.StubBytes)
        throw std::runtime_error(where + ".SizeOffset 必须小于 StubBytes");
    composite.StubRegion =
        readText(requireField(object, "StubRegion", where),
                 where + ".StubRegion");
    if (!regionExists(board, composite.StubRegion))
        throw std::runtime_error(where + ".StubRegion 引用的 region " +
                                 composite.StubRegion + " 不存在");
    composite.PayloadRegion =
        readText(requireField(object, "PayloadRegion", where),
                 where + ".PayloadRegion");
    if (!regionExists(board, composite.PayloadRegion))
        throw std::runtime_error(where + ".PayloadRegion 引用的 region " +
                                 composite.PayloadRegion + " 不存在");
    return composite;
}
}
BoardProfile loadBoardProfile(const std::string &configPath,
                              const std::string &boardPath,
                              const Config *configValues)
{
    const auto requested = trimText(boardPath);
    if (requested.empty())
        throw std::runtime_error("配置项 BOARD_JSON 为空");
    const auto resolved = resolveBoardPath(configPath, requested);
    const auto text = readFile(resolved.string());
    JsonValue root;
    try {
        root = JsonParser{text}.parse();
    } catch (const std::exception &error) {
        throw std::runtime_error(resolved.string() + ": " + error.what());
    }
    const auto where = resolved.string();
    requireObject(root, where);
    if (root.objectValue.contains("description")) {
        readText(root.objectValue.at("description"), where + ".description");
    }
    BoardProfile board;
    board.name = readText(requireField(root, "name", where), where + ".name");
    board.mode = readPlatformMode(
        readText(requireField(root, "mode", where), where + ".mode"),
        where + ".mode");
    board.ResetAddress =
        readUnsignedField(root, "reset", where, configValues);
    board.EntryPolicy = readEntryPolicy(
        readText(requireField(root, "EntryPolicy", where),
                 where + ".EntryPolicy"),
        where + ".EntryPolicy");
    board.CachePadding =
        readUnsignedField(root, "CachePadding", where, configValues);
    const auto regionsValue = requireField(root, "regions", where);
    if (regionsValue.kind != JsonValue::Kind::Array)
        throw std::runtime_error(where + ".regions 必须是数组");
    for (std::size_t index = 0; index < regionsValue.arrayValue.size();
         ++index) {
        const auto regionWhere =
            where + ".regions[" + std::to_string(index) + "]";
        const auto &item = requireObject(regionsValue.arrayValue[index],
                                         regionWhere);
        BoardRegion region;
        region.name = readText(requireField(item, "name", regionWhere),
                               regionWhere + ".name");
        region.BaseAddress =
            readUnsignedField(item, "base", regionWhere, configValues);
        region.RegionSize =
            readUnsignedField(item, "size", regionWhere, configValues);
        region.kind = readRegionKind(
            readText(requireField(item, "kind", regionWhere),
                     regionWhere + ".kind"),
            regionWhere + ".kind");
        board.regions.push_back(std::move(region));
    }
    board.formats = readFormats(requireField(root, "formats", where),
                                where + ".formats");
    board.RawPlacement = readRawPlacement(
        requireField(root, "raw", where), where + ".raw", board);
    if (const auto found = root.objectValue.find("composite");
        found != root.objectValue.end())
        board.composite = readComposite(found->second,
                                        where + ".composite", board);
    if (board.composite && !formatExists(board, "c5"))
        throw std::runtime_error(where +
                                 " 声明了 composite，formats 必须包含 c5");
    validateRegions(board, where + ".regions");
    if (board.EntryPolicy == BoardEntryPolicy::RequireReset &&
        !containsExecutableAddress(board, board.ResetAddress))
        throw std::runtime_error(where + ".reset " +
                                 formatHex(board.ResetAddress) +
                                 " 不在可执行 region 内");
    return board;
}
std::string renderBoardImageLayoutModule(const BoardProfile &board)
{
    std::ostringstream out;
    out << "export module npc.image.BoardImageLayout;\n\n";
    out << "import std;\n";
    out << "import npc.image.ImageLayout;\n\n";
    out << "export ImageLayout MakeBoardImageLayout()\n{\n";
    out << "    return {\n";
    out << "        .name = " << cppString(board.name) << ",\n";
    out << "        .mode = ImagePlatformMode::" << platformModeName(board.mode)
        << ",\n";
    out << "        .regions = {\n";
    for (const auto &region : board.regions) {
        out << "            {" << cppString(region.name) << ", "
            << formatHex(region.BaseAddress) << ", "
            << formatHex(region.RegionSize)
            << ", ImageRegionKind::" << regionKindName(region.kind)
            << ", true, true},\n";
    }
    out << "        },\n";
    out << "        .ResetAddress = " << formatHex(board.ResetAddress)
        << ",\n";
    out << "        .EntryPolicy = ImageEntryPolicy::"
        << EntryPolicyText(board.EntryPolicy) << ",\n";
    out << "        .CachePadding = " << board.CachePadding << ",\n";
    out << "        .formats = {";
    for (std::size_t index = 0; index < board.formats.size(); ++index) {
        if (index != 0)
            out << ", ";
        out << cppString(board.formats[index]);
    }
    out << "},\n";
    out << "        .RawPlacement = {ImageRawPlacement::Mode::"
        << rawModeName(board.RawPlacement.mode) << ", {";
    for (std::size_t index = 0; index < board.RawPlacement.regions.size();
         ++index) {
        if (index != 0)
            out << ", ";
        out << cppString(board.RawPlacement.regions[index]);
    }
    out << "}},\n";
    if (board.composite) {
        out << "        .composite = ImageCompositeSpec{"
            << board.composite->StubBytes << ", "
            << board.composite->SizeOffset << ", "
            << cppString(board.composite->StubRegion) << ", "
            << cppString(board.composite->PayloadRegion) << "},\n";
    } else {
        out << "        .composite = std::nullopt,\n";
    }
    out << "    };\n";
    out << "}\n";
    return out.str();
}
}
