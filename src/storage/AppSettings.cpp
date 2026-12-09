#include "storage/AppSettings.h"

#include <cstdlib>

#include "core/StringUtils.h"
#include "storage/FileIO.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX      // stop windows.h from defining min() and max() macros
#endif
#include <windows.h>
#include <shlobj.h>   // SHGetKnownFolderPath: asks Windows where Documents really is
#endif

namespace {

std::string environmentVariable(const char* name)
{
#ifdef _WIN32
    // _wgetenv returns the value in Unicode, so non-English user names work
    std::wstring wideName;
    for (const char* p = name; *p; ++p) wideName += static_cast<wchar_t>(*p);
    const wchar_t* value = _wgetenv(wideName.c_str());
    return value ? FileIO::toUtf8(std::filesystem::path(value)) : std::string();
#else
    const char* value = std::getenv(name);
    return value ? std::string(value) : std::string();
#endif
}

#ifdef _WIN32
std::string knownFolder(REFKNOWNFOLDERID folderId)
{
    PWSTR widePath = nullptr;
    std::string result;
    if (SUCCEEDED(SHGetKnownFolderPath(folderId, 0, nullptr, &widePath))) {
        result = FileIO::toUtf8(std::filesystem::path(widePath));
    }
    CoTaskMemFree(widePath);
    return result;
}
#endif

std::string joinPath(const std::string& folder, const std::string& name)
{
    return FileIO::toUtf8(FileIO::toPath(folder) / FileIO::toPath(name));
}

} // namespace

AppSettings::AppSettings() : m_path(defaultSettingsFilePath()) {}

AppSettings::AppSettings(std::string settingsFilePath) : m_path(std::move(settingsFilePath)) {}

bool AppSettings::load()
{
    m_values.clear();
    std::string text, error;
    if (!FileIO::readWholeFile(m_path, text, error)) return false;

    // Split into lines; each line is key=value
    std::string line;
    text += '\n';
    for (char c : text) {
        if (c != '\n') {
            line += c;
            continue;
        }
        const std::size_t equals = line.find('=');
        if (equals != std::string::npos && !line.empty() && line[0] != '#') {
            m_values[trim(line.substr(0, equals))] = trim(line.substr(equals + 1));
        }
        line.clear();
    }
    return true;
}

bool AppSettings::save(std::string& error) const
{
    std::string text = "# Daily Sales Ledger settings\n";
    for (const auto& entry : m_values) text += entry.first + "=" + entry.second + "\n";
    return FileIO::writeFileAtomically(m_path, text, false, error);
}

bool AppSettings::existsOnDisk() const
{
    return FileIO::fileExists(m_path);
}

std::string AppSettings::dataFilePath() const
{
    const std::string saved = value("dataFile");
    return saved.empty() ? defaultDataFilePath() : saved;
}

void AppSettings::setDataFilePath(const std::string& path)
{
    setValue("dataFile", path);
}

bool AppSettings::firstRunCompleted() const
{
    return value("firstRunCompleted") == "1";
}

void AppSettings::setFirstRunCompleted(bool done)
{
    setValue("firstRunCompleted", done ? "1" : "0");
}

std::string AppSettings::value(const std::string& key, const std::string& fallback) const
{
    auto found = m_values.find(key);
    return found == m_values.end() ? fallback : found->second;
}

void AppSettings::setValue(const std::string& key, const std::string& value)
{
    m_values[key] = value;
}

std::string AppSettings::documentsFolder()
{
#ifdef _WIN32
    std::string folder = knownFolder(FOLDERID_Documents);
    if (folder.empty()) folder = joinPath(environmentVariable("USERPROFILE"), "Documents");
    return folder;
#else
    const std::string home = environmentVariable("HOME");
    return joinPath(home.empty() ? "." : home, "Documents");
#endif
}

std::string AppSettings::defaultDataFilePath()
{
    return joinPath(joinPath(documentsFolder(), "DailySalesLedger"), "sales.csv");
}

std::string AppSettings::defaultSettingsFilePath()
{
    const std::string overrideFolder = environmentVariable("DSL_CONFIG_DIR");
    if (!overrideFolder.empty()) return joinPath(overrideFolder, "settings.ini");

#ifdef _WIN32
    std::string base = knownFolder(FOLDERID_RoamingAppData);
    if (base.empty()) base = environmentVariable("APPDATA");
#else
    std::string base = environmentVariable("XDG_CONFIG_HOME");
    if (base.empty()) base = joinPath(environmentVariable("HOME"), ".config");
#endif
    return joinPath(joinPath(base, "DailySalesLedger"), "settings.ini");
}
