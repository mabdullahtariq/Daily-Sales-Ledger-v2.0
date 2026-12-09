#include "core/StringUtils.h"

namespace {
bool isSpaceChar(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}
} // namespace

std::string trim(const std::string& text)
{
    std::size_t start = 0;
    std::size_t end = text.size();
    while (start < end && isSpaceChar(text[start])) ++start;
    while (end > start && isSpaceChar(text[end - 1])) --end;
    return text.substr(start, end - start);
}

std::string toLowerAscii(std::string text)
{
    for (char& c : text) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return text;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle)
{
    return toLowerAscii(haystack).find(toLowerAscii(needle)) != std::string::npos;
}

bool isAllDigits(const std::string& text)
{
    if (text.empty()) return false;
    for (char c : text) {
        if (c < '0' || c > '9') return false;
    }
    return true;
}
