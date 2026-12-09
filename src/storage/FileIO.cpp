#include "storage/FileIO.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <system_error>

namespace fs = std::filesystem;

namespace {

// Opens a file with a UTF-8 path. On Windows, fopen() would read the path
// in the old "ANSI" code page, so the wide-character version is used.
std::FILE* openFile(const std::string& path, bool forWriting)
{
#ifdef _WIN32
    return _wfopen(FileIO::toPath(path).c_str(), forWriting ? L"wb" : L"rb");
#else
    return std::fopen(path.c_str(), forWriting ? "wb" : "rb");
#endif
}

std::string systemReason()
{
    return std::strerror(errno);
}

// Explains the most common reason a file cannot be replaced
const char* kLockedHint =
    " If the file is open in another program (for example Microsoft Excel), close it and try again.";

} // namespace

namespace FileIO {

fs::path toPath(const std::string& utf8Path)
{
    // u8path tells the library that the text is UTF-8 (important on Windows)
    return fs::u8path(utf8Path);
}

std::string toUtf8(const fs::path& path)
{
    return path.u8string();
}

bool fileExists(const std::string& path)
{
    std::error_code ec;
    return fs::is_regular_file(toPath(path), ec);
}

std::string parentFolder(const std::string& path)
{
    return toUtf8(toPath(path).parent_path());
}

bool ensureFolder(const std::string& folder, std::string& error)
{
    if (folder.empty()) return true;               // a file name only: current folder
    std::error_code ec;
    if (fs::is_directory(toPath(folder), ec)) return true;
    fs::create_directories(toPath(folder), ec);
    if (ec) {
        error = "Could not create the folder '" + folder + "': " + ec.message() + ".";
        return false;
    }
    return true;
}

bool readWholeFile(const std::string& path, std::string& contents, std::string& error)
{
    std::error_code ec;
    if (fs::is_directory(toPath(path), ec)) {
        error = "'" + path + "' is a folder, not a file.";
        return false;
    }

    std::FILE* file = openFile(path, false);
    if (!file) {
        error = "Could not open '" + path + "': " + systemReason() + ".";
        return false;
    }

    contents.clear();
    char buffer[65536];
    std::size_t bytesRead = 0;
    while ((bytesRead = std::fread(buffer, 1, sizeof(buffer), file)) > 0) {
        contents.append(buffer, bytesRead);
    }
    const bool failed = std::ferror(file) != 0;
    std::fclose(file);
    if (failed) {
        error = "Could not read '" + path + "'." + kLockedHint;
        return false;
    }
    return true;
}

bool writeFileAtomically(const std::string& path, const std::string& contents,
                         bool keepBackup, std::string& error)
{
    if (!ensureFolder(parentFolder(path), error)) return false;

    std::error_code ec;
    if (fs::is_directory(toPath(path), ec)) {
        error = "'" + path + "' is a folder, not a file.";
        return false;
    }

    const std::string tempPath = path + ".tmp";
    const std::string backupPath = path + ".bak";

    // Step 1: write everything into the temporary file
    std::FILE* file = openFile(tempPath, true);
    if (!file) {
        error = "Could not write to the folder '" + parentFolder(path) + "': " + systemReason()
                + ". Check that the folder exists and that you are allowed to save there.";
        return false;
    }
    const bool written = std::fwrite(contents.data(), 1, contents.size(), file) == contents.size();
    const bool flushed = std::fflush(file) == 0;
    const bool closed = std::fclose(file) == 0;
    if (!written || !flushed || !closed) {
        fs::remove(toPath(tempPath), ec);
        error = "Could not write '" + path + "' (the disk may be full).";
        return false;
    }

    // Step 2: move the current version out of the way (it becomes the backup)
    const bool hadOriginal = fileExists(path);
    if (hadOriginal) {
        fs::remove(toPath(backupPath), ec);         // an old backup may be in the way
        fs::rename(toPath(path), toPath(backupPath), ec);
        if (ec) {
            fs::remove(toPath(tempPath), ec);
            error = "Could not replace '" + path + "'." + kLockedHint;
            return false;
        }
    }

    // Step 3: the temporary file becomes the real file
    fs::rename(toPath(tempPath), toPath(path), ec);
    if (ec) {
        std::error_code ignored;
        if (hadOriginal) fs::rename(toPath(backupPath), toPath(path), ignored);   // put it back
        fs::remove(toPath(tempPath), ignored);
        error = "Could not save '" + path + "': " + ec.message() + "." + kLockedHint;
        return false;
    }

    if (hadOriginal && !keepBackup) fs::remove(toPath(backupPath), ec);
    return true;
}

bool copyFile(const std::string& from, const std::string& to, std::string& error)
{
    if (!ensureFolder(parentFolder(to), error)) return false;
    std::error_code ec;
    fs::copy_file(toPath(from), toPath(to), fs::copy_options::overwrite_existing, ec);
    if (ec) {
        error = "Could not copy '" + from + "' to '" + to + "': " + ec.message() + ".";
        return false;
    }
    return true;
}

} // namespace FileIO
