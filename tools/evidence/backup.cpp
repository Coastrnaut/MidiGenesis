// mg_evidence backup (MG-1807): a copy-only backup of a working folder into an existing local checkout of the owner's
// private repository. It only adds files: it never deletes, moves, renames, purges or overwrites anything at the
// destination (an existing different file is a listed conflict). It leaves out key and token files by name and type,
// files over the size limit (90 MB, lowerable), and folders of the sealed set (name contains "holdout"), key folders
// and .git folders, deciding on the folder's path before entering it, so an excluded folder is never opened. Every
// exclusion is listed with its reason. It runs no repository command: committing and pushing stays the owner's step.
// Offline. Contract: specs/1807-mg-1807-originality-screen-operator-persist/contracts/backup.md.
#include "cli.h"
#include "commands.h"
#include "files.h"

#include "midigenesis/core/json.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace mgevidence {
namespace {

namespace fs = std::filesystem;

constexpr const char* kSchema = "mg.evidence.backup/1";
constexpr std::uintmax_t kMiB = 1024ull * 1024ull;
constexpr int kMaxMb = 90;
constexpr const char* kOwnerStep =
    "Committing and pushing the private repository stays the owner's step; this backup ran no repository command.";

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool endsWith(const std::string& s, const std::string& tail) {
    return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// Folder rules (decided before the folder is entered): "" when the folder is kept.
std::string folderReason(const std::string& name) {
    const std::string n = lower(name);
    if (n.find("holdout") != std::string::npos) return "sealed";
    if (n == ".ssh" || n == ".gnupg" || n == "keys" || n == "secrets" || n == "credentials") return "key_path";
    if (n == ".git") return "vcs";
    return {};
}

// Key and token files by name and type (spec FR-003).
bool keyOrToken(const std::string& name) {
    const std::string n = lower(name);
    for (const char* ext : {".key", ".pem", ".pfx", ".p12", ".ppk", ".jks", ".keystore", ".kdbx", ".gpg", ".asc"})
        if (endsWith(n, ext)) return true;
    if (n == ".env" || n.rfind(".env.", 0) == 0) return true;
    for (const char* id : {"id_rsa", "id_dsa", "id_ecdsa", "id_ed25519"})
        if (n == id || n == std::string(id) + ".pub") return true;
    for (const char* word : {"token", "secret", "password", "credential", "apikey", "api_key", "api-key"})
        if (n.find(word) != std::string::npos) return true;
    return false;
}

bool isInside(const fs::path& inner, const fs::path& outer) {
    auto i = inner.begin();
    for (auto o = outer.begin(); o != outer.end(); ++o, ++i) {
        if (i == inner.end() || lower(pathToUtf8(*o)) != lower(pathToUtf8(*i))) return false;
    }
    return true;
}

fs::path normal(const fs::path& p) {
    std::error_code ec;
    fs::path a = fs::weakly_canonical(fs::absolute(p, ec), ec);
    if (ec) a = fs::absolute(p).lexically_normal();
    return a;
}

struct Walk {
    fs::path src, dst;
    std::uintmax_t maxBytes = kMaxMb * kMiB;
    bool dryRun = false;
    std::vector<std::string> copied, unchanged, conflicts, failures;
    mg::JsonArray excluded;  // filled in walk order, sorted at the end

    void exclude(const std::string& rel, const char* reason, std::uintmax_t bytes = 0, bool withBytes = false) {
        mg::JsonObject e{{"path", mg::Json(rel)}, {"reason", mg::Json(std::string(reason))}};
        if (withBytes) e["bytes"] = mg::Json(static_cast<std::int64_t>(bytes));
        excluded.emplace_back(std::move(e));
    }

    void copyFile(const fs::path& from, const fs::path& to, const std::string& rel) {
        std::error_code ec;
        if (fs::exists(to, ec) || fs::is_symlink(to, ec)) {
            const auto a = fileSha256(from), b = fs::is_regular_file(to, ec) ? fileSha256(to) : std::nullopt;
            if (a && b && *a == *b) unchanged.push_back(rel);
            else conflicts.push_back(rel);
            return;
        }
        if (dryRun) {
            copied.push_back(rel);
            return;
        }
        fs::create_directories(to.parent_path(), ec);
        fs::path tmp = to;
        tmp += ".mgbackup.tmp";
        if (fs::exists(tmp, ec)) {  // never replace something that is not ours to remove
            failures.push_back(rel + " (temporary name already taken)");
            return;
        }
        fs::copy_file(from, tmp, fs::copy_options::none, ec);
        if (!ec) {
            // fs::rename would replace a file created here since the check above; a hard link and a copy without
            // overwrite both fail when the name exists. The copy is for destinations without hard links.
            fs::create_hard_link(tmp, to, ec);
            if (ec && ec != std::errc::file_exists) fs::copy_file(tmp, to, fs::copy_options::none, ec);
            if (!ec) {
                std::error_code ignored;
                fs::remove(tmp, ignored);
            }
        }
        if (ec) {
            std::error_code ignored;
            fs::remove(tmp, ignored);  // only the backup's own temporary file
            failures.push_back(rel + " (" + ec.message() + ")");
            return;
        }
        copied.push_back(rel);
    }

    void folder(const fs::path& dir, const std::string& relDir) {
        std::error_code ec;
        std::vector<fs::directory_entry> entries;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) entries.push_back(*it);
        if (ec) {
            failures.push_back((relDir.empty() ? std::string(".") : relDir) + " (cannot list: " + ec.message() + ")");
            return;
        }
        std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) { return a.path() < b.path(); });
        for (const auto& e : entries) {
            const std::string name = pathToUtf8(e.path().filename());
            const std::string rel = relDir.empty() ? name : relDir + "/" + name;
            std::error_code se;
            const auto status = e.symlink_status(se);
            if (fs::is_directory(status)) {
                if (const std::string why = folderReason(name); !why.empty()) {
                    exclude(rel + "/", why.c_str());  // decided by path; never entered
                    continue;
                }
                folder(e.path(), rel);
                continue;
            }
            if (!fs::is_regular_file(status)) {
                exclude(rel, "not_regular");
                continue;
            }
            if (keyOrToken(name)) {
                exclude(rel, "key_or_token");
                continue;
            }
            const std::uintmax_t size = e.file_size(se);
            if (se || size > maxBytes) {
                exclude(rel, "over_size_limit", se ? 0 : size, true);
                continue;
            }
            copyFile(e.path(), dst / pathFromUtf8(rel), rel);
        }
    }
};

[[noreturn]] void refuse(const std::string& code, const std::string& m) { throw EvidenceError(kExitRefused, code, m); }
[[noreturn]] void usage(const std::string& m) { throw EvidenceError(kExitUsage, "evidence.usage.argument", m); }

Outcome run(const Args& a) {
    const auto from = a.value("from"), to = a.value("to");
    if (!from || !to) usage("give --from SOURCE and --to DESTINATION");
    Walk w;
    w.dryRun = a.flag("dry-run");
    if (const auto mb = a.value("max-mb")) {
        int v = 0;
        try {
            std::size_t used = 0;
            v = std::stoi(*mb, &used);
            if (used != mb->size()) v = 0;
        } catch (...) {
            v = 0;
        }
        if (v < 1 || v > kMaxMb) usage("--max-mb must be a whole number from 1 to 90 (the limit can only be lowered)");
        w.maxBytes = static_cast<std::uintmax_t>(v) * kMiB;
    }
    std::error_code ec;
    w.src = normal(pathFromUtf8(*from));
    w.dst = normal(pathFromUtf8(*to));
    for (const auto& part : w.src)  // a source inside the sealed set or a key folder is never read
        if (const std::string why = folderReason(pathToUtf8(part)); why == "sealed" || why == "key_path")
            refuse("evidence.backup.sealed_source", "the source path is inside a " + why + " folder: nothing is read");
    if (!fs::is_directory(w.src, ec)) refuse("evidence.backup.no_source", "the source is not an existing folder");
    if (!fs::is_directory(w.dst, ec))
        refuse("evidence.backup.no_destination", "the destination must be an existing folder (a checkout of the private repository)");
    if (isInside(w.dst, w.src) || isInside(w.src, w.dst))
        refuse("evidence.backup.same_or_nested", "the source and destination must be separate folders, neither inside the other");
    w.folder(w.src, "");

    std::sort(w.copied.begin(), w.copied.end());
    std::sort(w.conflicts.begin(), w.conflicts.end());
    std::sort(w.excluded.begin(), w.excluded.end(),
              [](const mg::Json& x, const mg::Json& y) { return x["path"].asString() < y["path"].asString(); });
    mg::JsonArray copied, conflicts;
    for (const auto& c : w.copied) copied.emplace_back(c);
    for (const auto& c : w.conflicts) conflicts.emplace_back(c);
    mg::Json r = mg::JsonObject{
        {"schema", mg::Json(std::string(kSchema))},
        {"from", mg::Json(*from)},
        {"to", mg::Json(*to)},
        {"dry_run", mg::Json(w.dryRun)},
        {"max_bytes", mg::Json(static_cast<std::int64_t>(w.maxBytes))},
        {"counts", mg::JsonObject{{"copied", mg::Json(static_cast<std::int64_t>(w.copied.size()))},
                                  {"unchanged", mg::Json(static_cast<std::int64_t>(w.unchanged.size()))},
                                  {"conflicts", mg::Json(static_cast<std::int64_t>(w.conflicts.size()))},
                                  {"excluded", mg::Json(static_cast<std::int64_t>(w.excluded.size()))}}},
        {"copied", mg::Json(std::move(copied))},
        {"conflicts", mg::Json(std::move(conflicts))},
        {"excluded", mg::Json(w.excluded)},
        {"owner_step", mg::Json(std::string(kOwnerStep))}};
    std::string text;
    for (const auto& c : w.copied) text += (w.dryRun ? "would copy " : "copied ") + c + "\n";
    for (const auto& c : w.conflicts) text += "conflict (left unchanged) " + c + "\n";
    for (const auto& e : w.excluded) {
        text += "excluded " + e["path"].asString() + " reason=" + e["reason"].asString();
        if (e.contains("bytes")) text += " bytes=" + std::to_string(e["bytes"].asInt());
        text += "\n";
    }
    text += "backup: copied=" + std::to_string(w.copied.size()) + " unchanged=" + std::to_string(w.unchanged.size()) +
            " conflicts=" + std::to_string(w.conflicts.size()) + " excluded=" + std::to_string(w.excluded.size()) +
            (w.dryRun ? " (dry run: nothing written)" : "") + "\n" + kOwnerStep + "\n";
    if (!w.failures.empty()) {
        // The error lists what was done: earlier files of this run stay copied.
        std::string m = std::to_string(w.failures.size()) + " not copied:";
        for (const auto& f : w.failures) m += " " + f + ";";
        m += " " + std::to_string(w.copied.size()) + " copied before the end of the run:";
        for (const auto& c : w.copied) m += " " + c + ";";
        m += " " + std::to_string(w.unchanged.size()) + " unchanged, " + std::to_string(w.conflicts.size()) + " conflicts, " +
             std::to_string(w.excluded.size()) + " excluded; no existing destination file was changed";
        throw EvidenceError(kExitIo, "evidence.backup.copy_failed", m);
    }
    Outcome o = Outcome::ok(std::move(r));
    o.text = std::move(text);
    return o;
}

}  // namespace

Command backupCommand() {
    Command c;
    c.name = "backup";
    c.summary = "copy-only backup into a private checkout: never deletes or overwrites; keys, tokens, files over 90 MB, "
                "sealed and key folders left out and listed (MG-1807; offline; commit and push stay the owner's)";
    c.schema = kSchema;
    c.usage = "--from SOURCE --to DESTINATION [--max-mb N] [--dry-run] [--json]";
    c.valueOptions = {"from", "to", "max-mb"};
    c.flagOptions = {"dry-run"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
