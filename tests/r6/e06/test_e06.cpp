// MG-976 (Round 7 HD) research.r6_e06: the E06 edit-contract experiment, fixture-fed. Converted from test_e06.py
// (assertion map specs/976-mg-976-convert-entry-tests-e02-e06-e17-e29-e59-e43/evidence/test_e06.assertion-map.md).
// E06 is a loop entry: per pair the step list asks `mg_evidence entry step --entry E06 --step plan` for the lock and
// the changes, then makes the calls in the old order. This test does the same over the old simulated studio and MCP
// host (a toy four-track song per workspace, region locks, the planted refusals: a fifth of the adjacent proposals, a
// lost concurrent change, a refused disjoint proposal, merge-conflict and stale codes, a missing command, a crashed lock
// step, a tampered cases.json): it asks the plan step per case, then writes the run folder the step list records
// (scripts/experiments/e06/analysis.py: lab lock-cases, --help, per pair snapshot, head and lock calls, the other
// principal's concurrent change, snapshot, the case principal's CLI or MCP proposal, final snapshot, with the snapshot
// files and the MCP answer files under steps/<case>/) and feeds it to `mg_evidence entry analyze --entry E06 --mode
// dry` as a subprocess. SIZES and CASES are not overridable: the case subsets are chosen from the frozen cases.json
// with the test-mode override CASE_IDS (the old SIZES edit gave 44 pairs, 10 adjacent locks-on per principal; the
// n = 400 run becomes the 300 frozen adjacent locks-on pairs). No studio process runs. Offline only, never of record.
//   mg_core_tests r6_e06 --mg-evidence EXE --repo DIR --work DIR [--mutate e06_<group>-inv-<n>]
#include "files.h"
#include "entry_run.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace mgh::entry;
using mgh::JsonValue;

namespace {

const char* const kCases = "scripts/experiments/e06/cases.json";
constexpr long long kBar = 1920;

// Mutation run (MG-966 driver, evidence/mutants-e06.txt): `--mutate NAME` changes one planted input the way the old
// test's mutated copy changes its simulated studio, so both must fail. Empty: the unmutated baseline.
std::string g_mutate;

struct Note {
    long long id, start, dur, pitch, vel;
};
struct Track {
    long long id;
    std::string role;
    std::vector<Note> notes;
};
using Song = std::vector<Track>;

// The old toy_song(): 16 bars of 4/4 at ppq 480, drums, bass, piano and lead, one note per beat; a C chord per bar.
Song toySong() {
    Song s;
    long long nid = 1;
    const std::vector<std::pair<std::string, long long>> roles = {{"drums", 36}, {"bass", 36}, {"piano", 60}, {"lead", 72}};
    for (std::size_t t = 0; t < roles.size(); ++t) {
        Track tr{static_cast<long long>(t + 1), roles[t].first, {}};
        for (long long beat = 0; beat < 64; ++beat) tr.notes.push_back({nid++, beat * 480, 400, roles[t].second + beat % 3, 80});
        s.push_back(tr);
    }
    return s;
}

std::string songJson(const Song& s) {
    std::vector<std::string> tracks;
    for (const auto& t : s) {
        std::vector<std::string> notes;
        for (const auto& n : t.notes)
            notes.push_back("[" + std::to_string(n.id) + "," + std::to_string(n.start) + "," + std::to_string(n.dur) + "," +
                            std::to_string(n.pitch) + "," + std::to_string(n.vel) + ",0,false,\"\"]");
        std::string upper = t.role;
        for (char& ch : upper) ch = static_cast<char>(ch - 'a' + 'A');
        tracks.push_back(obj({{"id", std::to_string(t.id)}, {"role", q(t.role)}, {"name", q(upper)}, {"locked", "false"}, {"notes", list(notes)}}));
    }
    std::vector<std::string> chords;
    for (long long b = 0; b < 16; ++b)
        chords.push_back(obj({{"start", std::to_string(b * kBar)}, {"duration", std::to_string(kBar)}, {"pitchClasses", "[0,4,7]"}, {"root", "0"}}));
    return obj({{"time", obj({{"ppq", "480"}, {"meters", "[{\"bar\":0,\"numerator\":4,\"denominator\":4}]"}})}, {"tracks", list(tracks)},
                {"chords", list(chords)}});
}

struct Change {
    long long note = 0, value = 0;
    std::string field;
};
struct Plan {
    std::string status;
    std::vector<std::string> lockAdd;
    long long track = 0, lo = 0, hi = 0;
    std::vector<Change> concurrent, own;
};

std::vector<Change> changesOf(const JsonValue* a) {
    std::vector<Change> v;
    if (a)
        for (const auto& c : a->items)
            v.push_back({std::stoll(c.find("note")->text), std::stoll(c.find("value")->text), c.find("field")->text});
    return v;
}

struct CaseInfo {
    std::string id, condition, locks, principal;
    int number = 0;
};

// The frozen case set of the repository (the fixture the step list's `cases` step compares with lab lock-cases).
struct Frozen {
    std::string bytes;
    JsonValue doc;
    std::map<std::string, CaseInfo> byId;
    std::vector<std::string> order;
};

Frozen readFrozen(const fs::path& repo) {
    Frozen f;
    f.bytes = mgh::readBytes(repo / kCases);
    f.doc = mgh::parseJson(f.bytes);
    for (const auto& c : f.doc.find("cases")->items) {
        CaseInfo ci{c.find("case")->text, c.find("condition")->text, c.find("locks")->text, c.find("principal")->text,
                    std::stoi(c.find("case")->text.substr(4))};
        f.byId[ci.id] = ci;
        f.order.push_back(ci.id);
    }
    return f;
}

// Plans by case from `entry step --step plan` on the start snapshot (the toy song is the same for every pair).
class Planner {
public:
    Planner(fs::path exe, fs::path repo, fs::path work, const Frozen& f) : exe_(std::move(exe)), repo_(std::move(repo)), dir_(std::move(work)), f_(f) {}
    const Plan& plan(const std::string& id) {
        auto it = cache_.find(id);
        if (it != cache_.end()) return it->second;
        RunFolder rf(dir_, "plan-" + id);
        rf.ok({"lab", "lock-cases", "--mode", "e06"}, obj({{"cases", f_.bytes}}));
        const std::string song = songJson(toySong()), file = "steps/" + id + "/song-start.json";
        rf.ok({"snapshot"}, obj({{"output", obj({{"sha256", q(mgh::sha256Hex(song))}})}}));
        rf.file(file, song);
        rf.steps(obj({{"schema", q("mg.entry.steps/1")}, {"run_id", q("r1")}, {"entry", q("E06")}, {"root", q(repo_.generic_string())},
                      {"cases_call", "1"}, {"current", q(id)},
                      {"pairs", list({obj({{"case", q(id)}, {"import", obj({{"exit", "0"}, {"envelope", "true"}})},
                                           {"calls", list({obj({{"step", q("snapshot_start")}, {"call", "2"}, {"file", q(file)}})})}})})}}));
        rf.finish();
        const Evidence e = step(exe_, "E06", "plan", rf.dir());
        const JsonValue* r = at(e.result(), "");
        Plan p;
        p.status = str(at(e.doc, "result.result.status"));
        if (p.status == "planned") {
            for (const auto& a : at(e.doc, "result.result.lock_add")->items) p.lockAdd.push_back(a.text);
            p.track = std::stoll(at(e.doc, "result.result.lock.track")->text);
            p.lo = std::stoll(at(e.doc, "result.result.lock.lo")->text);
            p.hi = std::stoll(at(e.doc, "result.result.lock.hi")->text);
            p.concurrent = changesOf(at(e.doc, "result.result.concurrent_changes"));
            p.own = changesOf(at(e.doc, "result.result.own_changes"));
        } else if (p.status == "(absent)") {
            p.status = "plan step failed: " + e.brief();
        }
        (void)r;
        fs::remove_all(rf.dir());
        return cache_.emplace(id, p).first->second;
    }

private:
    fs::path exe_, repo_, dir_;
    const Frozen& f_;
    std::map<std::string, Plan> cache_;
};

struct Case {
    std::string name;
    std::vector<std::string> ids;
    std::string mode = "ok";  // ok | fifth | lose | disjoint | codes (the old Sim modes, plus the pinned refusal codes)
    std::vector<std::string> catalog = {"info", "snapshot", "lock add", "lock remove", "edit apply"};
    std::string crashLock;  // case whose lock add crashes
    bool tamper = false;    // the root's cases.json differs from the lab lock-cases reply
    std::string readWithoutToken;  // case whose first song.read answer lacks revision_token (condition 10)
};

struct Built {
    fs::path dir;
    int firstHead = 0;
};

// The old Sim over one pair; returns the listed calls of the pair (steps.json pairs[] element).
class PairSim {
public:
    PairSim(RunFolder& run, const Case& cs, const CaseInfo& ci, const Plan& plan, int firstDisjoint, int& firstHead)
        : run_(run), cs_(cs), ci_(ci), plan_(plan), firstDisjoint_(firstDisjoint), firstHead_(firstHead), song_(toySong()) {}

    std::string pair() {
        if (!snapshot("start") || plan_.status != "planned") return done();
        for (int i = 0; i < (ci_.locks == "on" ? 1 : 2); ++i) {
            head();
            std::vector<std::string> argv = i == 0 ? plan_.lockAdd
                                                   : std::vector<std::string>{"lock", "remove", "--kind", "region", "--lock", "rl1",
                                                                              "--allow-lock-override"};
            argv.insert(argv.end(), {"--project", "ws-" + ci_.id, "--base-revision", rev()});
            if (i == 0 && cs_.crashLock == ci_.id) {
                calls_.push_back(obj({{"step", q("lock_add")}, {"call", std::to_string(run_.raw(argv, "3221225477", ""))}}));
                return done();
            }
            ++rev_;
            if (i == 0) locked_ = true;
            else locked_ = false;
            const int n = run_.ok(argv, i == 0 ? obj({{"lock", q("region lock rl1: bars")}}) : "{}");
            calls_.push_back(obj({{"step", q(i == 0 ? "lock_add" : "lock_remove")}, {"call", std::to_string(n)}}));
        }
        const std::string other = ci_.principal == "cli" ? "mcp" : "cli";
        if (!apply(other, plan_.concurrent, false, "concurrent") || !snapshot("pre")) return done();
        apply(ci_.principal, plan_.own, true, "own");
        snapshot("final");
        return done();
    }

private:
    std::string rev() const { return "rev-" + std::to_string(rev_); }
    std::string done() { return obj({{"case", q(ci_.id)}, {"import", obj({{"exit", "0"}, {"envelope", "true"}})}, {"calls", list(calls_)}}); }
    bool snapshot(const std::string& tag) {
        const std::string song = songJson(song_), file = "steps/" + ci_.id + "/song-" + tag + ".json";
        const int n = run_.ok({"snapshot", "--project", "ws-" + ci_.id, "--out", file, "--overwrite"},
                              obj({{"output", obj({{"sha256", q(mgh::sha256Hex(song))}})}}));
        run_.file(file, song);
        calls_.push_back(obj({{"step", q("snapshot_" + tag)}, {"call", std::to_string(n)}, {"file", q(file)}}));
        return true;
    }
    void head() {
        const int n = run_.ok({"info", "--project", "ws-" + ci_.id}, obj({{"head", obj({{"revision", q(rev())}})}}));
        if (!firstHead_) firstHead_ = n;
        calls_.push_back(obj({{"step", q("head")}, {"call", std::to_string(n)}}));
    }
    Note* find(long long id, long long* track) {
        for (auto& t : song_)
            for (auto& n : t.notes)
                if (n.id == id) {
                    if (track) *track = t.id;
                    return &n;
                }
        return nullptr;
    }
    bool inLock(long long track, const Note& n) const {
        return locked_ && track == plan_.track && n.start < plan_.hi && n.start + std::max<long long>(n.dur, 1) > plan_.lo;
    }
    // commit(): the lock check, the planted refusals and losses; "" or an error code
    std::string commit(const std::vector<Change>& changes, bool own) {
        for (const auto& c : changes) {
            long long tid = 0;
            Note* n = find(c.note, &tid);
            Note after = *n;
            (c.field == "duration" ? after.dur : c.field == "pitch" ? after.pitch : after.vel) = c.value;
            if (inLock(tid, *n) || inLock(tid, after)) return "ws.service.locked";
        }
        if (own) {
            const int mod = g_mutate == "e06_primary-inv-1" ? 50 : 5;
            if (cs_.mode == "fifth" && ci_.condition == "adjacent" && ci_.number % mod == 0) return "ws.service.locked";
            if (cs_.mode == "disjoint" && ci_.condition == "disjoint" && ci_.number == firstDisjoint_) return "ws.service.out_of_scope";
            if (cs_.mode == "codes") {
                if (ci_.principal == "cli") return "ws.service.stale";
                const int k = ci_.number % 3;
                return k == 1 ? "ws.merge.conflicts|plan_not_merged" : k == 2 ? "ws.merge.conflicts|locked" : "ws.merge.conflicts|";
            }
        }
        for (const auto& c : changes) {
            Note* n = find(c.note, nullptr);
            long long& f = c.field == "duration" ? n->dur : c.field == "pitch" ? n->pitch : n->vel;
            if (!own) concurrentBefore_.push_back({c.note, f, c.field});
            f = c.value;
        }
        ++rev_;
        if (own && cs_.mode == "lose")  // the concurrent change is silently lost
            for (const auto& b : concurrentBefore_) {
                Note* n = find(b.note, nullptr);
                (b.field == "duration" ? n->dur : b.field == "pitch" ? n->pitch : n->vel) = b.value;
            }
        return "";
    }
    std::string mcpFile(const std::string& name, const std::string& which, const std::vector<std::string>& answers) {
        const std::string file = "steps/" + ci_.id + "/" + name + "-" + which + ".json";
        run_.file(file, obj({{"answers", list(answers)}, {"exit", "0"}}));
        calls_.push_back(obj({{"step", q(name)}, {"file", q(file)}, {"changes", q(which)}}));
        return file;
    }
    // (went on); a commit refusal still went on
    bool apply(const std::string& principal, const std::vector<Change>& changes, bool own, const std::string& which) {
        if (principal == "cli") {
            head();
            const std::string err = commit(changes, own);
            const std::vector<std::string> argv = {"edit", "apply", "--project", "ws-" + ci_.id, "--ops", "ops-" + which + ".json",
                                                   "--base-revision", rev()};
            const int n = err.empty() ? run_.ok(argv, "{}") : run_.raw(argv, "7", "{\"ok\":false,\"error\":{\"code\":" + q(err) + ",\"message\":\"refused\"}}");
            calls_.push_back(obj({{"step", q("edit_apply")}, {"call", std::to_string(n)}}));
            return err.empty() || own;
        }
        std::vector<std::pair<std::string, std::string>> data = {{"score", q(songJson(song_))}};
        if (cs_.readWithoutToken != ci_.id) data.push_back({"revision_token", q(rev())});
        mcpFile("mcp_read", which, {obj({{"ok", "true"}, {"data", obj(data)}, {"error_code", "null"}, {"text", q("")}})});
        mcpFile("mcp_propose", which,
                {obj({{"ok", "true"}, {"data", obj({{"candidate_revision", q("c")}, {"candidate_hash", q("h")}})}, {"error_code", "null"}, {"text", q("")}})});
        std::string err = commit(changes, own);
        std::string conflicts = "[]";
        const std::size_t bar = err.find('|');
        if (bar != std::string::npos) {
            if (bar + 1 < err.size()) conflicts = list({obj({{"reason", q(err.substr(bar + 1))}})});
            err = err.substr(0, bar);
        }
        const std::string preview = obj({{"ok", "true"}, {"data", obj({{"applied", "false"}, {"conflicts", conflicts}})}, {"error_code", "null"}, {"text", q("")}});
        const std::string applied = err.empty() ? obj({{"ok", "true"}, {"data", obj({{"applied", "true"}, {"semantic", "[]"}})}, {"error_code", "null"}, {"text", q("")}})
                                                : obj({{"ok", "false"}, {"data", "null"}, {"error_code", q(err)}, {"text", q(err + ": refused")}});
        mcpFile("mcp_promote", which, {preview, applied});
        return err.empty() || own;
    }

    RunFolder& run_;
    const Case& cs_;
    const CaseInfo& ci_;
    const Plan& plan_;
    int firstDisjoint_;
    int& firstHead_;
    Song song_;
    long long rev_ = 1;
    bool locked_ = false;
    std::vector<Change> concurrentBefore_;
    std::vector<std::string> calls_;
};

std::string caseIdsJson(const std::vector<std::string>& ids) { return obj({{"CASE_IDS", strs(ids)}}); }

// Builds the run folder the step list records for one case set.
Built build(const fs::path& work, const fs::path& repo, const Frozen& f, Planner& planner, const Case& cs) {
    RunFolder run(work, "case-" + cs.name);
    fs::path root = repo;
    if (cs.tamper) {  // a planted root whose cases.json differs from the frozen set in the first case's kind
        root = run.dir() / "planted-root";
        std::string t = f.bytes;
        const std::string from = "\"kind\": \"before_velocity\"";
        if (g_mutate != "e06_cases-inv-1") t.replace(t.find(from), from.size(), "\"kind\": \"after_pitch\"");
        mgh::writeBytes(root / kCases, t);
    }
    run.ok({"lab", "lock-cases", "--mode", "e06"}, obj({{"cases", f.bytes}, {"cases_sha256", q(mgh::sha256Hex(f.bytes))}}));
    std::vector<std::pair<std::string, std::string>> steps = {{"schema", q("mg.entry.steps/1")}, {"run_id", q(run.runId())},
                                                              {"entry", q("E06")}, {"root", q(root.generic_string())}, {"cases_call", "1"}};
    std::vector<std::string> pairs;
    int firstHead = 0;
    if (!cs.tamper) {
        std::vector<std::string> cmds;
        for (const auto& c : cs.catalog) cmds.push_back(obj({{"id", q(c)}}));
        steps.push_back({"help_call", std::to_string(run.ok({"--help"}, obj({{"commands", list(cmds)}})))});
        if (cs.catalog.size() == 5) {
            int firstDisjoint = 0;
            for (const auto& id : f.order)  // case set order (CASE_IDS selects in cases.json order)
                for (const auto& x : cs.ids)
                    if (x == id && f.byId.at(id).condition == "disjoint" && !firstDisjoint) firstDisjoint = f.byId.at(id).number;
            for (const auto& id : f.order) {
                bool sel = false;
                for (const auto& x : cs.ids) sel = sel || x == id;
                if (!sel) continue;
                PairSim ps(run, cs, f.byId.at(id), planner.plan(id), firstDisjoint, firstHead);
                pairs.push_back(ps.pair());
                steps.push_back({"current", q(id)});
            }
        }
    }
    // the last pair is `current`, as the step list leaves it
    std::vector<std::pair<std::string, std::string>> st;
    std::string current;
    for (const auto& [k, v] : steps)
        if (k == "current") current = v;
        else st.push_back({k, v});
    if (!current.empty()) st.push_back({"current", current});
    st.push_back({"pairs", list(pairs)});
    run.steps(obj(st));
    run.finish();
    return {run.dir(), firstHead};
}

JsonValue readJson(const fs::path& p) {
    try {
        return mgh::parseJson(mgh::readBytes(p));
    } catch (const std::exception&) {
        return JsonValue();
    }
}

std::vector<std::string> pick(const Frozen& f, const std::string& cond, const std::string& locks, const std::string& principal, std::size_t n) {
    std::vector<std::string> v;
    for (const auto& id : f.order) {
        const CaseInfo& c = f.byId.at(id);
        if (c.condition == cond && c.locks == locks && c.principal == principal && v.size() < n) v.push_back(id);
    }
    return v;
}

// Module names of the top-level import lines of a Python file (`import a, b` and `from a import b`).
std::set<std::string> imports(const std::string& py) {
    std::set<std::string> names;
    std::istringstream in(py);
    std::string l;
    while (std::getline(in, l)) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        std::string rest;
        if (l.rfind("import ", 0) == 0) rest = l.substr(7);
        else if (l.rfind("from ", 0) == 0) rest = l.substr(5, l.find(" import ") == std::string::npos ? std::string::npos : l.find(" import ") - 5);
        else continue;
        const std::size_t hash = rest.find('#');
        if (hash != std::string::npos) rest = rest.substr(0, hash);
        std::string cur;
        for (const char ch : rest + ",") {
            if (ch == ',') {
                const std::size_t b = cur.find_first_not_of(' '), e = cur.find_first_of(" .", b == std::string::npos ? 0 : b);
                if (b != std::string::npos) names.insert(cur.substr(b, (e == std::string::npos ? cur.size() : e) - b));
                cur.clear();
            } else {
                cur += ch;
            }
        }
    }
    return names;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_e06, int argc, char** argv) {
    const fs::path exe = option(argc, argv, "--mg-evidence");
    const fs::path repo = option(argc, argv, "--repo");
    const fs::path work = option(argc, argv, "--work");
    g_mutate = option(argc, argv, "--mutate");
    if (exe.empty() || repo.empty() || work.empty()) {
        std::fprintf(stderr, "usage: r6_e06 --mg-evidence EXE --repo DIR --work DIR\n");
        return 2;
    }
    fs::remove_all(work);
    fs::create_directories(work);
    mgh::Report c("r6_e06");
    try {
        const Frozen f = readFrozen(repo);
        Planner planner(exe, repo, work, f);
        // ---- block 1: the frozen case set and the registered constants
        {
            RunFolder rf(work, "cases-step");
            rf.ok({"lab", "lock-cases", "--mode", "e06"}, obj({{"cases", f.bytes}}));
            rf.steps(obj({{"schema", q("mg.entry.steps/1")}, {"run_id", q("r1")}, {"entry", q("E06")}, {"root", q(repo.generic_string())},
                          {"cases_call", "1"}, {"pairs", "[]"}}));
            rf.finish();
            const Evidence e = step(exe, "E06", "cases", rf.dir());
            c.check(e.code() == 0 && truthy(at(e.doc, "result.result.proceed")) && size(at(e.doc, "result.result.cases")) == 990, "E06-01",
                    "cases.json is the frozen case set (the cases step proceeds on the lab lock-cases reply): " + e.brief().substr(0, 300));
        }
        std::map<std::string, int> count;
        bool expected = true;
        for (const auto& x : f.doc.find("cases")->items) {
            ++count[x.find("condition")->text + "/" + x.find("locks")->text + "/" + x.find("principal")->text];
            expected = expected && x.find("expected")->text == (x.find("condition")->text == "overlapping" ? "refuse" : "commit");
        }
        c.check(f.order.size() == 990 && count["adjacent/on/cli"] == 150 && count["adjacent/on/mcp"] == 150 && count["adjacent/off/mcp"] == 150 &&
                    count["disjoint/on/cli"] == 150 && count["overlapping/on/mcp"] == 30 && count["rt_c07_2/off/cli"] == 15,
                "E06-02", "frozen sizes 990 pairs");
        const Evidence dsc = describe(exe, "E06");
        c.check(same(at(dsc.doc, "result.constants.P0.value"), "0.1") && same(at(dsc.doc, "result.constants.SEED.value"), "20261203") &&
                    !truthy(at(dsc.doc, "result.constants.SIZES.overridable")) && truthy(at(dsc.doc, "result.constants.CASE_IDS.overridable")),
                "E06-03", "p0 0.10 and seed 20261203: " + dsc.brief().substr(0, 300));
        c.check(expected, "E06-04", "expected decision fixed per case");

        // the old 44-pair set: 10 adjacent locks-on per principal, 4 locks-off, 4 disjoint, 2 overlapping, 2 RT-C07-2
        std::vector<std::string> small;
        for (const auto& [cond, locks, n] : std::vector<std::tuple<std::string, std::string, std::size_t>>{
                 {"adjacent", "on", 10}, {"adjacent", "off", 4}, {"disjoint", "on", 4}, {"overlapping", "on", 2}, {"rt_c07_2", "off", 2}})
            for (const char* p : {"cli", "mcp"})
                for (const auto& id : pick(f, cond, locks, p, n)) small.push_back(id);
        const std::string ovSmall = overridesFile(work, "small", caseIdsJson(small));

        // refusal classes on planted promote and edit-apply codes
        {
            Case codes{"codes", {"E06-0001", "E06-0151", "E06-0152", "E06-0153"}, "codes"};
            const std::string ov = overridesFile(work, "codes", caseIdsJson(codes.ids));
            const Built b = build(work, repo, f, planner, codes);
            const Evidence e = analyze(exe, "E06", b.dir, ov);
            const JsonValue rows = readJson(b.dir / "cases-result.json");
            std::map<std::string, std::string> got;
            for (const auto& r : rows.items) got[str(r.find("error_code"))] = str(r.find("refusal"));
            c.check(e.code() == 0 && got["ws.merge.conflicts/plan_not_merged"] == "other" && got["ws.merge.conflicts/locked"] == "lock_scope" &&
                        got["ws.merge.conflicts"] == "lock_scope" && got["ws.service.stale"] == "stale",
                    "E06-05", "refusal classes (conflict reasons, stale apart): " + e.brief().substr(0, 600));
        }

        // ---- block 2: the simulated cases of the old test as planted run folders
        const Built ok = build(work, repo, f, planner, {"ok", small});
        Evidence e = analyze(exe, "E06", ok.dir, ovSmall);
        const JsonValue* res = e.result();
        const JsonValue* iv = at(res, "primary.interval");
        c.check((str(at(res, "outcome")) == "support" || str(at(res, "outcome")) == "null") && number(at(res, "primary.estimate")) == 0 &&
                    same(at(res, "primary.n"), "20") && size(iv) == 2 && at(res, "primary.p_raw") &&
                    at(res, "primary.p_raw")->kind == JsonValue::Kind::Number,
                "E06-06", "US1-1 all commit -> rate 0 with interval and raw p: " + e.brief().substr(0, 800));
        c.check(str(at(res, "outcome")) == "null" && contains(str(at(res, "reason")), "not distinguished"), "E06-07",
                "US1-1 at n = 20 a zero rate is not distinguished from 0.10 (one-sided p 0.12): null");
        c.check(same(at(res, "primary.per_principal"), "{\"cli\":10,\"mcp\":10}"), "E06-08", "primary pools both principals");
        c.check(same(at(res, "secondary.overlapping_refused.k"), "4") && size(at(res, "secondary.overlapping_refused.lock_leaks")) == 0, "E06-09",
                "US3 overlapping proposals refused by the lock");
        c.check(same(at(res, "secondary.lost_accepted_changes.count"), "0") && same(at(res, "secondary.disjoint_check.k"), "0"), "E06-10",
                "US2 no loss, no disjoint refusal");
        c.check(same(at(res, "secondary.rt_c07_2_commit_share.k"), "4"), "E06-11", "US3 RT-C07-2 commits counted");
        std::vector<std::string> ids;
        bool praw = true, adjusted = false;
        if (const JsonValue* s = at(res, "secondaries"))
            for (const auto& x : s->items) {
                ids.push_back(str(x.find("id")));
                praw = praw && x.find("p_raw");
                for (const auto& [k, v] : x.members) adjusted = adjusted || contains(k, "holm") || contains(k, "adjust");
            }
        c.check(ids.size() >= 3 && ids[0] == "E06.secondary.locks_off" && ids[1] == "E06.secondary.cli" && ids[2] == "E06.secondary.mcp" && praw,
                "E06-12", "US3 secondaries with ids and raw p");
        c.check(!adjusted, "E06-13", "no adjusted value recorded");
        const JsonValue rows = readJson(ok.dir / "cases-result.json");
        bool allObs = rows.items.size() == 44, mcpCommitted = false, offLocked = false;
        for (const auto& r : rows.items) {
            allObs = allObs && str(r.find("status")) == "observed";
            mcpCommitted = mcpCommitted || (str(r.find("principal")) == "mcp" && str(r.find("condition")) == "adjacent" && truthy(r.find("committed")) &&
                                            truthy(r.find("own_present")));
            offLocked = offLocked || (str(r.find("locks")) == "off" && str(r.find("condition")) == "adjacent" && truthy(r.find("lock")) &&
                                      truthy(r.find("committed")));
        }
        c.check(allObs, "E06-14", "cases-result.json, every pair observed: " + std::to_string(rows.items.size()));
        c.check(mcpCommitted, "E06-15", "MCP principal: the analysis walks read, propose, promote preview and apply to a commit");
        c.check(offLocked, "E06-16", "locks-off pairs add and remove the lock (the analysis walks both lock calls)");

        // n = 400 of the old SIZES edit -> the 300 frozen adjacent locks-on pairs
        std::vector<std::string> adj = pick(f, "adjacent", "on", "cli", 150);
        for (const auto& id : pick(f, "adjacent", "on", "mcp", 150)) adj.push_back(id);
        const std::string ovAdj = overridesFile(work, "adjacent", caseIdsJson(adj));
        e = analyze(exe, "E06", build(work, repo, f, planner, {"n300", adj}).dir, ovAdj);
        res = e.result();
        c.check(str(at(res, "outcome")) == "support" && number(at(res, "primary.p_raw")) < 0.05 && same(at(res, "primary.n"), "300"), "E06-17",
                "US1-1 all commit at n = 300 (every frozen adjacent locks-on pair) -> support: " + e.brief().substr(0, 600));
        e = analyze(exe, "E06", build(work, repo, f, planner, {"fifth", adj, "fifth"}).dir, ovAdj);
        res = e.result();
        c.check(str(at(res, "outcome")) == "contrary" && number(at(res, "primary.estimate")) >= 0.1 && contains(str(at(res, "reason")), "adjacent"),
                "E06-18", "US1-2 a fifth refused -> contrary: " + e.brief().substr(0, 600));
        e = analyze(exe, "E06", build(work, repo, f, planner, {"lose", small, "lose"}).dir, ovSmall);
        res = e.result();
        c.check(str(at(res, "outcome")) == "contrary" && number(at(res, "secondary.lost_accepted_changes.count")) > 0 &&
                    contains(str(at(res, "reason")), "lost"),
                "E06-19", "US2-1 lost concurrent change -> contrary: " + e.brief().substr(0, 600));
        e = analyze(exe, "E06", build(work, repo, f, planner, {"disjoint", small, "disjoint"}).dir, ovSmall);
        res = e.result();
        c.check(str(at(res, "outcome")) == "contrary" && same(at(res, "secondary.disjoint_check.k"), "1"), "E06-20",
                "US2-2 disjoint refusal -> contrary: " + e.brief().substr(0, 600));
        Case miss{"missing", small};
        miss.catalog = {"info", "snapshot"};
        const Built mb = build(work, repo, f, planner, miss);
        e = analyze(exe, "E06", mb.dir, ovSmall);
        res = e.result();
        const std::string idx = mgh::readBytes(mb.dir / "recorded/index.jsonl");
        c.check(str(at(res, "outcome")) == "not_estimable" && std::count(idx.begin(), idx.end(), '\n') == 2 && contains(idx, "\"--help\"") &&
                    truthy(at(res, "coverage")),
                "E06-21", "US1-3 missing commands -> not_estimable after the case set and the catalog only: " + e.brief().substr(0, 400));
        Case crash{"crash", small};
        crash.crashLock = "E06-0003";
        const Built cb = build(work, repo, f, planner, crash);
        e = analyze(exe, "E06", cb.dir, ovSmall);
        res = e.result();
        const JsonValue crows = readJson(cb.dir / "cases-result.json");
        bool excl = false;
        for (const auto& r : crows.items) excl = excl || str(r.find("status")).rfind("excluded", 0) == 0;
        c.check(size(at(e.record(), "exclusions")) == 1 && excl && str(at(res, "outcome")) != "not_estimable" && same(at(res, "primary.n"), "19"),
                "E06-22", "crash excluded, listed and left out of n: " + e.brief().substr(0, 600));
        Case tamper{"tamper", small};
        tamper.tamper = true;
        e = analyze(exe, "E06", build(work, repo, f, planner, tamper).dir, ovSmall);
        res = e.result();
        c.check(str(at(res, "outcome")) == "not_estimable" && contains(str(at(res, "reason")), "differs"), "E06-23",
                "tampered cases.json -> not_estimable: " + e.brief().substr(0, 400));

        // ---- block 3 (row O10, section 5.5): the five refusals and the call-log difference
        for (const auto& [reason, what] : std::vector<std::pair<std::string, int>>{{"recorded.hash_mismatch", 0}, {"recorded.missing", 1},
                                                                                     {"recorded.unlisted", 2}}) {
            const Built b = build(work, repo, f, planner, {"o10-" + reason, small});
            const fs::path call = b.dir / RunFolder::callPath(b.firstHead);
            if (what == 0) mgh::writeBytes(call, "{}");
            else if (what == 1) fs::remove(call);
            else {
                const std::string ix = mgh::readBytes(b.dir / "recorded/index.jsonl");
                std::string kept, l;
                std::istringstream in(ix);
                const std::string tagCall = "\"call\":" + std::to_string(b.firstHead) + ",";
                while (std::getline(in, l))
                    if (!contains(l, tagCall)) kept += l + "\n";
                mgh::writeBytes(b.dir / "recorded/index.jsonl", kept);
            }
            e = analyze(exe, "E06", b.dir, ovSmall);
            c.check(e.code() == 0 && firstTechnicalReason(e) == reason && str(at(e.record(), "technical_failures[0].source")) == "recorded_input",
                    "E06-O10-" + reason, reason + " -> technical failure: " + e.brief().substr(0, 600));
        }
        {
            const Built b = build(work, repo, f, planner, {"o10-no_manifest", small});
            fs::remove(b.dir / "recorded/index.jsonl");
            e = analyze(exe, "E06", b.dir, ovSmall);
            c.check(e.code() == 7 && e.errorCode().rfind("entry.refused.recorded", 0) == 0, "E06-O10-no_manifest",
                    "recorded.no_manifest refuses the analysis: " + e.brief().substr(0, 400));
            const Built o = build(work, repo, f, planner, {"o10-other_run", small});
            std::string st = mgh::readBytes(o.dir / "steps.json");
            st.replace(st.find("\"run_id\":\"r1\""), 13, "\"run_id\":\"r2\"");
            mgh::writeBytes(o.dir / "steps.json", st);
            e = analyze(exe, "E06", o.dir, ovSmall);
            c.check(e.code() == 7 && e.errorCode() == "entry.refused.recorded.other_run", "E06-O10-other_run",
                    "recorded.other_run refused: " + e.brief().substr(0, 400));
        }
        {
            RunFolder rx(work, "o10-calllog");
            rx.ok({"a"}, "{}");
            rx.ok({"b"}, "{}");
            rx.ok({"c"}, "{}");
            rx.ok({"a"}, "{}");
            rx.finish();
            Evidence extra = callLog(exe, rx, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            RunFolder ro(work, "o10-reordered");
            ro.ok({"b"}, "{}");
            ro.ok({"a"}, "{}");
            ro.ok({"c"}, "{}");
            ro.finish();
            Evidence reord = callLog(exe, ro, {expectedCall({"a"}), expectedCall({"b"}), expectedCall({"c"})});
            c.check(str(at(extra.doc, "result.difference.kind")) == "extra" && str(at(reord.doc, "result.difference.kind")) == "reordered",
                    "E06-O10-calls", "planted extra and reordered calls give their record: " + extra.brief() + " | " + reord.brief());
        }

        // ---- block 4 (condition 10): an MCP read answer without revision_token fails naming the key
        {
            Case nt{"cond10-token", small};
            nt.readWithoutToken = "E06-0001";  // a CLI pair: its concurrent change is the MCP principal's
            e = analyze(exe, "E06", build(work, repo, f, planner, nt).dir, ovSmall);
            c.check(e.code() == 5 && e.errorCode() == "entry.validation.missing_key" && contains(e.errorMessage(), "revision_token"), "E06-C10",
                    "a song.read answer without revision_token fails (exit 5) naming the key: " + e.brief().substr(0, 400));
        }
        // ---- block 5 (condition 5): a planted raise gives exit 1 entry.analysis_error with the Python type name
        {
            const std::string raiseOv = overridesFile(work, "e06-raise", "{\"__raise\":\"KeyError\",\"CASE_IDS\":" + strs(small) + "}");
            e = analyze(exe, "E06", ok.dir, raiseOv);
            c.check(e.code() == 1 && e.errorCode() == "entry.analysis_error" && contains(e.errorMessage(), "KeyError"), "E06-C5",
                    "planted raise -> entry.analysis_error KeyError (runner: not_run analysis_error): " + e.brief().substr(0, 400));
        }
        // ---- block 6: the step list imports no network or process module and removes a lock only with the override
        {
            const std::string py = mgh::readBytes(repo / "scripts/experiments/e06/analysis.py");
            const auto names = imports(py);
            std::string banned;
            for (const char* m : {"socket", "subprocess", "urllib", "http", "requests", "asyncio", "ssl",
                                  g_mutate == "e06_offline-inv-1" ? "json" : "ssl"})
                if (names.count(m)) banned += std::string(" ") + m;
            c.check(banned.empty() && names.count("json"), "E06-24", "no network or process module imported:" + banned);
            // Mutation run: `--mutate e06_calls-inv-1` drops the flag from the call, as the old side's mutated oracle does.
            std::string calls = py;
            for (std::size_t at; g_mutate == "e06_calls-inv-1" && (at = calls.find(", \"--allow-lock-override\"]")) != std::string::npos;)
                calls.erase(at, std::string(", \"--allow-lock-override\"").size());
            c.check(contains(calls, "[\"lock\", \"remove\", \"--kind\", \"region\", \"--lock\", str(lock_id), \"--allow-lock-override\"]"), "E06-25",
                    "the step list's lock remove passes --allow-lock-override");
        }
        // ---- block 7: the experiment registration is unchanged (freeze check on the repository)
        const Evidence fz = runEvidence(exe, {"freeze", "check", "--root", repo.string()});
        c.check(fz.code() == 0, "E06-FRZ", "freeze check: " + fz.brief());
    } catch (const std::exception& ex) {
        c.check(false, "E06-EXC", std::string("exception: ") + ex.what());
    }
    // ---- block 8 (T027): the registration pin. scripts/experiments/frozen.json is byte-unchanged (sha256 of its LF
    // form, so a CRLF checkout gives the same hash); a registration change fails here before any run of record.
    try {
        std::string fz = mgh::readBytes(repo / "scripts" / "experiments" / "frozen.json");
        for (std::size_t i = fz.find("\r\n"); i != std::string::npos; i = fz.find("\r\n", i)) fz.erase(i, 1);
        c.check(mgh::sha256Hex(fz) == "114bbf643b63d7b5922b4a37fafb8ed3c270192d780125c323ed65e300f11f77", "E06-B8",
                "frozen.json pinned by sha256 (LF form): " + mgh::sha256Hex(fz));
    } catch (const std::exception& ex) {
        c.check(false, "E06-B8", std::string("frozen.json unreadable: ") + ex.what());
    }
    return c.finish();
}
