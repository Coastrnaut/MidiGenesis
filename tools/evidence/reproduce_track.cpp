// See reproduce_track.h. MG-954 Part 2 (T016): artifact rows, value classes, causes and labels of
// docs/lab/paper/v2/reproduction-rules.md over a finished reproduce report and its two run folders (the committed
// results and <out>/pipeline). A pure function of those files; portable standard C++, no Qt, no network.
#include "reproduce_track.h"

#include "canonjson.h"
#include "cli.h"
#include "coverage.h"
#include "equiv_classes.h"
#include "proc.h"
#include "reproduce.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <regex>
#include <set>

namespace mgevidence {

namespace {

using mg::Json;

const char* const kPassLabels[] = {"reproduced", "reproduced_within_tolerance"};
const char* const kLabels[] = {"reproduced", "reproduced_within_tolerance", "failed", "not_reproduced"};

struct Mismatch {
    std::string where, path, artifact, valueClass, cause, note;
    Json committed, rebuilt;
    double tolerance = 0;
    Json delta;  // null unless both values are numbers
};

struct EntryRecord {
    std::vector<Mismatch> mismatches;
    Json findings = Json::array();      // Track B: SMF writer differences (reported only)
    Json outOfScope = Json::array();    // Track B: audio.* values (not compared)
};

// The path's segments without bracket tags: "a.b[3].c" -> a, b, c
std::vector<std::string> segments(const std::string& path) {
    std::vector<std::string> out;
    std::string cur;
    int depth = 0;
    for (char c : path) {
        if (c == '[') ++depth;
        else if (c == ']') --depth;
        else if (depth == 0 && c == '.') {
            out.push_back(cur);
            cur.clear();
        } else if (depth == 0) cur.push_back(c);
    }
    out.push_back(cur);
    return out;
}

// research D1-D2: the last object key on the field path
std::string lastKey(const std::string& path) {
    const auto s = segments(path);
    for (auto it = s.rbegin(); it != s.rend(); ++it)
        if (!it->empty()) return *it;
    return "";
}

bool endsWith(const std::string& s, const std::string& t) {
    return s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0;
}

std::string fileOf(const std::string& where) {
    const auto slash = where.find('/');
    if (where.rfind("E-", 0) == 0 && slash != std::string::npos) return where.substr(slash + 1);
    return "rendered";
}

// The entry a difference belongs to: E-NN/<file> -> ENN; a rendered line names its entry (`| E-NN |`, `| ENN |`,
// `r6:num E-NN/`), else the pseudo-entry `rendered` (spec Clarifications).
std::string entryOf(const std::string& where, const Json& committed, const Json& rebuilt) {
    if (where.rfind("E-", 0) == 0) return "E" + where.substr(2, where.find('/') - 2);
    static const std::regex row(R"(\| E-?([0-9]+) \||r6:num E-([0-9]+)/)");
    for (const Json* v : {&committed, &rebuilt}) {
        if (!v->isString()) continue;
        std::smatch m;
        const std::string s = v->asString();
        if (std::regex_search(s, m, row)) return "E" + (m[1].matched ? m[1].str() : m[2].str());
    }
    return "rendered";
}

bool audioPath(const std::string& path) {
    for (const auto& s : segments(path))
        if (s == "audio" || s.rfind("audio_", 0) == 0) return true;
    return false;
}

std::string artifactOf(const std::string& file, const std::string& path, const Json& a, const Json& b) {
    const std::string key = lastKey(path);
    if (key == "notes_sha256" || key == "identity_sha256") return "notes";
    if (file == "raw.json") return "raw";
    if (file.rfind("songs/", 0) == 0) return "smf";
    if (file == "manifest.json") {
        const std::string first = segments(path).front();
        if (first == "inputs" || endsWith(first, "_sha256")) return "manifest_input";
    }
    if (file != "rendered" && a.isNumber() && b.isNumber() && (!a.isInt() || !b.isInt())) return "result_number";
    return "result_category";
}

std::string fmtTol(double t) {
    if (t == 0) return "0";
    return pyFloatRepr(t);
}

class Builder {
public:
    Builder(std::string track, std::vector<equivclass::CauseEntry> causes)
        : track_(std::move(track)), causes_(std::move(causes)) {}

    void add(const std::string& where, const std::string& path, const Json& a, const Json& b) {
        const std::string id = entryOf(where, a, b);
        EntryRecord& rec = entry(id);
        const std::string file = fileOf(where);
        if (track_ == "B" && audioPath(path)) {
            rec.outOfScope.push(Json(where + " " + path));
            return;
        }
        Mismatch m;
        m.where = where;
        m.path = path;
        m.committed = a;
        m.rebuilt = b;
        m.artifact = artifactOf(file, path, a, b);
        const bool floats = a.isNumber() && b.isNumber() && (!a.isInt() || !b.isInt());
        if (m.artifact == "smf") m.valueClass = "bytes";
        else if (file == "rendered") m.valueClass = "text";
        else if (floats) m.valueClass = equivclass::valueClassName(lastKey(path), a.asDouble(), b.asDouble());
        else if (a.isInt() && b.isInt()) m.valueClass = "integer";
        else m.valueClass = "categorical";
        if (a.isNumber() && b.isNumber()) m.delta = Json(std::fabs(a.asDouble() - b.asDouble()));
        // Track A and C: identical required (tolerance 0 for every class); Track B: section 2
        if (track_ == "B" && floats) m.tolerance = equivclass::tolerance(lastKey(path), a.asDouble(), b.asDouble());
        if (m.artifact == "smf" && track_ == "B") {  // reported only: a writer difference is a finding
            Json f = Json::object();
            f["where"] = Json(where);
            f["path"] = Json(path);
            f["committed"] = a;
            f["rebuilt"] = b;
            rec.findings.push(f);
            return;
        }
        const auto cf = std::find_if(causes_.begin(), causes_.end(),
                                     [&](const equivclass::CauseEntry& c) { return c.file == where && c.path == path; });
        if (floats && m.tolerance > 0 && m.delta.asDouble() <= m.tolerance) {
            m.cause = "float_order";
            m.note = "class " + m.valueClass + ", tolerance " + fmtTol(m.tolerance);
        } else if (cf != causes_.end()) {
            m.cause = cf->cause;
            m.note = cf->note;
        } else if (m.artifact == "manifest_input") {
            m.cause = "input_drift";
            m.note = "invalid run: re-run once on the frozen inputs";
        } else {
            m.cause = "unexplained";
        }
        rec.mismatches.push_back(std::move(m));
    }

    EntryRecord& entry(const std::string& id) {
        if (!entries_.count(id)) order_.push_back(id);
        return entries_[id];
    }

    Json entriesJson(Json& counts) const {
        Json out = Json::array();
        std::map<std::string, std::int64_t> n;
        for (const char* l : kLabels) n[l] = 0;
        for (const auto& id : order_) {
            const EntryRecord& rec = entries_.at(id);
            std::set<std::string> causes;
            Json mismatches = Json::array();
            std::vector<std::string> callNotes, floatNotes;
            for (const auto& m : rec.mismatches) {
                causes.insert(m.cause);
                if (m.cause == "library_unspecified") callNotes.push_back(m.note);
                if (m.cause == "float_order" && std::find(floatNotes.begin(), floatNotes.end(), m.note) == floatNotes.end())
                    floatNotes.push_back(m.note);
                Json o = Json::object();
                o["where"] = Json(m.where);
                o["path"] = Json(m.path);
                o["artifact"] = Json(m.artifact);
                o["value_class"] = Json(m.valueClass);
                o["tolerance"] = Json(m.tolerance);
                o["delta"] = m.delta;
                o["committed"] = m.committed;
                o["rebuilt"] = m.rebuilt;
                o["cause"] = Json(m.cause);
                o["note"] = Json(m.note);
                mismatches.push(o);
            }
            // reproduction-rules.md section 3: any unexplained fails; library_unspecified is never a pass
            std::string label;
            Json notes = Json::array();
            if (causes.count("unexplained")) {
                label = "failed";
            } else if (causes.count("library_unspecified")) {
                label = "not_reproduced";
                std::string calls;
                for (const auto& c : callNotes) calls += (calls.empty() ? "" : "; ") + c;
                notes.push(Json("not reproduced (library_unspecified): " + calls));
            } else if (causes.count("input_drift")) {
                label = "failed";
                notes.push(Json("invalid run: re-run once on the frozen inputs"));
            } else if (causes.count("toolchain_version")) {
                label = "failed";
                notes.push(Json("toolchain_version: Track A used a toolchain the evidence-build record does not name"));
            } else if (causes.count("float_order")) {
                label = "reproduced_within_tolerance";
                for (const auto& f : floatNotes) notes.push(Json("float_order within tolerance: " + f));
            } else {
                label = "reproduced";
            }
            if (!rec.outOfScope.asArray().empty()) notes.push(Json("audio values out of scope under Track B"));
            ++n[label];
            Json c = Json::array();
            for (const auto& x : causes) c.push(Json(x));
            Json e = Json::object();
            e["id"] = Json(id);
            e["label"] = Json(label);
            e["causes"] = c;
            e["notes"] = notes;
            e["mismatches"] = mismatches;
            e["findings"] = rec.findings;
            e["out_of_scope"] = rec.outOfScope;
            out.push(e);
        }
        counts = Json::object();
        for (const auto& [k, v] : n) counts[k] = Json(v);
        return out;
    }

private:
    std::string track_;
    std::vector<equivclass::CauseEntry> causes_;
    std::vector<std::string> order_;
    std::map<std::string, EntryRecord> entries_;
};

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

std::optional<Json> loadJson(const fs::path& p) {
    const auto b = readBytes(p);
    return b ? parseJson(*b) : std::nullopt;
}

std::vector<std::string> csvFields(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"' && i + 1 < line.size() && line[i + 1] == '"') {
                cur.push_back('"');
                ++i;
            } else if (c == '"') {
                quoted = false;
            } else {
                cur.push_back(c);
            }
        } else if (c == '"') {
            quoted = true;
        } else if (c == ',') {
            out.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    out.push_back(cur);
    return out;
}

// songs/index.csv: song (first column) -> sha256 column; nullopt when the file has no sha256 column
std::optional<std::map<std::string, std::string>> songHashes(const std::string& bytes) {
    const std::string t = crlfToLf(bytes);
    std::vector<std::string> lines;
    std::size_t b = 0;
    while (b < t.size()) {
        const std::size_t nl = t.find('\n', b);
        lines.push_back(t.substr(b, nl == std::string::npos ? std::string::npos : nl - b));
        if (nl == std::string::npos) break;
        b = nl + 1;
    }
    if (lines.empty()) return std::nullopt;
    const auto head = csvFields(lines[0]);
    const auto col = std::find(head.begin(), head.end(), "sha256");
    if (col == head.end()) return std::nullopt;
    const std::size_t k = static_cast<std::size_t>(col - head.begin());
    std::map<std::string, std::string> out;
    for (std::size_t i = 1; i < lines.size(); ++i) {
        if (lines[i].empty()) continue;
        const auto f = csvFields(lines[i]);
        out[f[0]] = k < f.size() ? f[k] : std::string();
    }
    return out;
}

void compareSongs(Builder& b, const std::string& where, const fs::path& oldDir, const fs::path& newDir) {
    const auto ba = readBytes(oldDir / "songs" / "index.csv"), bb = readBytes(newDir / "songs" / "index.csv");
    if (!ba && !bb) return;
    if (!ba || !bb) {
        b.add(where, "", Json(ba ? "present" : "<absent>"), Json(bb ? "present" : "<absent>"));
        return;
    }
    const auto ha = songHashes(*ba), hb = songHashes(*bb);
    if (!ha || !hb) {
        if (*ba != *bb) b.add(where, "", Json(sha256(*ba)), Json(sha256(*bb)));
        return;
    }
    std::set<std::string> names;
    for (const auto& kv : *ha) names.insert(kv.first);
    for (const auto& kv : *hb) names.insert(kv.first);
    for (const auto& name : names) {
        const auto ia = ha->find(name), ib = hb->find(name);
        const Json a(ia == ha->end() ? std::string("<absent>") : ia->second);
        const Json c(ib == hb->end() ? std::string("<absent>") : ib->second);
        if (!(a == c)) b.add(where, "[" + name + "].sha256", a, c);
    }
}

}  // namespace

void checkReproductionRules(const fs::path& root, const fs::path& rulesFile) {
    const std::string pin = std::string(kReproductionRulesCommit) + ":" + kReproductionRules;
    const auto fail = [&](const std::string& m) {
        return EvidenceError(kExitValidation, "evidence.validation.rules_pin", "reproduction rules pin " + pin + ": " + m);
    };
    std::string bytes;
    if (!rulesFile.empty()) {
        const auto b = readBytes(rulesFile);
        if (!b) throw fail("cannot read --rules-file " + pathToUtf8(rulesFile));
        bytes = *b;
    } else {
        const ProcResult r = runGit(root, {"show", pin});
        if (r.rc != 0) throw fail("the commit is not in this repository; give its bytes with --rules-file FILE");
        bytes = r.out;
    }
    const std::string actual = sha256(bytes);
    if (actual != kReproductionRulesSha256)
        throw fail("sha256 " + actual + ", want " + kReproductionRulesSha256);
}

mg::Json reproduceTrack(const fs::path& root, const fs::path& out, const mg::Json& report, const std::string& reportText,
                        const std::string& track, const fs::path& causesFile) {
    const auto causes = equivclass::readCausesFile(causesFile);
    for (const auto& c : causes) {
        const std::string at = pathToUtf8(causesFile.filename()) + ": " + c.file + " " + c.path;
        if (c.cause == "toolchain_version" && track != "A")
            throw EvidenceError(kExitValidation, "evidence.validation.causes",
                                at + ": cause toolchain_version applies only under Track A");
        if (c.cause == "library_unspecified" && c.note.find_first_not_of(" \t\r\n") == std::string::npos)
            throw EvidenceError(kExitValidation, "evidence.validation.causes",
                                at + ": cause library_unspecified needs the call named in its note");
    }
    Json doc = Json::object();
    doc["schema"] = Json(kReproduceTrackSchema);
    doc["track"] = Json(track);
    Json rules = Json::object();
    rules["path"] = Json(kReproductionRules);
    rules["commit"] = Json(kReproductionRulesCommit);
    rules["sha256"] = Json(kReproductionRulesSha256);  // checkReproductionRules ran before the entries
    doc["rules"] = rules;
    doc["report_sha256"] = Json(sha256(reportText));
    doc["report_outcome"] = report["outcome"];
    Builder b(track, causes);
    if (report["outcome"].asString() != "wrong_build") {
        // MG-3811: an entry the re-run skipped gets no label; it is listed apart below
        const std::set<std::string> skipped = coverage::skippedIds(report);
        std::vector<std::string> ids;
        for (const auto& id : reproduceEntryOrder(root))
            if (!skipped.count(id)) ids.push_back(id);
        // every compared entry is listed, in the experiments file's order
        for (const auto& id : ids) {
            const std::string folder = "E-" + id.substr(1);
            const fs::path oldDir = root / pathFromUtf8(kReproduceResults) / folder, newDir = out / "pipeline" / folder;
            if (isFile(oldDir / "result.json") || isFile(newDir / "result.json")) b.entry(id);
        }
        if (report["differences"].isArray())
            for (const auto& d : report["differences"].asArray())
                b.add(d["where"].asString(), d["path"].asString(), d["committed"], d["rebuilt"]);
        // track-only comparisons: raw.json and the stored SMF files (never written into the report)
        for (const auto& id : ids) {
            const std::string folder = "E-" + id.substr(1);
            const fs::path oldDir = root / pathFromUtf8(kReproduceResults) / folder, newDir = out / "pipeline" / folder;
            const auto ra = loadJson(oldDir / "raw.json"), rb = loadJson(newDir / "raw.json");
            if (ra && rb) {
                for (const auto& d : reproduceJsonDiffs(folder + "/raw.json", *ra, *rb).asArray())
                    b.add(d["where"].asString(), d["path"].asString(), d["committed"], d["rebuilt"]);
            } else if (ra || rb) {
                b.add(folder + "/raw.json", "", Json(ra ? "present" : "<absent>"), Json(rb ? "present" : "<absent>"));
            }
            compareSongs(b, folder + "/songs/index.csv", oldDir, newDir);
        }
    }
    Json counts;
    doc["entries"] = b.entriesJson(counts);
    doc["counts"] = counts;
    if (coverage::has(report)) doc["skipped"] = report["coverage"]["skipped_entries"];
    return doc;
}

bool reproduceTrackPasses(const mg::Json& trackDoc) {
    if (trackDoc["report_outcome"].asString() == "wrong_build") return false;
    for (const auto& e : trackDoc["entries"].asArray()) {
        const std::string l = e["label"].asString();
        if (std::find(std::begin(kPassLabels), std::end(kPassLabels), l) == std::end(kPassLabels)) return false;
    }
    return true;
}

}  // namespace mgevidence
