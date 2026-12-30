// MG-3595 (design v2 F8, minimum stage): note traces and the source-preserving refresh. Cases:
//   trace   - every note of the fixtures and an inline chart with loops, derive lines, a LAYER, over and mute has a
//             trace with a unique key; repeat ordinals, derived parents and two children of one source told apart; the
//             score is the same with and without traces (FR-001, FR-002, SC-003, SC-006).
//   core    - unchanged refresh with the saved bytes (US1), deltas for the acceptance variants proved by re-application
//             (US2, SC-002, SC-004), one refusal per unrepresentable kind and the source checks (US3), determinism.
//   mcp     - chart.from_score on the bound song workspace equals the core object; bad input is a typed error.
//   cli     - `studio chart from-score` (in process) equals the core and MCP objects on unchanged, delta and refused
//             versions; --revision of an older version (racing revision); usage codes (SC-005).
//   corpus  - development run (not registered): chart_refresh_check corpus <out-dir> <manifest.tsv>...
// Argument 1 is the case, argument 2 the fixture folder (tests/fixtures/chart). Reads only, except the corpus case,
// which writes only into <out-dir>. No provider, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/project.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/mgl/chart_corpus.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/chart_refresh.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::chart;
namespace cp = mg::ws::chartproj;

#define CK(x) do { if (!(x)) { std::printf("chart_refresh_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// Loops, two derive lines from one lane (two children per source note), a LAYER, bends and CC1 marks, over and mute.
const std::string kChart =
    "SONG \"Refresh\"\nTEMPO 100\nMETRE 4/4\nSWING 55\nSEED 7\nLAYER SAX from TPT up=-12\n\n"
    "PAT keys CLAV\nN 1:1:A3:80 9:1:C4,E4:80\n\n"
    "PAT lead TPT\nM A4/ 4 B4~ 4 r 8\n\n"
    "PAT kit KIT\nkick X... x... x... ....\n\n"
    "SECTION \"A\" bars=4\n1-4 keys\n1-4 kit loop\n1-4 EP from CLAV up=12\n1-4 GTL from CLAV up=-12\n2-3 lead\n4 lead over\n4:9-16 mute CLAV\n\n"
    "END OF SONG\n";

struct Fixture {
    std::string name, text;
    Dialect dialect;
};
std::vector<Fixture> fixtures(const fs::path& dir) {
    return {{"inline", kChart, Dialect::Funk},
            {"funk-002", slurp(dir / "funk-002.mgchart"), Dialect::Funk},
            {"industrial-035", slurp(dir / "industrial-035.mgchart"), Dialect::Industrial}};
}

Result<Composition> imported(const std::string& text, Dialect d) {
    auto env = cp::chartEnvelope(text, d, "test-writer");
    if (!env.ok()) return env.error();
    return env.value().score;
}

std::map<StableId, NoteTrace> tracesOf(const std::string& text, Dialect d) {
    ExpandOptions o;
    o.model = "test-writer";
    auto built = compileChart(text, d, o);
    std::map<StableId, NoteTrace> t;
    if (built.ok()) (void)toComposition(built.value().song, built.value().doc, &t);
    return t;
}

int noteCount(const Composition& c) {
    int n = 0;
    for (const auto& t : c.tracks) n += static_cast<int>(t.notes.size());
    return n;
}

int caseTrace(const fs::path& dir) {
    for (const auto& f : fixtures(dir)) {
        auto built = compileChart(f.text, f.dialect);
        if (!built.ok()) std::printf("chart_refresh_check: %s: %s\n", f.name.c_str(), built.error().message.c_str());
        CK(built.ok());
        std::map<StableId, NoteTrace> traces;
        const Composition plain = toComposition(built.value().song, built.value().doc);
        const Composition traced = toComposition(built.value().song, built.value().doc, &traces);
        CK(toJson(plain).dump() == toJson(traced).dump());  // FR-002: the score, motif labels and ids are the same
        CK(static_cast<int>(traces.size()) == noteCount(plain));
        std::set<std::string> keys;
        for (const auto& [id, t] : traces) {
            CK(!t.key.empty() && !t.event.empty() && !t.placement.empty());
            keys.insert(t.key);
        }
        if (keys.size() != traces.size()) std::printf("chart_refresh_check: %s: %zu keys for %zu notes\n", f.name.c_str(), keys.size(), traces.size());
        CK(keys.size() == traces.size());  // SC-003
        CK(writeSmf(built.value().song) == built.value().smf);
    }
    // the inline chart: repeats, derived children and the LAYER
    const auto traces = tracesOf(kChart, Dialect::Funk);
    int repeat1 = 0, layer = 0, written = 0;
    std::map<std::string, std::set<std::string>> childrenOf;
    for (const auto& [id, t] : traces) {
        if (t.derivation.empty()) {
            ++written;
            CK(t.parent.empty() && t.child == -1);
            if (t.repeat == 1) ++repeat1;
        } else {
            CK(!t.parent.empty() && t.child >= 0 && t.key.rfind(t.parent + ">", 0) == 0);
            childrenOf[t.parent].insert(t.key);
            if (t.derivation[0] == 'L') ++layer;
        }
    }
    CK(written > 0 && repeat1 > 0 && layer > 0);  // the kit loop's second pass, the SAX layer
    bool twoChildren = false;
    for (const auto& [p, kids] : childrenOf)
        if (kids.size() >= 2) twoChildren = true;  // EP and GTL from one CLAV note
    CK(twoChildren);
    std::printf("chart_refresh_check trace: OK\n");
    return 0;
}

// ---------------- core ----------------
// Refreshes `edited`, checks it is an exact delta (or unchanged), and that applying it gives `edited`.
Result<cp::RefreshResult> refreshed(const Composition& edited) {
    auto r = cp::refreshFromScore(edited, "rev-x");
    if (!r.ok()) return r;
    const auto again = cp::refreshFromScore(edited, "rev-x");
    if (!again.ok() || cp::refreshJson(again.value()).dump() != cp::refreshJson(r.value()).dump())
        return Result<cp::RefreshResult>::fail("test.nondeterministic", "two refreshes differ");
    return r;
}

std::string verdictOf(const Result<cp::RefreshResult>& r) { return r.ok() ? r.value().verdict : "error:" + r.error().code; }

int caseCore(const fs::path& dir) {
    // US1: unchanged, the saved bytes
    for (const auto& f : fixtures(dir)) {
        auto score = imported(f.text, f.dialect);
        CK(score.ok());
        auto r = refreshed(score.value());
        if (verdictOf(r) != "unchanged") std::printf("chart_refresh_check: %s gave %s %s\n", f.name.c_str(), verdictOf(r).c_str(), r.ok() ? cp::refreshJson(r.value()).dump().substr(0, 600).c_str() : "");
        CK(verdictOf(r) == "unchanged");
        CK(r.value().text == f.text && r.value().sourceSha256 == sha256Hex(f.text));
        CK(r.value().notes.empty() && r.value().controls.empty() && r.value().reproduces);
        CK(r.value().traceCollisions == 0 && r.value().traced == r.value().baseNotes);
        CK(!cp::refreshJson(r.value()).contains("delta"));
    }
    auto baseRes = imported(kChart, Dialect::Funk);
    CK(baseRes.ok());
    const Composition base = baseRes.value();
    const auto traces = tracesOf(kChart, Dialect::Funk);
    const auto traceOf = [&](StableId id) { return traces.at(id); };
    // the lane whose notes come from a written event of one pattern (lane names are the kit's track names)
    const auto laneOfEvent = [&](Composition& c, const std::string& prefix) -> Track* {
        for (auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (traceOf(n.id).derivation.empty() && traceOf(n.id).event.rfind(prefix, 0) == 0) return &t;
        return nullptr;
    };
    // a delta variant: edit a copy, refresh, check verdict, entry count and the proof
    const auto variant = [&](const char* name, const std::function<void(Composition&)>& edit, std::size_t notes, std::size_t controls,
                             const std::function<bool(const cp::RefreshResult&)>& extra) -> int {
        Composition c = base;
        edit(c);
        auto r = refreshed(c);
        if (verdictOf(r) != "delta" || r.value().notes.size() != notes || r.value().controls.size() != controls || !extra(r.value())) {
            std::printf("chart_refresh_check: variant %s gave %s %s\n", name, verdictOf(r).c_str(), r.ok() ? cp::refreshJson(r.value()).dump().substr(0, 900).c_str() : r.error().message.c_str());
            return 1;
        }
        const Composition back = cp::detail::applyDelta(base, r.value());
        for (std::size_t i = 0; i < c.tracks.size(); ++i)
            if (back.tracks[i].controls != c.tracks[i].controls || back.tracks[i].notes.size() != c.tracks[i].notes.size()) {
                std::printf("chart_refresh_check: variant %s does not reproduce lane %zu\n", name, i);
                return 1;
            }
        return r.value().reproduces ? 0 : 1;
    };
    // second repeat only: delete one kick of the loop's second pass
    StableId secondPass = 0;
    for (const auto& t : base.tracks)
        for (const auto& n : t.notes)
            if (secondPass == 0 && traceOf(n.id).repeat == 1 && traceOf(n.id).derivation.empty() && traceOf(n.id).placement.find(".l2.") != std::string::npos) secondPass = n.id;
    CK(secondPass != 0);
    CK(variant("second_repeat", [&](Composition& c) {
        for (auto& t : c.tracks) std::erase_if(t.notes, [&](const Note& n) { return n.id == secondPass; });
    }, 1, 0, [&](const cp::RefreshResult& r) {
        const auto& d = r.notes[0];
        return d.kind == "delete" && d.trace && d.trace->repeat == 1 && d.fanOut >= 4;
    }) == 0);
    // derived child: move one EP note; its trace names the CLAV parent and the derive line
    CK(variant("derived_child", [&](Composition& c) {
        bool done = false;  // the first note made by a section derive line
        for (auto& t : c.tracks)
            for (auto& n : t.notes)
                if (!done && traceOf(n.id).derivation.rfind("s0.d", 0) == 0) n.pitch += 1, done = true;
    }, 1, 0, [&](const cp::RefreshResult& r) {
        const auto& d = r.notes[0];
        return d.kind == "replace" && d.trace && !d.trace->parent.empty() && d.trace->derivation.rfind("s0.d", 0) == 0 && d.fanOut >= 2;
    }) == 0);
    // early insert: one note at tick 0; nothing later moves (no swing or randomness replayed)
    CK(variant("early_insert", [&](Composition& c) {
        Note n;
        n.id = c.allocateId();
        n.start = 0;
        n.duration = 120;
        n.pitch = 40;
        n.velocity = 90;
        c.tracks[0].notes.insert(c.tracks[0].notes.begin(), n);
    }, 1, 0, [](const cp::RefreshResult& r) { return r.notes[0].kind == "insert" && !r.notes[0].trace; }) == 0);
    // short note under 5 ticks
    CK(variant("short_note", [&](Composition& c) {
        Note n;
        n.id = c.allocateId();
        n.start = 960;
        n.duration = 3;
        n.pitch = 64;
        n.velocity = 70;
        c.tracks[0].notes.push_back(n);
    }, 1, 0, [](const cp::RefreshResult& r) { return r.notes[0].after && r.notes[0].after->duration == 3; }) == 0);
    // tied controls: two controller events on one tick, and a changed bend value
    std::string bendLane;
    for (const auto& t : base.tracks)
        for (const auto& c : t.controls)
            if (bendLane.empty() && c.type == ControlType::PitchBend) bendLane = t.name;
    const auto laneNamed = [](Composition& c, const std::string& name) -> Track* {
        for (auto& t : c.tracks)
            if (t.name == name) return &t;
        return nullptr;
    };
    CK(!bendLane.empty());
    CK(variant("tied_controls", [&](Composition& c) {
        Track* t = laneNamed(c, bendLane);
        for (auto& x : t->controls)
            if (x.type == ControlType::PitchBend) {
                x.b += 100;
                break;
            }
        t->controls.insert(t->controls.begin(), {ControlEvent{0, ControlType::ControlChange, 74, 10}, ControlEvent{0, ControlType::ControlChange, 74, 20}});
    }, 0, 3, [](const cp::RefreshResult& r) {
        int inserts = 0;
        for (const auto& c : r.controls) inserts += c.kind == "insert";
        return inserts >= 1;
    }) == 0);
    // over/mute/ring: the over and the mute expand as written (unchanged above); delete one note left after the mute
    CK(variant("mute_region", [&](Composition& c) {
        Track* clav = laneOfEvent(c, "keys#");
        clav->notes.pop_back();
    }, 1, 0, [](const cp::RefreshResult& r) { return r.notes[0].kind == "delete" && r.notes[0].trace; }) == 0);
    // locked lane: the delta still lists the change and the lock is reported, never refused
    CK(variant("locked_lane", [&](Composition& c) {
        Track* clav = laneOfEvent(c, "keys#");
        clav->locked = true;
        clav->notes[0].velocity = 30;
    }, 1, 0, [&](const cp::RefreshResult& r) {
        return r.lockedLanes.size() == 1 && !r.lockChanges.empty();
    }) == 0);
    // non-deciding changes are reported, not refused
    {
        Composition c = base;
        c.tracks[0].muted = !c.tracks[0].muted;
        c.metadata["note"] = "x";
        auto r = refreshed(c);
        CK(verdictOf(r) == "unchanged" && r.value().otherChanges.size() == 2);
    }
    {  // L3: a base note without a trace refuses the refresh with a stable code
        auto r = cp::detail::refreshDroppingOneTrace(base, "rev-x");
        CK(r.ok() && r.value().verdict == "refused" && r.value().refusals[0].code == "chart.refresh.untraced" && r.value().notes.empty());
        CK(r.value().traced + 1 == r.value().baseNotes);
    }
    {  // L2: a section lock is reported in locks.changed, never refused
        Composition c = base;
        c.sections[0].locked = !c.sections[0].locked;
        auto r = refreshed(c);
        CK(verdictOf(r) == "unchanged" && r.value().lockChanges.size() == 1 && r.value().lockChanges[0].rfind("section 0", 0) == 0);
    }
    {  // L1: a motif-label-only edit is reported in other_changes, not in the delta
        Composition c = base;
        c.tracks[0].notes[0].motifId = "relabelled";
        auto r = refreshed(c);
        CK(verdictOf(r) == "unchanged" && r.value().otherChanges.size() == 1 && r.value().otherChanges[0].find("motif label") != std::string::npos);
    }
    // US3: refusals, each naming the first mismatch, no delta
    const auto refused = [&](const char* name, const std::function<void(Composition&)>& edit, const std::string& code) -> int {
        Composition c = base;
        edit(c);
        auto r = refreshed(c);
        const bool ok = verdictOf(r) == "refused" && !r.value().refusals.empty() && r.value().refusals[0].code == code && r.value().notes.empty() &&
                        !cp::refreshJson(r.value()).contains("delta") && (code != "chart.refresh.unrepresentable" || !r.value().mismatch.empty());
        if (!ok) std::printf("chart_refresh_check: refusal %s gave %s %s\n", name, verdictOf(r).c_str(), r.ok() ? cp::refreshJson(r.value()).dump().substr(0, 600).c_str() : "");
        return ok ? 0 : 1;
    };
    const std::string un = "chart.refresh.unrepresentable";
    CK(refused("title", [](Composition& c) { c.title = "Other"; }, un) == 0);
    CK(refused("key", [](Composition& c) { c.key.tonic = (c.key.tonic + 1) % 12; }, un) == 0);
    CK(refused("tempo", [](Composition& c) {
        auto t = c.timeMap.tempos();
        t[0].microsPerQuarter += 1000;
        c.timeMap.setTempos(t);
    }, un) == 0);
    CK(refused("metre", [](Composition& c) {
        auto m = c.timeMap.meters();
        m[0].numerator = 3;
        c.timeMap.setMeters(m);
    }, un) == 0);
    CK(refused("sections", [](Composition& c) { c.sections.push_back(c.sections.back()); }, un) == 0);
    CK(refused("chords", [](Composition& c) { c.chords.push_back(ChordEvent{0, 480, "A", "I", 9, {9, 1, 4}}); }, un) == 0);
    CK(refused("lane_name", [](Composition& c) { c.tracks[1].name = "Renamed"; }, un) == 0);
    CK(refused("lane_count", [](Composition& c) { c.tracks.pop_back(); }, un) == 0);
    {  // MG-2177 FR-007: a changed source route of a lane is named. A chart's lane has no port, and a song stores the port and the
       // channel together or neither (MG-3582), so a channel alone is no route and no difference.
        for (const char* part : {"port and channel", "source track", "channel alone"}) {
            Composition c = base;
            auto& t = c.tracks[1];
            const bool alone = part == std::string("channel alone");
            if (part == std::string("source track")) t.sourceTrack = 3;
            else t.sourceChannel = 9;
            if (part == std::string("port and channel")) t.sourcePort = 0;
            auto r = refreshed(c);
            if (alone) CK(verdictOf(r) == "unchanged");
            else CK(verdictOf(r) == "refused" && r.value().refusals[0].code == un && r.value().mismatch.find("source route changed") != std::string::npos);
        }
    }
    CK(refused("source_mismatch", [](Composition& c) { c.metadata[cp::kSourceShaKey] = std::string(64, '0'); }, "chart.refresh.source_mismatch") == 0);
    CK(refused("timing", [](Composition& c) { c.metadata[cp::kTimingKey] = "mgchart-timing/0"; }, "chart.refresh.timing_version") == 0);
    CK(refused("no_source", [](Composition& c) { c.metadata.erase(cp::kSourceKey); }, "chart.project.no_source") == 0);
    // F1 blocks the kept source: F1's own code and diagnostics
    {
        Composition c = base;
        const std::string bad = "G x... : A1\n" + kChart;
        c.metadata[cp::kSourceKey] = bad;
        c.metadata[cp::kSourceShaKey] = sha256Hex(bad);
        auto r = refreshed(c);
        CK(verdictOf(r) == "refused" && !r.value().refusals.empty());
        const auto check = checkChart(bad, Dialect::Funk);
        CK(!check.accepted && r.value().diagnostics.dump() == checkJson(check)["findings"].dump());
        CK(r.value().refusals[0].code.rfind("chart.refresh.", 0) != 0);
    }
    // a repeated note id cannot bind
    {
        Composition c = base;
        Note dup = c.tracks[0].notes.empty() ? Note{} : c.tracks[0].notes[0];
        for (auto& t : c.tracks)
            if (!t.notes.empty() && &t != &c.tracks[0]) {
                dup = t.notes[0];
                break;
            }
        c.tracks[0].notes.push_back(dup);
        auto r = refreshed(c);
        CK(verdictOf(r) == "refused" && r.value().refusals[0].code == "chart.refresh.not_reproduced");
    }
    std::printf("chart_refresh_check core: OK\n");
    return 0;
}

// ---------------- surfaces ----------------
const mcp::ToolRegistry& registry() {
    static const mcp::ToolRegistry r = mcp::builtinRegistry();
    return r;
}

Json callTool(const Json& args, bool* isError, ws::WorkspaceService* song) {
    mcp::ToolContext ctx;
    ctx.songWorkspace = song;
    const auto out = registry().call("chart.from_score", args, ctx);
    *isError = !out || out->isError;
    return out ? out->structured : Json();
}

Status commitScore(ws::WorkspaceService& svc, Composition score) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return head.error();
    auto env = ws::envelopeFromScore(std::move(score));
    if (!env.ok()) return env.error();
    ws::ChangeRequest req;
    req.branch = "main";
    req.baseToken = head.value().token.str();
    req.proposed = std::move(env).take();
    req.kind = ws::ChangeKind::ManualEdit;
    req.reason = "person edit";
    req.scope = "song";
    auto c = svc.commit(req, ws::Actor::user());
    if (!c.ok()) return c.error();
    return okStatus();
}

std::string coreJson(ws::WorkspaceService& svc, const std::string& revision = {}) {
    auto snap = revision.empty() ? svc.snapshot("main") : svc.snapshotAt(revision);
    return cp::refreshJson(cp::refreshFromScore(snap.value().envelope.score, snap.value().revision.id.str()).value()).dump();
}

int caseMcp(const fs::path&) {
    const mcp::ToolSpec* spec = registry().find("chart.from_score");
    CK(spec && spec->sideEffect == mcp::SideEffect::ReadOnly);
    CK(!spec->inputSchema["properties"].contains("path") && !spec->inputSchema["properties"].contains("text"));
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Refresh Check");
    CK(created.ok());
    auto svc = std::move(created).take();
    CK(cp::importChart(svc, "main", kChart, Dialect::Funk, "test-writer", ws::Actor::user()).ok());
    const std::string id = svc.snapshot("main").value().workspace.str();
    Json a = Json::object();
    a["project_id"] = Json(id);
    bool err = true;
    Json j = callTool(a, &err, &svc);
    CK(!err && j.dump() == coreJson(svc) && j["verdict"].asString() == "unchanged");
    Composition edited = svc.snapshot("main").value().envelope.score;
    edited.tracks[0].notes.erase(edited.tracks[0].notes.begin());
    const auto st = commitScore(svc, edited);
    if (!st.ok()) std::printf("chart_refresh_check: commit: %s %s\n", st.error().code.c_str(), st.error().message.c_str());
    CK(st.ok());
    j = callTool(a, &err, &svc);
    CK(!err && j.dump() == coreJson(svc) && j["verdict"].asString() == "delta");
    a["project_id"] = Json("w_not_this_one");
    callTool(a, &err, &svc);
    CK(err);
    a["project_id"] = Json(id);
    callTool(a, &err, nullptr);
    CK(err);
    callTool(Json::object(), &err, &svc);
    CK(err);
    std::printf("chart_refresh_check mcp: OK\n");
    return 0;
}

struct RunOut {
    int code = -1;
    Json env;
};
struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    studio::Host host() {
        studio::Host h;
        h.program = "chart_refresh_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> Result<studio::ProjectAccess> {
            studio::ProjectAccess acc;
            acc.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return acc;
        };
        return h;
    }
};
RunOut runStudio(TestProject& p, std::vector<std::string> args) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = studio::run(args, p.host(), out, err, in);
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

int caseCli(const fs::path&) {
    TestProject proj;
    auto created = ws::WorkspaceService::create(*proj.store, "Refresh Check");
    CK(created.ok());
    auto svc = std::move(created).take();
    CK(cp::importChart(svc, "main", kChart, Dialect::Funk, "test-writer", ws::Actor::user()).ok());
    const std::string first = svc.snapshot("main").value().revision.id.str();
    const std::vector<std::string> base = {"studio", "chart", "from-score", "--project", "proj", "--json"};
    bool err = true;
    Json a = Json::object();
    a["project_id"] = Json(svc.snapshot("main").value().workspace.str());
    RunOut r = runStudio(proj, base);
    if (r.code != 0 || r.env["result"].dump() != coreJson(svc)) std::printf("chart_refresh_check: cli gave %d %s\n  core %s\n", r.code, r.env.dump().substr(0, 700).c_str(), coreJson(svc).substr(0, 300).c_str());
    if (r.env["result"]["verdict"].asString() != "unchanged") std::printf("chart_refresh_check: cli verdict %s\n", r.env["result"].dump().substr(0, 1500).c_str());
    CK(r.code == 0 && r.env["result"].dump() == coreJson(svc) && r.env["result"]["verdict"].asString() == "unchanged");
    CK(callTool(a, &err, &svc).dump() == r.env["result"].dump() && !err);
    // a person's edit, then the racing revision: the older revision still answers for itself
    Composition edited = svc.snapshot("main").value().envelope.score;
    edited.tracks[0].notes.erase(edited.tracks[0].notes.begin());
    CK(commitScore(svc, edited).ok());
    r = runStudio(proj, base);
    CK(r.code == 0 && r.env["result"].dump() == coreJson(svc) && r.env["result"]["verdict"].asString() == "delta");
    CK(callTool(a, &err, &svc).dump() == r.env["result"].dump() && !err);
    auto older = base;
    older.insert(older.end(), {"--revision", first});
    r = runStudio(proj, older);
    CK(r.code == 0 && r.env["result"]["verdict"].asString() == "unchanged" && r.env["result"]["revision"].asString() == first);
    CK(r.env["result"].dump() == coreJson(svc, first));
    // a refused version (the tempo changed) still exits 0
    Composition retimed = svc.snapshot("main").value().envelope.score;
    auto tempos = retimed.timeMap.tempos();
    tempos[0].microsPerQuarter += 500;
    retimed.timeMap.setTempos(tempos);
    CK(commitScore(svc, retimed).ok());
    r = runStudio(proj, base);
    CK(r.code == 0 && r.env["result"]["verdict"].asString() == "refused" && r.env["result"].dump() == coreJson(svc));
    CK(callTool(a, &err, &svc).dump() == r.env["result"].dump() && !err);
    // usage: both --branch and --revision; a malformed revision id
    auto both = older;
    both.insert(both.end(), {"--branch", "main"});
    r = runStudio(proj, both);
    CK(r.code == 2 && r.env["error"]["code"].asString() == "studio.usage.snapshot");
    auto malformed = base;
    malformed.insert(malformed.end(), {"--revision", "not-a-revision"});
    r = runStudio(proj, malformed);
    if (r.code != 2) std::printf("chart_refresh_check: malformed revision gave %d %s\n", r.code, r.env.dump().c_str());
    CK(r.code == 2);
    std::printf("chart_refresh_check cli: OK\n");
    return 0;
}

// Development run over the delivered corpus (not a registered test): an unedited refresh and a planted edit per song
// (one deleted, one moved and one inserted note, one changed control). Refusals stay in the denominator.
int caseCorpus(const fs::path& outDir, const std::vector<std::string>& manifests) {
    std::vector<CorpusManifestRow> rows;
    for (const auto& m : manifests) {
        auto part = readCorpusManifest(m);
        if (!part.ok()) return std::printf("chart_refresh_check: FAIL manifest %s: %s\n", m.c_str(), part.error().message.c_str()), 1;
        for (auto& r : part.value()) rows.push_back(std::move(r));
    }
    fs::create_directories(outDir);
    std::ofstream table(outDir / "refresh.tsv", std::ios::binary);
    table << "id\tdialect\timport\tunchanged_verdict\tbytes_kept\tplanted_verdict\tplanted_notes\tplanted_controls\treproduced\ttraced\tnotes\tcollisions\tcode\tms\n";
    struct Totals {
        int songs = 0, imported = 0, unchanged = 0, bytesKept = 0, deltaReproduced = 0, refused = 0, collisions = 0;
        std::map<std::string, int> codes;
    };
    std::map<std::string, Totals> totals;
    double slowest = 0;
    std::string slowestId;
    for (const auto& row : rows) {
        const auto d = dialectFromName(row.row.dialect);
        if (!d) continue;
        Totals& T = totals[row.row.dialect];
        ++T.songs;
        const std::string text = slurp(fs::path(row.row.effectiveSource));
        auto env = cp::chartEnvelope(text, *d, "corpus-writer");
        if (!env.ok()) {
            ++T.refused;
            ++T.codes["import:" + env.error().code];
            table << row.row.id << '\t' << row.row.dialect << "\tfailed\t\t\t\t\t\t\t\t\t\t" << env.error().code << "\t\n";
            continue;
        }
        ++T.imported;
        const Composition base = env.value().score;
        const auto t0 = std::chrono::steady_clock::now();
        auto r0 = cp::refreshFromScore(base, "corpus");
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (ms > slowest) slowest = ms, slowestId = row.row.id;
        const std::string v0 = r0.ok() ? r0.value().verdict : "error";
        const bool kept = r0.ok() && r0.value().text == text;
        std::string code = r0.ok() && !r0.value().refusals.empty() ? r0.value().refusals[0].code : (r0.ok() ? "" : r0.error().code);
        if (v0 == "unchanged") ++T.unchanged;
        if (kept) ++T.bytesKept;
        if (v0 == "refused" || v0 == "error") ++T.refused, ++T.codes["unedited:" + code];
        if (r0.ok()) T.collisions += r0.value().traceCollisions;
        // planted edit
        Composition c = base;
        int deleted = 0, moved = 0, added = 0, ctl = 0;
        for (auto& t : c.tracks) {
            if (t.notes.size() >= 2 && !deleted) t.notes.erase(t.notes.begin()), deleted = 1;
            else if (!t.notes.empty() && !moved) t.notes.back().start += 7, moved = 1;
            if (!t.controls.empty() && !ctl) t.controls.back().b = t.controls.back().b == 0 ? 1 : 0, ctl = 1;
        }
        if (!c.tracks.empty()) {
            Note n;
            n.id = c.allocateId();
            n.start = 0;
            n.duration = 3;
            n.pitch = 60;
            n.velocity = 64;
            c.tracks.back().notes.push_back(n);
            added = 1;
        }
        auto r1 = cp::refreshFromScore(c, "corpus");
        const std::string v1 = r1.ok() ? r1.value().verdict : "error";
        bool reproduced = false;
        if (v1 == "delta") {
            const Composition back = cp::detail::applyDelta(base, r1.value());
            reproduced = r1.value().reproduces && back.tracks.size() == c.tracks.size();
            for (std::size_t i = 0; reproduced && i < c.tracks.size(); ++i) reproduced = back.tracks[i].controls == c.tracks[i].controls && back.tracks[i].notes.size() == c.tracks[i].notes.size();
            if (reproduced) ++T.deltaReproduced;
        } else if (v0 == "unchanged") {
            ++T.codes["planted:" + (r1.ok() && !r1.value().refusals.empty() ? r1.value().refusals[0].code : v1)];
        }
        table << row.row.id << '\t' << row.row.dialect << "\tok\t" << v0 << '\t' << (kept ? 1 : 0) << '\t' << v1 << '\t'
              << (r1.ok() ? r1.value().notes.size() : 0) << '\t' << (r1.ok() ? r1.value().controls.size() : 0) << '\t' << (reproduced ? 1 : 0) << '\t'
              << (r0.ok() ? r0.value().traced : 0) << '\t' << (r0.ok() ? r0.value().baseNotes : 0) << '\t' << (r0.ok() ? r0.value().traceCollisions : 0) << '\t' << code
              << '\t' << ms << '\n';
        (void)added;
    }
    Totals all;
    for (const auto& [dialect, T] : totals) {
        std::printf("chart_refresh_check corpus %s: songs %d imported %d unchanged %d bytes_kept %d planted_reproduced %d refused %d collisions %d\n", dialect.c_str(),
                    T.songs, T.imported, T.unchanged, T.bytesKept, T.deltaReproduced, T.refused, T.collisions);
        for (const auto& [c, n] : T.codes) std::printf("  %s %d\n", c.c_str(), n);
        all.songs += T.songs, all.imported += T.imported, all.unchanged += T.unchanged, all.bytesKept += T.bytesKept, all.deltaReproduced += T.deltaReproduced,
            all.refused += T.refused, all.collisions += T.collisions;
    }
    std::printf("chart_refresh_check corpus total: songs %d imported %d unchanged %d bytes_kept %d planted_reproduced %d refused %d collisions %d\n", all.songs,
                all.imported, all.unchanged, all.bytesKept, all.deltaReproduced, all.refused, all.collisions);
    std::printf("chart_refresh_check corpus: slowest %s %.1f ms\n", slowestId.c_str(), slowest);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(chart_refresh_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("chart_refresh_check: FAIL usage: chart_refresh_check trace|core|mcp|cli <fixture-dir> | corpus <out-dir> <manifest>...\n");
        return 1;
    }
    const std::string c = argv[1];
    if (c == "trace") return caseTrace(fs::path(argv[2]));
    if (c == "core") return caseCore(fs::path(argv[2]));
    if (c == "mcp") return caseMcp(fs::path(argv[2]));
    if (c == "cli") return caseCli(fs::path(argv[2]));
    if (c == "corpus") {
        std::vector<std::string> manifests;
        for (int i = 3; i < argc; ++i) manifests.emplace_back(argv[i]);
        return caseCorpus(fs::path(argv[2]), manifests);
    }
    std::printf("chart_refresh_check: FAIL unknown case %s\n", c.c_str());
    return 1;
}
