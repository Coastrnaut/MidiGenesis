// File helpers shared by every mg_evidence command (MG-906): bytes in and out, sha256 as the Python pipeline computes
// it (raw bytes, or with CRLF turned into LF first), atomic writes and UTF-8 paths. Portable standard C++ only.
#pragma once

#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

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

// MG-4089, MG-5003: what a folder holds, for results that are hashed or recorded. A listing that ends with an error is
// never returned as if it were whole: EvidenceError, exit 3 `evidence.io.list`, naming the folder or entry below `root`.
struct ListedEntry {
    fs::path path;
    bool regular = false;  // a file, also behind a link
    bool folder = false;   // a folder, also behind a link; folders behind links are not entered
};
// Every entry below `root`, each folder before what is in it. An entry whose path below `root` ('/' separators) makes
// `leaveOut` true is left out with everything in it. No folder at `root`: nothing is listed.
std::vector<ListedEntry> listAll(const fs::path& root, const std::function<bool(const std::string& rel)>& leaveOut = {});
std::vector<ListedEntry> listFolder(const fs::path& folder);  // the folder's own entries only
// Tests only: a true answer ends the listing at this entry with an error, as a disk fault would. nullptr: off.
void setListFaultHook(bool (*hook)(const fs::path& entry));

std::string sha256(std::string_view data);           // lowercase hex
std::string crlfToLf(std::string_view data);
std::optional<std::string> fileSha256(const fs::path& p);
std::optional<std::string> fileSha256Lf(const fs::path& p);  // run_experiment.sha256_lf
// MG-5003: for a listed file: its bytes or hash, or EvidenceError, exit 3 `evidence.io.read`, naming `what`.
std::string bytesOrRefuse(const fs::path& p, const std::string& what);
std::string sha256OrRefuse(const fs::path& p, const std::string& what);

}  // namespace mgevidence
