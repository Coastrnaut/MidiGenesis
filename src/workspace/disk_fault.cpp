// Disk failure handling (MG-350). See include/midigenesis/workspace/disk_fault.h and
// specs/350-mg-350-disk-failure-handling/contracts/disk-fault.md.
#include "midigenesis/workspace/disk_fault.h"

#include <filesystem>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg::ws {

namespace fs = std::filesystem;

std::string_view diskFaultKindName(DiskFaultKind k) {
    switch (k) {
        case DiskFaultKind::DiskFull: return "disk_full";
        case DiskFaultKind::PermissionDenied: return "permission_denied";
        case DiskFaultKind::Locked: return "locked";
        case DiskFaultKind::Io: return "io";
        case DiskFaultKind::Corrupt: return "corrupt";
        case DiskFaultKind::Other: return "other";
    }
    return "other";
}

DiskFault classifyStoreFailure(const Error& e) {
    DiskFault f;
    f.code = e.code;
    const std::string& c = e.code;
    if (c == "ws.store.disk_full" || c == "ws.health.low_space") {
        f.kind = DiskFaultKind::DiskFull;
        f.message = "The disk is full, so the change could not be saved.";
        f.action = "Free space on the drive, then retry.";
    } else if (c == "ws.store.permission" || c == "ws.store.read_only" || c == "ws.service.read_only") {
        f.kind = DiskFaultKind::PermissionDenied;
        f.message = "The song file cannot be written (no permission or read-only).";
        f.action = "Check the folder's permissions or read-only setting, then retry.";
    } else if (c == "ws.store.busy") {
        f.kind = DiskFaultKind::Locked;
        f.message = "Another program is holding the song file.";
        f.action = "Close the other program or window using this song, then retry.";
    } else if (c == "ws.store.io") {
        f.kind = DiskFaultKind::Io;
        f.message = "The drive reported a read or write error.";
        f.action = "Check the drive; keep a recovery copy elsewhere.";
    } else if (c == "ws.store.corrupt" || c == "ws.health.corrupt") {
        f.kind = DiskFaultKind::Corrupt;
        f.message = "The song file is damaged.";
        f.action = "Keep a recovery copy and restore from a backup.";
    } else {
        f.kind = DiskFaultKind::Other;
        f.message = "The change could not be saved.";
        f.action = "Retry; keep a recovery copy if it keeps failing.";
    }
    return f;
}

namespace {
bool isSpace(char ch) { return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r'; }
bool isLetter(char ch) { return (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'); }
char lower(char ch) { return (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch; }
bool endsWithWord(std::string_view word, std::string_view suffix) {
    if (word.size() <= suffix.size()) return false;
    for (std::size_t i = 0; i < suffix.size(); ++i)
        if (lower(word[word.size() - suffix.size() + i]) != suffix[i]) return false;
    return true;
}
}  // namespace

bool containsRawPath(std::string_view text) {
    if (text.starts_with("~/")) return true;
    for (std::size_t i = 0; i + 2 < text.size(); ++i)
        if (isLetter(text[i]) && text[i + 1] == ':' && (text[i + 2] == '\\' || text[i + 2] == '/') &&
            (i == 0 || !isLetter(text[i - 1])))
            return true;  // a drive letter
    // Word by word: a word with two or more separators ("/home/<user>", "\\server\\share") or one separator with at
    // least two characters on each side ("song/workspace") is a path; "I/O" is not. Words naming a storage or
    // project file count too (trailing punctuation is ignored).
    std::size_t start = 0;
    while (start < text.size()) {
        while (start < text.size() && isSpace(text[start])) ++start;
        std::size_t end = start;
        while (end < text.size() && !isSpace(text[end])) ++end;
        std::string_view word = text.substr(start, end - start);
        while (!word.empty() && (word.back() == '.' || word.back() == ',' || word.back() == ';' || word.back() == ':' ||
                                 word.back() == ')' || word.back() == '"' || word.back() == '\''))
            word.remove_suffix(1);
        while (!word.empty() && (word.front() == '(' || word.front() == '"' || word.front() == '\''))
            word.remove_prefix(1);
        std::size_t separators = 0, first = 0;
        for (std::size_t k = 0; k < word.size(); ++k)
            if (word[k] == '/' || word[k] == '\\') {
                if (separators++ == 0) first = k;
            }
        if (separators >= 2) return true;
        if (separators == 1 && first >= 2 && word.size() - first - 1 >= 2) return true;
        for (std::string_view suffix : {std::string_view(".sqlite"), std::string_view(".mgproj"), std::string_view(".db"),
                                        std::string_view("-wal"), std::string_view("-shm")})
            if (endsWithWord(word, suffix)) return true;
        start = end;
    }
    return false;
}

std::string personFaultText(const Error& e) {
    if (!e.message.empty() && !containsRawPath(e.message)) return e.message;
    return classifyStoreFailure(e).message;
}

namespace {
std::string safeTitle(const std::string& t) {
    std::string out;
    for (char ch : t) {
        const bool ok = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == ' ' || ch == '_' || ch == '-';
        if (ok) out.push_back(ch);
        if (out.size() >= 60) break;
    }
    while (!out.empty() && (out.back() == ' ' || out.back() == '.')) out.pop_back();
    while (!out.empty() && out.front() == ' ') out.erase(out.begin());
    return out.empty() ? std::string("song") : out;
}

bool inside(const fs::path& child, const fs::path& parent) {
    std::error_code ec;
    const fs::path c = fs::weakly_canonical(child, ec);
    const fs::path p = fs::weakly_canonical(parent, ec);
    if (p.empty()) return false;
    auto ci = c.begin();
    for (auto pi = p.begin(); pi != p.end(); ++pi, ++ci) {
        if (pi->empty()) continue;
        if (ci == c.end() || *ci != *pi) return false;
    }
    return true;
}
}  // namespace

Result<std::string> writeRecoveryCopy(const std::string& folder, const Composition& music, UtcTime now, const std::string& workspaceFolder) {
    using R = Result<std::string>;
    const fs::path dir = pathFromUtf8(folder);
    std::error_code ec;
    if (folder.empty() || !fs::is_directory(dir, ec)) return R::fail("ws.recovery.folder", "the recovery folder does not exist");
    if (!workspaceFolder.empty() && inside(dir, pathFromUtf8(workspaceFolder)))
        return R::fail("ws.recovery.folder", "choose a folder outside the song's own folder for the recovery copy");
    std::string stamp;
    for (char ch : formatUtc(now).substr(0, 19))
        if (ch != '-' && ch != ':') stamp.push_back(ch);
    const std::string base = safeTitle(music.title) + "-recovery-" + stamp + "Z";
    for (int n = 1; n <= 99; ++n) {
        const std::string name = base + (n == 1 ? std::string() : "-" + std::to_string(n)) + ".mgproj";
        const fs::path p = dir / pathFromUtf8(name);
        if (fs::exists(p, ec)) continue;
        if (auto st = saveProject(pathToUtf8(p), music); !st.ok()) {
            const bool tooLarge = st.error().code == "project.too_large";  // MG-4922: another try would end the same way
            return R::fail("ws.recovery.write", "the recovery copy could not be written" + (tooLarge ? ": " + st.error().message : std::string()));
        }
        return pathToUtf8(p);
    }
    return R::fail("ws.recovery.write", "no free recovery file name in this folder");
}

std::string suggestRecoveryFolder(const std::string& documentsFolder, const std::string& workspaceFolder) {
    const fs::path docs = pathFromUtf8(documentsFolder);
    const fs::path suggested = docs / "MidiGenesis Recovery";
    if (!workspaceFolder.empty() && inside(suggested, pathFromUtf8(workspaceFolder))) return pathToUtf8(docs);
    return pathToUtf8(suggested);
}

}  // namespace mg::ws
