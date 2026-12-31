// File helpers shared by every mg_evidence command (MG-906): bytes in and out, sha256 as the Python pipeline computes
// it (raw bytes, or with CRLF turned into LF first), atomic writes and UTF-8 paths. Portable standard C++ only.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace mgevidence {

namespace fs = std::filesystem;

fs::path pathFromUtf8(std::string_view s);
std::string pathToUtf8(const fs::path& p);           // generic form, '/' separators
std::string relativeUtf8(const fs::path& p, const fs::path& base);  // generic relative path (or p when outside base)

std::optional<std::string> readBytes(const fs::path& p);
bool writeBytes(const fs::path& p, std::string_view data);
// Writes <dir>/.<name>.tmp, then renames it over the target (Python atomic_write without the fsync hook).
bool atomicWrite(const fs::path& p, std::string_view data);
fs::path atomicTemp(const fs::path& p);  // the hidden file <dir>/.<name>.tmp that atomicWrite goes through
// MG-950: evidence.py's test-only kill point hook (point()), inert until set. atomicWrite fires `atomic:<name>` after
// the temporary file is written and before the replace; run-all and the bundle writer fire their own labels.
void setKillPointHook(void (*hook)(const std::string& label));
void killPoint(const std::string& label);

std::string sha256(std::string_view data);           // lowercase hex
std::string crlfToLf(std::string_view data);
std::optional<std::string> fileSha256(const fs::path& p);
std::optional<std::string> fileSha256Lf(const fs::path& p);  // run_experiment.sha256_lf

}  // namespace mgevidence
