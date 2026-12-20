export module CSVEscape;
import std;
export namespace common
{
    // RFC4180: 只有含逗号/双引号/CR/LF 的字段才加引号，内部双引号翻倍。
    inline auto EscapeCSVCell(std::string_view cell) -> std::string
    {
        if (cell.find_first_of(",\"\r\n") == std::string_view::npos)
            return std::string{cell};
        std::string escaped{"\""};
        for (const char character : cell)
        {
            if (character == '"')
                escaped += "\"\"";
            else
                escaped += character;
        }
        escaped += '"';
        return escaped;
    }
    // 逗号分隔，行尾固定补 '\n'；BOM 由调用方写。
    template <typename Range>
    void WriteCSVRow(std::ostream &output, const Range &cells)
    {
        bool first{true};
        for (const auto &cell : cells)
        {
            if (!first)
                output.put(',');
            first = false;
            output << EscapeCSVCell(cell);
        }
        output.put('\n');
    }
}
