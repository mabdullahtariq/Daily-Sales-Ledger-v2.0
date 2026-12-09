#pragma once

// Tiny test helpers shared by all test programs (no framework needed).
//   CHECK(condition)          counts a failure if the condition is false
//   CHECK_EQ(actual, expected) also prints both values when they differ
//   TempFolder                a fresh folder that is deleted afterwards
// Each test program returns 0 only if every check passed (CTest uses that).

#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

inline int g_checks = 0;
inline int g_failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        ++g_checks;                                                             \
        if (!(condition)) {                                                     \
            ++g_failures;                                                       \
            std::cout << "  FAILED " << __FILE__ << ":" << __LINE__ << ": " #condition "\n"; \
        }                                                                       \
    } while (0)

#define CHECK_EQ(actual, expected)                                              \
    do {                                                                        \
        ++g_checks;                                                             \
        const auto a_ = (actual);                                               \
        const auto e_ = (expected);                                             \
        if (!(a_ == e_)) {                                                      \
            ++g_failures;                                                       \
            std::cout << "  FAILED " << __FILE__ << ":" << __LINE__ << ": " #actual \
                      << " was " << a_ << ", expected " << e_ << "\n";          \
        }                                                                       \
    } while (0)

inline int finishTests()
{
    std::cout << "\n" << (g_checks - g_failures) << " of " << g_checks << " checks passed.\n";
    if (g_failures == 0) {
        std::cout << "ALL TESTS PASSED\n";
        return 0;
    }
    std::cout << g_failures << " CHECK(S) FAILED\n";
    return 1;
}

// A new empty folder in the system temp folder, removed when the test ends
class TempFolder {
public:
    TempFolder()
    {
        std::random_device rd;
        m_path = std::filesystem::temp_directory_path() / ("dsl_test_" + std::to_string(rd()) + std::to_string(rd()));
        std::filesystem::create_directories(m_path);
    }
    ~TempFolder()
    {
        std::error_code ec;
        std::filesystem::permissions(m_path, std::filesystem::perms::owner_all, std::filesystem::perm_options::add, ec);
        std::filesystem::remove_all(m_path, ec);
    }
    std::string file(const std::string& name) const { return (m_path / name).u8string(); }
    std::string path() const { return m_path.u8string(); }

private:
    std::filesystem::path m_path;
};

inline void writeText(const std::string& path, const std::string& text)
{
    std::ofstream out(std::filesystem::u8path(path), std::ios::binary);
    out << text;
}

inline std::string readText(const std::string& path)
{
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
