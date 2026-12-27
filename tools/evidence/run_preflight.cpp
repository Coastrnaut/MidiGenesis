// See run_preflight.h. The checks run in the order of the header list; the first failure ends the preflight.
#include "run_preflight.h"

#include "build_record.h"
#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "journal.h"
#include "proc.h"
#include "pyvalue.h"
#include "secret.h"
#include "spend_stream.h"

#include "midigenesis/ai/budget_journal.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <random>
#include <set>

namespace mgevidence {

namespace {

constexpr const char* kCellSchema = "mg.evidence.lane_cell/1";        // lane_switch.cpp's cell file
constexpr const char* kSwitchMarker = "backend-switched.txt";         // lane_switch.cpp's announced switch
const char* const kSealedFolders[] = {"holdout", "r6-holdout", "MidiGenesis-holdout-backup"};  // hash_commands.cpp
const char* const kPaidKinds[] = {"rerun400", "jan1"};
const char* const kKinds[] = {"rerun400", "jan1", "reproduction"};

std::string strip(const std::string& s) {
    const char* ws = " \t\n\r\f\v";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

bool oneOf(const std::string& s, std::initializer_list<const char*> list) {
    for (const char* x : list)
        if (s == x) return true;
    return false;
}

template <std::size_t N>
bool inList(const std::string& s, const char* const (&list)[N]) {
    for (const char* x : list)
        if (s == x) return true;
    return false;
}

struct Ctx {
    mg::Json steps = mg::Json::array();
    bool legacy = false;
    std::vector<std::string> notes;  // stable lines the caller prints (never silent): revision_unbound
    void add(const std::string& name, const std::string& status, const std::string& detail) {
        mg::Json s = mg::Json::object();
        s["step"] = mg::Json(name);
        s["status"] = mg::Json(status);
        s["detail"] = mg::Json(detail);
        steps.push(s);
    }
    void pass(const std::string& name, const std::string& detail) {
        if (!legacy) add(name, "pass", detail);
    }
    RunRefusal fail(const std::string& name, const std::string& code, const std::string& detail) {
        add(name, "fail", detail);
        return {code, code + ": " + detail};
    }
};

// A relative repository path that names a sealed folder in any component (compared ignoring case), or climbs out.
std::optional<std::string> pathProblem(const std::string& rel) {
    if (rel.empty()) return "empty path";
    const fs::path p = pathFromUtf8(rel);
    if (p.is_absolute() || p.has_root_name() || p.has_root_directory()) return "not a repository-relative path";
    for (const auto& part : p) {
        const std::string n = lowerAscii(pathToUtf8(part));
        if (n == "..") return "climbs out of the repository";
        for (const char* s : kSealedFolders)
            if (n == lowerAscii(s)) return "sealed";
    }
    return std::nullopt;
}

// A path the run reads (--profile, --cell, --previous-cell, --run-dir, --spend-journal) that lies in a sealed folder,
// as given or after junctions and symbolic links are resolved: the sealed folder name, else nullopt.
std::optional<std::string> sealedPath(const fs::path& given) {
    std::error_code ec;
    std::vector<fs::path> forms = {fs::absolute(given, ec).lexically_normal()};
    const fs::path real = fs::weakly_canonical(given, ec);
    if (!ec) forms.push_back(real);
    for (const auto& f : forms)
        for (const auto& part : f) {
            const std::string n = lowerAscii(pathToUtf8(part));
            for (const char* sname : kSealedFolders)
                if (n == lowerAscii(sname)) return pathToUtf8(f);
        }
    return std::nullopt;
}

// Every string value in a JSON document (for the credential scan).
void stringsOf(const mg::Json& v, std::vector<std::string>& out) {
    if (v.isString()) out.push_back(v.asString());
    else if (v.isArray())
        for (const auto& x : v.asArray()) stringsOf(x, out);
    else if (v.isObject())
        for (const auto& [k, x] : v.asObject()) stringsOf(x, out);
}

std::optional<std::string> gitOut(const fs::path& root, const std::vector<std::string>& args) {
    const ProcResult r = runGit(root, args);
    if (r.rc != 0) return std::nullopt;
    return strip(r.out);
}

// The evidence-build record the run is checked against (runPreflight's choice): the clean-room record's, else the root's.
std::optional<mg::Json> evidenceRecord(const fs::path& root, const PreflightOptions& b) {
    if (b.cleanroomRecord) {
        const auto cr = readJson(*b.cleanroomRecord);
        if (cr && cr->isObject() && (*cr)["evidence_build"].isObject()) return (*cr)["evidence_build"];
        return std::nullopt;
    }
    if (b.evidenceRecord) return readJson(*b.evidenceRecord);  // MG-1743: a future freeze's record outside the root
    return readJson(root / pathFromUtf8(kEvidenceBuildFile));
}

// --- intended revision -------------------------------------------------------------------------------------------
std::optional<RunRefusal> bindRevision(Ctx& c, const fs::path& root, const mg::Json& record,
                                       const std::optional<std::string>& revision) {
    const mg::Json& sc = record["source_commit"];
    const std::string src = sc.isString() ? sc.asString() : std::string();
    std::string target;
    if (!c.legacy) {
        if (!revision || revision->empty())
            return c.fail("intended_revision", "revision_missing",
                          "a registered run names its intended revision (--revision or the profile's revision)");
        const auto resolved = gitOut(root, {"rev-parse", "--verify", "--quiet", *revision + "^{commit}"});
        if (!resolved || resolved->empty())
            return c.fail("intended_revision", "revision_unknown", *revision + " is not a commit of the driving tree");
        if (src.empty()) return c.fail("intended_revision", "stale_build", "the evidence-build record names no source_commit");
        if (src != *resolved)
            return c.fail("intended_revision", "stale_build",
                          "the evidence-build record and its binaries were built at " + src + ", not at the intended revision " +
                              *resolved + " (an old record never serves another revision)");
        target = *resolved;
    } else {
        // the MG-769 form: bound only when the record's commit is in HEAD's history (planted roots hold none; an object
        // merely present, e.g. through an alternate object store, is not history). The explicit form above binds always.
        // A record whose commit is not in HEAD's history (a sibling branch, an unknown commit) stays unbound, and the
        // run says so with the stable line "revision_unbound: ..." (lead decision 2026-12-14, option 1, reversible).
        if (src.empty() || runGit(root, {"merge-base", "--is-ancestor", src, "HEAD"}).rc != 0) {
            c.notes.push_back("revision_unbound: the evidence-build record's commit " + (src.empty() ? std::string("(none)") : src) +
                              " is not HEAD or in HEAD's history; the form without --revision or --profile leaves it unbound "
                              "(name --revision or --profile to bind it)");
            return std::nullopt;
        }
        target = src;
    }
    const auto head = gitOut(root, {"rev-parse", "HEAD"});
    // the form without --revision or --profile never refuses on revision grounds (lead decision 2026-12-14, reversible:
    // MG-769's own record is an ancestor of main with many build inputs changed since); a stale ancestor is named by the
    // stable line "revision_stale: ...". All revision strictness lives in the --revision/--profile form.
    auto stale = [&](const std::string& why) -> std::optional<RunRefusal> {
        c.notes.push_back("revision_stale: the evidence-build record's commit " + target + " is in HEAD's history, but " + why +
                          "; the form without --revision or --profile does not refuse (name --revision or --profile to bind it)");
        return std::nullopt;
    };
    if (!head || head->empty()) {
        if (c.legacy) return stale("HEAD of the driving tree is unreadable");
        return c.fail("intended_revision", "changed_input", "HEAD of the driving tree is unreadable");
    }
    if (*head != target) {
        if (runGit(root, {"merge-base", "--is-ancestor", target, *head}).rc != 0)
            return c.fail("intended_revision", "changed_input",
                          "HEAD " + *head + " is not the intended revision " + target + " or a descendant of it");
        const ProcResult d = runGit(root, {"diff", "--name-only", "--no-renames", target, *head});
        if (d.rc != 0) {
            if (c.legacy) return stale("git diff " + target + " HEAD failed");
            return c.fail("intended_revision", "changed_input", "git diff " + target + " HEAD failed");
        }
        std::vector<std::string> changed;
        std::string cur;
        for (char ch : d.out + "\n") {
            if (ch == '\n') {
                const std::string line = strip(cur);
                cur.clear();
                if (!line.empty() && buildInput(line)) changed.push_back(line);
            } else {
                cur.push_back(ch);
            }
        }
        if (!changed.empty()) {
            if (c.legacy)
                return stale(std::to_string(changed.size()) + " build input(s) changed since " + target + " (first: " +
                             changed.front() + ", HEAD " + *head + ")");
            return c.fail("intended_revision", "changed_input",
                          "build input " + changed.front() + " changed between the intended revision " + target + " and HEAD");
        }
    }
    c.pass("intended_revision", target + (*head == target ? " (HEAD)" : " (HEAD " + *head + ", no build input changed)"));
    return std::nullopt;
}

// --- spend journal -------------------------------------------------------------------------------------------------
struct Spend {
    int uncertain = 0;
    std::int64_t used = 0, cap = 0;  // settled + held + reserved, the journal's global cap (micro-USD)
};

// The journal is replayed from a copy in a fresh temporary folder, so the lane's file and its lock are never touched.
std::optional<Spend> readSpend(const fs::path& journal) {
    std::error_code ec;
    if (!fs::is_regular_file(journal, ec)) return std::nullopt;
    std::random_device rd;
    const fs::path tmp = fs::temp_directory_path(ec) / ("mg-run-preflight-" + std::to_string(rd()) + std::to_string(rd()));
    if (ec || !fs::create_directories(tmp, ec)) return std::nullopt;
    std::optional<Spend> out;
    const fs::path copy = tmp / "journal.jsonl";
    if (fs::copy_file(journal, copy, ec) && !ec) {
        mg::ai::JournalOptions jo;
        jo.lockWait = std::chrono::milliseconds(2000);
        auto j = mg::ai::BudgetJournal::open(copy, jo);
        if (j.ok()) {
            auto r = j.value().readOut();
            if (r.ok()) {
                Spend s;
                s.uncertain = r.value().uncertain;
                const auto& g = r.value().global;
                s.used = g.settled + g.held + g.reserved;
                s.cap = g.cap;
                out = s;
            }
        }
    }
    fs::remove_all(tmp, ec);
    return out;
}

// --- profile --------------------------------------------------------------------------------------------------------
std::optional<RunRefusal> checkHashed(Ctx& c, const fs::path& root, const std::string& step, const std::string& rel,
                                      const mg::Json& want) {
    if (const auto why = pathProblem(rel)) {
        if (*why == "sealed")
            return c.fail(step, "sealed_boundary", rel + " lies in a sealed folder; a run never reads or hashes it");
        return c.fail(step, "profile_invalid", rel + ": " + *why);
    }
    if (!want.isString() || want.asString().size() != 64)
        return c.fail(step, "profile_invalid", rel + ": the recorded sha256 is not 64 hex digits");
    const auto got = fileSha256(root / pathFromUtf8(rel));
    if (!got) return c.fail(step, "input_changed", rel + " is missing");
    if (*got != want.asString()) return c.fail(step, "input_changed", rel + " sha256 " + *got + " != recorded " + want.asString());
    return std::nullopt;
}

// MG-1334 step `stream`: the spend journal is the ledger of the stream the profile names, that stream is the profile's
// lane with its key, no key serves two lanes, and the cap stays within the stream's cap file. Reads only.
std::optional<RunRefusal> checkStream(Ctx& c, const RunPreflightOptions& o, const mg::Json& p, const std::string& lane,
                                      const std::string& key) {
    const mg::Json& sv = p["stream"];
    if (!sv.isString() || !validLaneName(sv.asString()))
        return c.fail("stream", "stream_unreadable", "the profile's stream is not a lane name (1..32 of a-z, 0-9 and -)");
    const std::string stream = sv.asString();
    std::map<std::string, std::string> keyLane;
    for (const auto& [l, k] : p["lane_keys"].asObject()) {
        const auto [it, fresh] = keyLane.emplace(lowerAscii(k.asString()), l);
        if (!fresh)
            return c.fail("stream", "key_fenced",
                          "key " + k.asString() + " is mapped to lanes " + it->second + " and " + l + " (one key per lane)");
    }
    if (!o.spendJournal)
        return c.fail("stream", "stream_unreadable", "a run on stream " + stream + " names the stream's ledger (--spend-journal)");
    const fs::path journal = fs::absolute(*o.spendJournal).lexically_normal();
    std::string why;
    const auto rec = readStream(journal.parent_path(), &why);
    if (!rec) return c.fail("stream", "stream_unreadable", "the spend journal's folder holds no readable stream: " + why);
    const auto cap = readStreamCap(journal.parent_path(), &why);
    if (!cap) return c.fail("stream", "stream_unreadable", "stream " + rec->lane + ": " + why);
    if (rec->lane != stream || rec->lane != lane)
        return c.fail("stream", "stream_shared_ledger",
                      "lane " + lane + " (stream " + stream + ") names the ledger of stream " + rec->lane +
                          "; each lane books only into its own stream's ledger");
    if (pathToUtf8(journal.filename()) != rec->ledger)
        return c.fail("stream", "stream_shared_ledger",
                      "the spend journal " + pathToUtf8(journal.filename()) + " is not stream " + rec->lane + "'s ledger " + rec->ledger);
    if (rec->key != key)
        return c.fail("stream", "stream_key_mismatch", "the profile's key " + key + " is not stream " + rec->lane + "'s key " + rec->key);
    if (static_cast<std::int64_t>(std::llround(p["cap_usd"].asDouble() * 1e6)) > cap->capMicros)
        return c.fail("stream", "over_stream_cap",
                      "the profile's cap " + py::str(p["cap_usd"]) + " USD is above stream " + rec->lane + "'s cap file (" +
                          std::to_string(cap->capMicros) + " micro-USD)");
    char capText[64];
    std::snprintf(capText, sizeof capText, "%.2f", cap->capUsd);
    c.pass("stream", "stream " + rec->lane + " key " + rec->key + " cap " + capText + " USD (own ledger, own lock)");
    return std::nullopt;
}

std::optional<RunRefusal> checkProfile(Ctx& c, const fs::path& root, const RunPreflightOptions& o, const mg::Json& p,
                                       const std::string& entry, bool& paid) {
    const std::string kind = p["kind"].asString();
    if (!(p["schema"] == mg::Json(kRunProfileSchema)) || !inList(kind, kKinds) || !p["run_id"].isString() ||
        p["run_id"].asString().empty())
        return c.fail("profile", "profile_invalid",
                      std::string("schema ") + kRunProfileSchema + ", kind rerun400|jan1|reproduction and a run_id are required");
    paid = inList(kind, kPaidKinds);
    bool entriesOk = p["entries"].isArray() && !p["entries"].asArray().empty();
    for (const auto& e : p["entries"].asArray()) entriesOk = entriesOk && e.isString() && !e.asString().empty();
    if (!entriesOk) return c.fail("profile", "profile_invalid", "a registered profile lists its entries (a non-empty array of ids)");
    if (!entry.empty()) {
        bool listed = false;
        for (const auto& e : p["entries"].asArray()) listed = listed || lowerAscii(e.asString()) == lowerAscii(entry);
        if (!listed) return c.fail("profile", "profile_entry", entry + " is not an entry of run " + p["run_id"].asString());
    }
    std::vector<std::string> values;
    stringsOf(p, values);
    if (secretLike(values))
        return c.fail("profile", "credential_in_profile",
                      "the profile holds a secret-like value; keys are named by their label only");
    c.pass("profile", kind + " " + p["run_id"].asString());
    // required input hashes
    std::size_t n = 0;
    if (!p["inputs"].isNull()) {
        if (!p["inputs"].isObject()) return c.fail("required_inputs", "profile_invalid", "inputs must map paths to sha256");
        for (const auto& [rel, want] : p["inputs"].asObject()) {
            if (auto r = checkHashed(c, root, "required_inputs", rel, want)) return r;
            ++n;
        }
    }
    if (kind == "rerun400") {
        const mg::Json& t = p["tuning_input"];
        if (!t.isObject() || !t["path"].isString())
            return c.fail("required_inputs", "profile_invalid", "a rerun400 profile names its tuning_input {path, sha256}");
        if (auto r = checkHashed(c, root, "required_inputs", t["path"].asString(), t["sha256"])) return r;
        ++n;
    }
    c.pass("required_inputs", std::to_string(n) + " input(s) at their recorded sha256");
    if (!paid) return std::nullopt;
    // cap, key and arm of a paid run (no spend is authorized here: the cap is the owner's approval, read only)
    if (!p["cap_usd"].isNumber() || !(p["cap_usd"].asDouble() > 0) || !p["approval"].isString() ||
        strip(p["approval"].asString()).empty())
        return c.fail("spend", "cap_missing", "a paid run names its approved cap_usd and the approval words");
    const std::string lane = p["lane"].asString(), key = p["key"].asString();
    if (lane.empty() || key.empty() || !p["lane_keys"].isObject() || !p["lane_keys"].contains(lane))
        return c.fail("spend", "wrong_key", "a paid run names its lane, its key label and the lane_keys map");
    if (p["lane_keys"][lane].asString() != key)
        return c.fail("spend", "wrong_key",
                      "lane " + lane + " uses key " + p["lane_keys"][lane].asString() + ", not " + key + " (keys are per lane)");
    // MG-1334: the lane's own spend stream (own ledger, cap file, run lock and key); a profile without one keeps the old
    // route, announced by a note
    if (p.contains("stream")) {
        if (auto r = checkStream(c, o, p, lane, key)) return r;
    } else {
        c.notes.push_back("stream_unregistered: " + lane + " runs without a spend stream");
    }
    const std::string arm = p["arm"].asString();
    if (!oneOf(arm, {"api", "cli"})) return c.fail("spend", "arm_mixed", "a paid run names its arm (api or cli)");
    if (kind == "jan1") {
        if (!p["methods"].isArray() || p["methods"].asArray().empty())
            return c.fail("spend", "profile_invalid", "a jan1 profile declares its methods");
        const auto vm = readJson(root / pathFromUtf8(kValidatedMethodsFile));
        for (const auto& m : p["methods"].asArray()) {
            const mg::Json& rec = vm ? (*vm)["methods"][m.asString()] : mg::Json();
            if (!(rec["status"] == mg::Json("validated")))
                return c.fail("spend", "method_not_validated", m.asString() + " is not validated in " + kValidatedMethodsFile);
        }
        if (!p["allowance"].isObject() || !(p["allowance"]["run_id"] == p["run_id"]))
            return c.fail("spend", "allowance_inherited",
                          "the allowance belongs to run " + py::str(p["allowance"]["run_id"]) + ", not " +
                              p["run_id"].asString() + " (never another run's allowance)");
    }
    if (!o.spendJournal) return c.fail("spend", "spend_journal_unreadable", "a paid run names its lane's spend journal");
    const auto s = readSpend(*o.spendJournal);
    if (!s) return c.fail("spend", "spend_journal_unreadable", "the spend journal cannot be read back");
    const auto capMicros = static_cast<std::int64_t>(std::llround(p["cap_usd"].asDouble() * 1e6));
    if (s->cap > capMicros)
        return c.fail("spend", "over_cap",
                      "the journal allows " + std::to_string(s->cap) + " micro-USD, above the approved " + std::to_string(capMicros));
    if (s->used >= capMicros)
        return c.fail("spend", "over_cap",
                      "used " + std::to_string(s->used) + " of the approved " + std::to_string(capMicros) + " micro-USD");
    c.pass("spend", "lane " + lane + " key " + key + " arm " + arm + ", remaining " + std::to_string(capMicros - s->used) +
                        " micro-USD");
    return std::nullopt;
}

// --- retry lineage --------------------------------------------------------------------------------------------------
std::optional<RunRefusal> checkLineage(Ctx& c, const RunPreflightOptions& o, const std::optional<mg::Json>& profile) {
    if (!o.cell || !o.previousCell)
        return c.fail("lineage", "lineage_broken", "a retry names the new attempt (--cell) and the previous one (--previous-cell)");
    const auto cell = readJson(*o.cell), prev = readJson(*o.previousCell);
    for (const auto* d : {&cell, &prev})
        if (!*d || !(*d)->isObject() || !((**d)["schema"] == mg::Json(kCellSchema)))
            return c.fail("lineage", "lineage_broken", std::string("a cell file is not a ") + kCellSchema + " object");
    for (const char* k : {"cell_id", "brief_id", "row", "seed", "order", "settings"})
        if (!((*cell)[k] == (*prev)[k]))
            return c.fail("lineage", "lineage_broken", std::string("the retry changes `") + k + "` (a retry reruns the same cell)");
    if ((*cell)["attempt"].asInt(-1) != (*prev)["attempt"].asInt(-2) + 1)
        return c.fail("lineage", "lineage_broken", "the retry is not the next attempt of the cell");
    if ((*cell)["mock"].asBool(true)) return c.fail("lineage", "lineage_broken", "a mock cell never authorizes a registered retry");
    const std::string from = (*prev)["backend"].asString(), to = (*cell)["backend"].asString();
    if (from != to) {
        std::error_code ec;
        const bool announced = from == "api" && to == "cli" && o.runDir && fs::exists(*o.runDir / kSwitchMarker, ec);
        if (!announced)
            return c.fail("lineage", "arm_mixed", "the retry moves from " + from + " to " + to + " without an announced switch");
    }
    if (profile && (*profile)["arm"].isString() && (*profile)["arm"].asString() != to)
        return c.fail("lineage", "arm_mixed", "a " + to + " cell in a " + (*profile)["arm"].asString() + "-arm run (arms never pool)");
    c.pass("lineage", (*cell)["cell_id"].asString() + " attempt " + std::to_string((*cell)["attempt"].asInt()));
    return std::nullopt;
}

// --- resume journal (read only; run-all's resume rewrites a torn last record itself) ---------------------------------
std::optional<RunRefusal> checkJournal(Ctx& c, const fs::path& runDir) {
    const auto data = readBytes(runDir / "journal.jsonl");
    if (!data) return c.fail("journal", "journal_missing", "the run folder has no journal.jsonl");
    std::vector<std::string> lines;
    std::string cur;
    for (char ch : *data) {
        if (ch == '\n') {
            lines.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(ch);
        }
    }
    const bool tornTail = !cur.empty();
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto parsed = parseJson(lines[i]);
        const bool ok = parsed && parsed->isObject() && (*parsed)["checksum"].isString() &&
                        (*parsed)["checksum"].asString() == runall::checksumOf(*parsed) && (*parsed)["stage"].isString();
        if (!ok && !(i + 1 == lines.size() && !tornTail))
            return c.fail("journal", "journal_damaged", "journal record " + std::to_string(i + 1) + " is damaged (not the last record)");
    }
    c.pass("journal", std::to_string(lines.size()) + " record(s)" + (tornTail ? ", torn last record re-runs" : ""));
    return std::nullopt;
}

std::optional<RunRefusal> sharedChecks(Ctx& c, const fs::path& root, const RunPreflightOptions& o, const std::string& entry) {
    if (!oneOf(o.phase, {"start", "retry", "resume"}))
        return c.fail("phase", "profile_invalid", "phase " + o.phase + " is not start, retry or resume");
    const std::pair<const char*, const std::optional<fs::path>*> read[] = {
        {"--profile", &o.profile}, {"--cell", &o.cell}, {"--previous-cell", &o.previousCell},
        {"--run-dir", &o.runDir},  {"--spend-journal", &o.spendJournal}};
    for (const auto& [flag, path] : read)
        if (*path)
            if (const auto where = sealedPath(**path))
                return c.fail("paths", "sealed_boundary",
                              std::string(flag) + " " + *where + " lies in a sealed folder; a run never reads it");
    const auto record = evidenceRecord(root, o.base);
    if (!record || !record->isObject()) return c.fail("intended_revision", "stale_build", "the evidence-build record is unreadable");
    std::optional<mg::Json> profile;
    if (o.profile) {
        profile = readJson(*o.profile);
        if (!profile || !profile->isObject()) return c.fail("profile", "profile_invalid", "the profile is not a JSON object");
    }
    // a paid kind ($400 rerun, Jan 1) never runs without its profile, so the strict check always applies to new paid
    // lanes: the record declares the kind ("run_profile_kind"), and a spend journal without a revision or profile marks
    // a paid lane in the form without them (lead decision 2026-12-14, reversible)
    if (!o.profile) {
        const mg::Json& kind = (*record)["run_profile_kind"];
        if (kind.isString() && oneOf(kind.asString(), {"rerun400", "jan1"}))
            return c.fail("profile", "profile_required",
                          "the evidence-build record declares a " + kind.asString() + " run; it runs only with --profile");
        if (c.legacy && o.spendJournal)
            return c.fail("profile", "profile_required",
                          "a spend journal marks a paid lane; a paid run names --profile");
    }
    // waiver
    if (record->contains("waiver") || (profile && profile->contains("waiver")))
        return c.fail("waiver", "waiver_not_accepted", "a gate waiver never carries over to a run");
    c.pass("waiver", "none accepted");
    // intended revision
    std::optional<std::string> revision = o.revision;
    if (profile && (*profile)["revision"].isString()) {
        const std::string pr = (*profile)["revision"].asString();
        if (revision && *revision != pr)
            return c.fail("intended_revision", "revision_conflict", "--revision " + *revision + " != the profile's " + pr);
        revision = pr;
    }
    if (auto r = bindRevision(c, root, *record, revision)) return r;
    // profile
    bool paid = false;
    if (profile)
        if (auto r = checkProfile(c, root, o, *profile, entry, paid)) return r;
    // phase
    std::error_code ec;
    if (o.phase == "start" && o.runDir && fs::exists(*o.runDir, ec) && !fs::is_empty(*o.runDir, ec))
        return c.fail("phase", "run_dir_not_empty", "a start never continues a used run folder (resume or retry it)");
    if (o.phase == "retry")
        if (auto r = checkLineage(c, o, profile)) return r;
    // (the MG-769 form keeps run-all's own reading: a damaged journal ends as outcome stale_journal there)
    if (o.phase == "resume" && !c.legacy) {
        if (!o.runDir) return c.fail("journal", "journal_missing", "a resume names its run folder (--run-dir)");
        if (auto r = checkJournal(c, *o.runDir)) return r;
    }
    // dispatch: a dispatched request with an unknown outcome is never resent by a retry or resume
    if (o.spendJournal) {
        const auto s = readSpend(*o.spendJournal);
        if (!s) return c.fail("dispatch", "spend_journal_unreadable", "the spend journal cannot be read back");
        if (s->uncertain > 0)
            return c.fail("dispatch", "uncertain_dispatch",
                          std::to_string(s->uncertain) + " dispatched request(s) have no known outcome; settle them before " +
                              (o.phase == "start" ? std::string("a new start") : "a " + o.phase));
        c.pass("dispatch", "no uncertain dispatch");
    }
    return std::nullopt;
}

}  // namespace

Preflight runSharedPreflight(const fs::path& root, const RunPreflightOptions& o) {
    Preflight pf = runPreflight(root, o.base);
    if (pf.exit != kExitOk || !(pf.report["mode"] == mg::Json("registered"))) return pf;
    Ctx c;
    c.legacy = o.legacy;
    const auto refused = sharedChecks(c, root, o, pf.report["entry"].asString());
    for (const auto& s : c.steps.asArray()) pf.report["steps"].push(s);
    if (!c.notes.empty()) {
        pf.report["notes"] = mg::Json::array();
        for (const auto& n : c.notes) pf.report["notes"].push(mg::Json(n));
    }
    if (refused) {
        pf.exit = kExitRefused;
        pf.report["outcome"] = mg::Json("refused");
        pf.report["refusal"] = mg::Json::object();
        pf.report["refusal"]["code"] = mg::Json(refused->code);
        pf.report["refusal"]["reason"] = mg::Json(refused->reason);
    }
    return pf;
}

std::optional<RunRefusal> sharedRunChecks(const fs::path& root, const RunPreflightOptions& o, std::vector<std::string>* notes) {
    Ctx c;
    c.legacy = o.legacy;
    auto r = sharedChecks(c, root, o, std::string());
    if (notes) *notes = c.notes;
    return r;
}

}  // namespace mgevidence
