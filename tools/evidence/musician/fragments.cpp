// MG-1516: `mg_evidence fragments mark|cleanup` (specs/1516-mg-1516-experiment-runner-mg-evidence-musician-present-part-3).
// Fragments are the files directly in WORKSPACE/fragments/. The reuse list (fragments/reuse.json) names the ones the
// musician keeps; a cleanup deletes only the others that the song record does not name, then states the freed bytes and
// the space available on the workspace's disk. Every input is read before anything is deleted; offline.
#include "../commands.h"
#include "song_folder.h"

#include <algorithm>
#include <cstdio>
#include <set>

namespace mgevidence {

namespace {

using mg::Json;

constexpr const char* kReuseSchema = "mg.evidence.reuse/1";

fs::path workspaceOf(const Args& a) {
    const std::string w = a.value("workspace").value_or("");
    if (w.empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "give --workspace DIR");
    return pathFromUtf8(w);
}

// The reuse list; a missing file is an empty list (FR-004a).
std::set<std::string> readReuse(const fs::path& frag) {
    std::error_code ec;
    const fs::path file = frag / "reuse.json";
    if (!fs::exists(file, ec)) return {};
    const auto bytes = readBytes(file);
    auto j = bytes ? Json::parse(*bytes) : mg::Result<Json>::fail("io", "unreadable");
    if (!j.ok() || j.value()["schema"].asString() != kReuseSchema || !j.value()["keep"].isArray())
        throw EvidenceError(kExitValidation, "evidence.fragments.reuse_unreadable", pathToUtf8(file) + " is not a " + kReuseSchema + " list");
    std::set<std::string> keep;
    for (const auto& k : j.value()["keep"].asArray()) {
        if (!k.isString()) throw EvidenceError(kExitValidation, "evidence.fragments.reuse_unreadable", pathToUtf8(file) + " holds a name that is not text");
        keep.insert(k.asString());
    }
    return keep;
}

void writeReuse(const fs::path& frag, const std::set<std::string>& keep) {
    Json list = Json::array();
    for (const auto& k : keep) list.push(k);
    Json doc = Json::object();
    doc["schema"] = kReuseSchema;
    doc["keep"] = list;
    if (!atomicWrite(frag / "reuse.json", doc.dump(2) + "\n")) throw EvidenceError(kExitIo, "evidence.io.write", "cannot write the reuse list");
}

Outcome mark(const Args& a) {
    const fs::path frag = workspaceOf(a) / "fragments";
    const std::string name = a.value("name").value_or("");
    if (name.empty() || name.find_first_of("/\\") != std::string::npos || name == "." || name == ".." || name == "reuse.json")
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "--name is one fragment file name (no folder, not reuse.json)");
    std::set<std::string> keep = readReuse(frag);
    std::error_code ec;
    if (a.flag("unmark")) {
        keep.erase(name);
    } else {
        if (!fs::is_regular_file(frag / pathFromUtf8(name), ec))
            throw EvidenceError(kExitValidation, "evidence.fragments.not_found", name + " is not a file in " + pathToUtf8(frag));
        keep.insert(name);
    }
    writeReuse(frag, keep);
    Json result = Json::object();
    result["schema"] = kReuseSchema;
    Json list = Json::array();
    for (const auto& k : keep) list.push(k);
    result["keep"] = list;
    Outcome o = Outcome::ok(result);
    o.text = std::string("fragments: ") + (a.flag("unmark") ? "unmarked " : "marked ") + name + "; " + std::to_string(keep.size()) + " kept for reuse\n";
    return o;
}

std::string mib(std::uintmax_t b) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.1f", static_cast<double>(b) / 1048576.0);
    return buf;
}

Json names(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(s);
    return a;
}

Outcome cleanup(const Args& a) {
    const fs::path ws = workspaceOf(a), frag = ws / "fragments";
    const bool dry = a.flag("dry-run");
    std::error_code ec;
    if (!fs::is_directory(ws, ec)) throw EvidenceError(kExitIo, "evidence.io.read", pathToUtf8(ws) + " is not a folder");
    const std::set<std::string> keep = readReuse(frag);
    std::set<std::string> recorded;
    if (fs::exists(ws / mg::factory::kRecordFile, ec)) {
        const auto s = musician::scanSong(ws);
        if (s.unreadable() || s.logUntrusted())
            throw EvidenceError(kExitValidation, "evidence.fragments.record_unreadable", "the song record cannot be read: " + s.firstProblem());
        for (const auto& p : s.recordedFiles)
            if (p.rfind("fragments/", 0) == 0 && p.find('/', 10) == std::string::npos) recorded.insert(p.substr(10));
    }
    std::vector<std::string> keptReuse, keptRecorded, skipped, missing;
    std::vector<std::pair<std::string, std::uintmax_t>> remove;
    std::set<std::string> present;
    if (fs::is_directory(frag, ec)) {
        std::vector<fs::directory_entry> entries;
        for (const auto& e : fs::directory_iterator(frag, ec)) entries.push_back(e);
        std::sort(entries.begin(), entries.end(), [](const auto& x, const auto& y) { return x.path().filename() < y.path().filename(); });
        for (const auto& e : entries) {
            const std::string n = pathToUtf8(e.path().filename());
            if (n == "reuse.json") continue;
            if (!e.is_regular_file(ec) || e.is_symlink(ec)) {
                skipped.push_back(n);
                continue;
            }
            present.insert(n);
            if (keep.count(n)) keptReuse.push_back(n);
            else if (recorded.count(n)) keptRecorded.push_back(n);
            else remove.emplace_back(n, e.file_size(ec));
        }
    }
    for (const auto& k : keep)
        if (!present.count(k)) missing.push_back(k);
    Json removed = Json::array();
    std::uintmax_t freed = 0;
    for (const auto& [n, bytes] : remove) {
        if (!dry && !fs::remove(frag / pathFromUtf8(n), ec))
            throw EvidenceError(kExitIo, "evidence.io.delete", "cannot delete " + n + " (" + std::to_string(removed.size()) + " removed before it)");
        Json r = Json::object();
        r["name"] = n;
        r["bytes"] = static_cast<std::int64_t>(bytes);
        removed.push(r);
        freed += bytes;
    }
    const auto space = fs::space(ws, ec);
    if (ec) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the space available on the disk of " + pathToUtf8(ws));
    Json result = Json::object();
    result["schema"] = "mg.evidence.fragments_cleanup/1";
    result["removed"] = removed;
    result["freed_bytes"] = static_cast<std::int64_t>(freed);
    result["kept_reuse"] = names(keptReuse);
    result["kept_recorded"] = names(keptRecorded);
    result["skipped"] = names(skipped);
    result["missing_marked"] = names(missing);
    result["dry_run"] = dry;
    result["available_bytes"] = static_cast<std::int64_t>(space.available);
    Outcome o = Outcome::ok(result);
    o.text = std::string("fragments cleanup") + (dry ? " (dry run)" : "") + ": " + std::to_string(remove.size()) + " removed, " +
             std::to_string(keptReuse.size()) + " kept for reuse, " + std::to_string(keptRecorded.size()) + " kept as recorded\n" +
             "cleanup: freed " + std::to_string(freed) + " bytes (" + mib(freed) + " MiB); available " + std::to_string(space.available) +
             " bytes (" + mib(space.available) + " MiB)\n";
    return o;
}

}  // namespace

std::vector<Command> fragmentsCommands() {
    Command m;
    m.name = "fragments mark";
    m.summary = "mark (or --unmark) a workspace fragment for reuse so cleanups keep it (MG-1516)";
    m.schema = kReuseSchema;
    m.usage = "--workspace DIR --name FILE [--unmark] [--json]";
    m.valueOptions = {"workspace", "name"};
    m.flagOptions = {"unmark"};
    m.run = mark;
    Command c;
    c.name = "fragments cleanup";
    c.summary = "delete unmarked, unrecorded fragments and state the space available (MG-1516)";
    c.schema = "mg.evidence.fragments_cleanup/1";
    c.usage = "--workspace DIR [--dry-run] [--json]";
    c.valueOptions = {"workspace"};
    c.flagOptions = {"dry-run"};
    c.run = cleanup;
    return {m, c};
}

}  // namespace mgevidence
