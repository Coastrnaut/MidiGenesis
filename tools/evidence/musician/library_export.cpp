// MG-1511: `mg_evidence library-export` (specs/1511-mg-1511-experiment-runner-mg-evidence-musician-measure-part-3).
// Classes every factory song folder (completed, refused, interrupted, ambiguous, with a reason), copies the completed
// songs' last recorded MIDI into a new batch folder with batch.json (counts and sha256), checks the copies and only then
// renames the folder to its final name (committed). Reads the song folders only; offline.
#include "../commands.h"
#include "song_folder.h"

#include <chrono>
#include <ctime>
#include <map>

namespace mgevidence {

namespace {

using mg::Json;
using musician::SongScan;

constexpr const char* kSchema = "mg.evidence.library_batch/1";

struct Verdict {
    std::string cls, reason;
};

// Spec FR-002, first match wins.
Verdict classify(const SongScan& s) {
    if (s.unreadable()) return {"ambiguous", "record_unreadable"};
    const std::string st = s.check.state;
    const bool midiMismatch = !s.midiPath.empty() && s.mismatchOn(s.midiPath);
    if (s.brokenChain()) return {"ambiguous", "record_broken"};
    if (!s.check.problems.empty() && !midiMismatch) return {"ambiguous", "record_broken"};
    if (st == "held") return {"refused", "held"};
    if (s.lastOutcome == "refused" && !s.sendOpen) return {"refused", "provider_refused"};
    if (st == "uncertain") return {"ambiguous", "uncertain_send"};
    if (st == "planned") return {"interrupted", "not_sent"};
    if (st == "failed") return {"interrupted", "failed_" + (s.lastOutcome.empty() ? std::string("failed") : s.lastOutcome)};
    if (st == "replied" || st == "delivered") {
        if (s.midiPath.empty()) return {"interrupted", "no_midi"};
        if (midiMismatch) return {"ambiguous", "midi_changed"};
        return {"completed", st};
    }
    return {"ambiguous", "record_broken"};
}

bool goodBatchName(const std::string& n) {
    if (n.empty() || n.size() > 100 || n[0] == '.') return false;
    for (char c : n)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.')) return false;
    return true;
}

std::string utcStamp() {
    const std::time_t t = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y%m%dT%H%M%SZ", &tm);
    return buf;
}

Outcome run(const Args& a) {
    const auto songs = musician::songFolders(a);
    const auto outArg = a.value("out");
    if (!outArg || outArg->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", "give --out LIB");
    const std::string name = a.value("batch").value_or("batch-" + utcStamp());
    if (!goodBatchName(name))
        throw EvidenceError(kExitUsage, "evidence.usage.argument", "a batch name holds letters, digits, '-', '_' and '.' only");
    const fs::path lib = pathFromUtf8(*outArg), final = lib / pathFromUtf8(name), partial = lib / pathFromUtf8("." + name + ".partial");
    std::error_code ec;
    if (fs::exists(final, ec)) throw EvidenceError(kExitRefused, "evidence.library.batch_exists", pathToUtf8(final) + " exists; nothing was changed");

    Json rows = Json::array();
    std::map<std::string, std::int64_t> counts{{"completed", 0}, {"refused", 0}, {"interrupted", 0}, {"ambiguous", 0}};
    struct Copy {
        fs::path from;
        std::string file, sha;
    };
    std::vector<Copy> copies;
    for (const auto& dir : songs) {
        const SongScan s = musician::scanSong(dir);
        const Verdict v = classify(s);
        ++counts[v.cls];
        Json row = Json::object();
        row["song"] = s.name;
        row["class"] = v.cls;
        row["reason"] = v.reason;
        if (v.cls == "completed") {
            const std::string file = s.name + ".mid";
            row["file"] = file;
            row["sha256"] = s.midiSha;
            row["bytes"] = static_cast<std::int64_t>(fs::file_size(dir / pathFromUtf8(s.midiPath), ec));
            copies.push_back({dir / pathFromUtf8(s.midiPath), file, s.midiSha});
        }
        rows.push(row);
    }
    Json report = Json::object();
    report["schema"] = kSchema;
    report["batch"] = name;
    Json c = Json::object();
    std::int64_t total = 0;
    for (const auto& [k, n] : counts) {
        c[k] = n;
        total += n;
    }
    c["total"] = total;
    report["counts"] = c;
    report["songs"] = rows;

    auto fail = [&](int exit, const std::string& code, const std::string& msg) {
        std::error_code e2;
        fs::remove_all(partial, e2);
        throw EvidenceError(exit, code, msg);
    };
    fs::remove_all(partial, ec);
    fs::create_directories(partial, ec);
    if (ec) fail(kExitIo, "evidence.io.write", "cannot create " + pathToUtf8(partial));
    for (const auto& cp : copies) {
        const auto bytes = readBytes(cp.from);
        if (!bytes) fail(kExitIo, "evidence.io.read", "cannot read " + pathToUtf8(cp.from));
        if (!writeBytes(partial / pathFromUtf8(cp.file), *bytes)) fail(kExitIo, "evidence.io.write", "cannot write " + cp.file);
    }
    if (!writeBytes(partial / "batch.json", report.dump(2) + "\n")) fail(kExitIo, "evidence.io.write", "cannot write batch.json");
    for (const auto& cp : copies)
        if (fileSha256(partial / pathFromUtf8(cp.file)).value_or("") != cp.sha)
            fail(kExitValidation, "evidence.library.copy_mismatch", cp.file + ": the copy's sha256 differs from the record");
    if (fs::exists(final, ec)) fail(kExitRefused, "evidence.library.batch_exists", pathToUtf8(final) + " appeared meanwhile");
    fs::rename(partial, final, ec);
    if (ec) fail(kExitIo, "evidence.io.write", "cannot rename the batch into place: " + ec.message());

    Outcome o = Outcome::ok(report);
    o.text = "library-export: " + name + " completed " + std::to_string(counts["completed"]) + " refused " +
             std::to_string(counts["refused"]) + " interrupted " + std::to_string(counts["interrupted"]) + " ambiguous " +
             std::to_string(counts["ambiguous"]) + " total " + std::to_string(total) + "\n";
    return o;
}

}  // namespace

Command libraryExportCommand() {
    Command c;
    c.name = "library-export";
    c.summary = "export a factory batch's completed songs into a new library batch with per-class counts and hashes (MG-1511)";
    c.schema = kSchema;
    c.usage = "(--song DIR)... | --songs PARENT --out LIB [--batch NAME] [--json]";
    c.valueOptions = {"songs", "out", "batch"};
    c.listOptions = {"song"};
    c.run = run;
    return c;
}

}  // namespace mgevidence
