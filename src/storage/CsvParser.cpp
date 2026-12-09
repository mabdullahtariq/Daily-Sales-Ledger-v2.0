#include "storage/CsvParser.h"

namespace Csv {

const char* const kUtf8Bom = "\xEF\xBB\xBF";

namespace {

// Looks at the first line and picks the separator that appears most often
// outside quotes: comma (normal), semicolon (some Excel regions) or tab.
char detectDelimiter(const std::string& text)
{
    int commas = 0, semicolons = 0, tabs = 0;
    bool inQuotes = false;
    for (char c : text) {
        if (c == '"') inQuotes = !inQuotes;
        else if (!inQuotes && (c == '\n' || c == '\r')) break;
        else if (!inQuotes && c == ',') ++commas;
        else if (!inQuotes && c == ';') ++semicolons;
        else if (!inQuotes && c == '\t') ++tabs;
    }
    if (semicolons > commas && semicolons >= tabs) return ';';
    if (tabs > commas && tabs > semicolons) return '\t';
    return ',';
}

void appendUtf8(std::string& out, unsigned int codePoint)
{
    if (codePoint < 0x80) {
        out += static_cast<char>(codePoint);
    } else if (codePoint < 0x800) {
        out += static_cast<char>(0xC0 | (codePoint >> 6));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else {
        out += static_cast<char>(0xE0 | (codePoint >> 12));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
}

} // namespace

CsvDocument parse(std::string text)
{
    // Remove the UTF-8 BOM if present
    if (text.compare(0, 3, kUtf8Bom) == 0) {
        text.erase(0, 3);
    } else if (!isValidUtf8(text)) {
        text = windows1252ToUtf8(text);    // an old-style Excel file
    }

    CsvDocument document;
    document.delimiter = detectDelimiter(text);

    CsvRecord record;
    std::string field;
    bool inQuotes = false;
    bool recordHasContent = false;   // false for an empty line
    int line = 1;
    record.lineNumber = 1;

    auto finishField = [&]() {
        record.fields.push_back(field);
        field.clear();
    };
    auto finishRecord = [&]() {
        finishField();
        if (recordHasContent) document.records.push_back(record);
        record = CsvRecord();
        recordHasContent = false;
    };

    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];

        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < text.size() && text[i + 1] == '"') {   // "" means one quote
                    field += '"';
                    ++i;
                } else {
                    inQuotes = false;                          // closing quote
                }
            } else {
                if (c == '\n') ++line;                         // a line break inside quotes
                field += c;
            }
            continue;
        }

        if (c == '"') {
            inQuotes = true;
            recordHasContent = true;
        } else if (c == document.delimiter) {
            finishField();
            recordHasContent = true;
        } else if (c == '\r' || c == '\n') {
            if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;   // \r\n
            finishRecord();
            ++line;
            record.lineNumber = line;
        } else {
            field += c;
            recordHasContent = true;
        }
    }
    finishRecord();   // the last line may not end with a line break
    return document;
}

std::string escapeField(const std::string& value)
{
    const bool needsQuotes = value.find_first_of(",;\"\r\n") != std::string::npos
                             || (!value.empty() && (value.front() == ' ' || value.back() == ' '));
    if (!needsQuotes) return value;

    std::string quoted = "\"";
    for (char c : value) {
        if (c == '"') quoted += "\"\"";
        else quoted += c;
    }
    quoted += '"';
    return quoted;
}

std::string joinFields(const std::vector<std::string>& values)
{
    std::string line;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) line += ',';
        line += escapeField(values[i]);
    }
    return line;
}

bool isValidUtf8(const std::string& text)
{
    std::size_t i = 0;
    while (i < text.size()) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        int extraBytes = 0;
        if (c < 0x80) extraBytes = 0;
        else if ((c & 0xE0) == 0xC0 && c >= 0xC2) extraBytes = 1;
        else if ((c & 0xF0) == 0xE0) extraBytes = 2;
        else if ((c & 0xF8) == 0xF0 && c <= 0xF4) extraBytes = 3;
        else return false;

        // Every following byte of the same character must look like 10xxxxxx
        for (int k = 1; k <= extraBytes; ++k) {
            const std::size_t next = i + static_cast<std::size_t>(k);
            if (next >= text.size()) return false;                    // character cut off
            if ((static_cast<unsigned char>(text[next]) & 0xC0) != 0x80) return false;
        }
        i += static_cast<std::size_t>(extraBytes) + 1;
    }
    return true;
}

std::string windows1252ToUtf8(const std::string& text)
{
    // Bytes 0x80-0x9F mean special characters in Windows-1252 (euro sign,
    // curly quotes...). All other bytes have the same number in Unicode.
    static const unsigned int specials[32] = {
        0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
        0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F,
        0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178};

    std::string out;
    out.reserve(text.size() + text.size() / 8);
    for (char ch : text) {
        const unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 0x80 && c <= 0x9F) appendUtf8(out, specials[c - 0x80]);
        else appendUtf8(out, c);
    }
    return out;
}

} // namespace Csv
