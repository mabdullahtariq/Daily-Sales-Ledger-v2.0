#pragma once

// Program settings, stored in a small text file:
//   Windows: %APPDATA%\DailySalesLedger\settings.ini
//   Linux:   ~/.config/DailySalesLedger/settings.ini
//
// The file holds one "key=value" per line, for example:
//   dataFile=C:\Users\Ali\Documents\DailySalesLedger\sales.csv
//
// Both the console app and the desktop app read the same file, so they
// always work on the same sales.csv.
//
// For tests (and the screenshot tool) the settings folder can be moved by
// setting the environment variable DSL_CONFIG_DIR.

#include <map>
#include <string>

class AppSettings {
public:
    // Uses the standard settings location (see above)
    AppSettings();
    // Uses a specific settings file (handy for tests)
    explicit AppSettings(std::string settingsFilePath);

    // Reads the settings file. Returns false if it does not exist yet,
    // which means this is the first time the program runs.
    bool load();
    bool save(std::string& error) const;

    bool existsOnDisk() const;
    const std::string& settingsFilePath() const { return m_path; }

    // The sales data file: the saved choice, or the default location
    std::string dataFilePath() const;
    void setDataFilePath(const std::string& path);

    // True once the user has finished the first-launch welcome step
    bool firstRunCompleted() const;
    void setFirstRunCompleted(bool done);

    std::string value(const std::string& key, const std::string& fallback = "") const;
    void setValue(const std::string& key, const std::string& value);

    // ---- standard locations ----
    // The user's Documents folder (follows OneDrive redirection on Windows)
    static std::string documentsFolder();
    // Documents\DailySalesLedger\sales.csv
    static std::string defaultDataFilePath();
    // %APPDATA%\DailySalesLedger\settings.ini (or DSL_CONFIG_DIR\settings.ini)
    static std::string defaultSettingsFilePath();

private:
    std::string m_path;
    std::map<std::string, std::string> m_values;
};
