#pragma once

// Low-level file helpers used by the rest of the storage layer.
//
// All paths are UTF-8 text (std::string). On Windows they are converted to
// wide characters before use, so folders with Urdu or accented names work.
//
// writeFileAtomically() never leaves a half-written file behind:
//   1. the new contents go into "<file>.tmp"
//   2. the current file is renamed to "<file>.bak"
//   3. "<file>.tmp" is renamed to "<file>"
// If any step fails, the original file is put back and nothing is lost.

#include <filesystem>
#include <string>

namespace FileIO {

// UTF-8 text <-> std::filesystem::path
std::filesystem::path toPath(const std::string& utf8Path);
std::string toUtf8(const std::filesystem::path& path);

bool fileExists(const std::string& path);

// The folder that contains the file ("C:/Data/sales.csv" -> "C:/Data")
std::string parentFolder(const std::string& path);

// Creates the folder (and any missing parent folders) if needed
bool ensureFolder(const std::string& folder, std::string& error);

// Reads the whole file into 'contents' (bytes as they are, no conversion)
bool readWholeFile(const std::string& path, std::string& contents, std::string& error);

// See the explanation at the top of this file.
// keepBackup = true leaves the previous version as "<file>.bak".
bool writeFileAtomically(const std::string& path, const std::string& contents,
                         bool keepBackup, std::string& error);

// Copies a file (overwriting 'to' if it exists)
bool copyFile(const std::string& from, const std::string& to, std::string& error);

} // namespace FileIO
