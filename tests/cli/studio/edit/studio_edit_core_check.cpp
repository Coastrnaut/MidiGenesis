// MG-689 (R6-067) core.r6_studio_edit_ops and core.r6_studio_locks: Qt-free checks of `studio edit apply` and `studio
// lock add|remove|list` on in-memory song workspaces (MemoryWorkspaceStore; a test host maps a project name to a fixture
// built deterministically with a fixed clock and seeded ids, so a dry run and a second copy are identical).
// Mode `ops`: each op type alone changes exactly its target notes (diff by note id) and `changed` lists them; locked
// track, note, section and region refuse with 7 naming the lock and write nothing; stale and missing base revisions
// refuse; the CLI version equals the document bridge's edit of the same piano-roll edits on an identical copy (content
// and score hash); file bounds and op errors; dry run; the docs schema equals the embedded one.
// Mode `locks`: add, list and remove each lock kind (lock_change versions), the lock-override rule, refusals.
// Mode `mg2662` (MG-2662, residual of MG-689): case `routes` runs fixed invalid examples (pitch out of range, unknown note,
// locked track) through the CLI and the studio piano-roll edit path on identical copies: both refuse with the mapped code
// and neither copy changes; schema-breaking files are refused by running validation. Case `sibling` seeds a look-alike
// note (same track, start, length, pitch, velocity; other id): remove and modify by id change exactly the target, the
// sibling, untouched notes, tracks and sections keep their identity, and a stale base is refused. AC-3/AC-4 (exact
// targeted deletion, precisely changed ids, lock names, stale base, golden equality) are proven by mode `ops`
// (core.r6_studio_edit_ops), mode `locks` (core.r6_studio_locks) and cli.r6_studio_edit on the real executable.
// Offline: no provider, no network. Prints "r6_studio_edit_check: OK".
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/arrange/region_locks.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
using mg::StableId;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__);      \
        }                                                                                          \
    } while (0)

fs::path g_tmp;

std::string writeTemp(const std::string& name, const std::string& text) {
    const fs::path p = g_tmp / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

// ---------------- fixtures ----------------
// Two tracks (Lead: 8 notes, one per bar, odd bars 37 ticks late; Bass: 8 notes), sections verse (bars 0-3) and
// chorus (bars 4-7), two chords. Variants lock one unit through a person's lock_change.
enum class Fixture { Plain, TrackLocked, NoteLocked, SectionLocked, RegionLocked, TwoChoruses };

mg::Composition song() {
    mg::Composition c;
    for (int i = 0; i < 2; ++i) {
        mg::Section s;
        s.label = i == 0 ? "verse" : "chorus";
        s.type = s.label;
        s.startBar = i * 4;
        s.bars = 4;
        c.sections.push_back(s);
    }
    for (int i = 0; i < 2; ++i) {
        mg::ChordEvent ch;
        ch.start = i * 4 * 1920;
        ch.duration = 4 * 1920;
        ch.symbol = i == 0 ? "C" : "G";
        ch.root = i == 0 ? 0 : 7;
        ch.pitchClasses = i == 0 ? std::vector<int>{0, 4, 7} : std::vector<int>{7, 11, 2};
        c.chords.push_back(ch);
    }
    for (int k = 0; k < 2; ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Lead" : "Bass";
        for (int bar = 0; bar < 8; ++bar) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = bar * 1920 + (k == 0 && bar % 2 ? 37 : 0);
            n.duration = 960;
            n.pitch = (k == 0 ? 64 : 40) + bar;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

StableId noteId(const mg::Composition& c, const std::string& track, int bar) {
    for (const auto& t : c.tracks)
        if (t.name == track) return t.notes[static_cast<std::size_t>(bar)].id;
    return 0;
}
StableId trackId(const mg::Composition& c, const std::string& track) {
    for (const auto& t : c.tracks)
        if (t.name == track) return t.id;
    return 0;
}

struct Seeded {
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    std::uint64_t state = 0x6899;
};

bool commitAsPerson(WorkspaceService& svc, mg::Composition score) {
    auto bridge = DocumentBridge::attach(svc, "main");
    if (!bridge.ok()) return false;
    auto c = bridge->edit(std::move(score), "fixture");
    if (!c.ok()) std::printf("fixture commit refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    return c.ok();
}

std::shared_ptr<MemoryWorkspaceStore> build(Fixture f) {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto seeded = std::make_shared<Seeded>();
    IdGenerator ids([seeded] { return seeded->ms += 7; },
                    [seeded](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            seeded->state = seeded->state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(seeded->state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [seeded] { return UtcTime{seeded->ms += 11}; };
    auto svc = WorkspaceService::create(*store, "R6 edit song", ids, clock);
    if (!svc.ok()) return {};
    mg::Composition c = song();
    if (!commitAsPerson(svc.value(), c)) return {};
    switch (f) {
        case Fixture::Plain: break;
        case Fixture::TrackLocked:
            for (auto& t : c.tracks)
                if (t.name == "Bass") t.locked = true;
            break;
        case Fixture::NoteLocked: c.tracks[0].notes[0].locked = true; break;
        case Fixture::SectionLocked: c.sections[1].locked = true; break;
        case Fixture::TwoChoruses: c.sections[0].label = "chorus"; break;
        case Fixture::RegionLocked: {
            mg::arrange::RegionLockRequest r;
            r.scope = mg::arrange::RegionScope::Range;
            r.startBar = 2;
            r.endBar = 4;
            r.reason = "approved bridge";
            if (!mg::arrange::addRegionLock(c, r).ok()) return {};
            break;
        }
    }
    if (f != Fixture::Plain && !commitAsPerson(svc.value(), c)) return {};
    return store;
}

// ---------------- host ----------------
std::map<std::string, Fixture> g_kinds;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

st::Host testHost() {
    st::Host h;
    h.program = "r6_studio_edit_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_kinds.find(dir);
        if (k == g_kinds.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? build(k->second) : g_stores[dir];  // a dry run gets a copy, never the project itself
        if (!a.store) return mg::Error{"ws.cli.not_found", "fixture not built"};
        return a;
    };
    return h;
}

void project(const std::string& name, Fixture f) {
    g_kinds[name] = f;
    g_stores[name] = build(f);
    EXPECT(g_stores[name] != nullptr, "fixture built: " + name);
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
};

RunOut studio(std::vector<std::string> words, const std::string& projectName, std::vector<std::string> opts = {}) {
    std::vector<std::string> args = {"studio"};
    for (auto& w : words) args.push_back(w);
    for (auto& o : opts) args.push_back(o);
    args.push_back("--project");
    args.push_back(projectName);
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

std::string code(const RunOut& r) { return r.env["error"]["code"].asString(); }
std::string message(const RunOut& r) { return r.env["error"]["message"].asString(); }
std::string why(const RunOut& r) { return " exit " + std::to_string(r.code) + " " + r.out.substr(0, 1200) + " " + r.err.substr(0, 200); }

std::string stateOf(const std::string& projectName) {
    if (!g_stores[projectName]) return "no store";
    auto rd = g_stores[projectName]->read();
    if (!rd.ok()) return "unreadable";
    std::string out;
    for (const auto& b : rd.value()->branches().value()) out += b.name + "=" + (b.head ? b.head->str() : std::string("-")) + ";";
    out += "seq=" + std::to_string(rd.value()->maxSequence().value());
    out += ";events=" + std::to_string(rd.value()->events(100000).value().size());
    return out;
}

Snapshot headOf(const std::string& projectName) {
    if (!g_stores[projectName]) return {};
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return {};
    auto s = svc->snapshot("main");
    return s.ok() ? s.value() : Snapshot{};
}

std::string operationOf(const std::string& projectName, const std::string& revision) {
    auto svc = WorkspaceService::open(*g_stores[projectName]);
    if (!svc.ok()) return {};
    auto m = svc->revisionMetadata(revision);
    return m.ok() ? m->operation : std::string();
}

// Note ids whose note differs (or exists on one side only) between two scores.
std::set<StableId> diffIds(const mg::Composition& a, const mg::Composition& b) {
    std::map<StableId, mg::Note> na, nb;
    for (const auto& t : a.tracks)
        for (const auto& n : t.notes) na[n.id] = n;
    for (const auto& t : b.tracks)
        for (const auto& n : t.notes) nb[n.id] = n;
    std::set<StableId> out;
    for (const auto& [id, n] : na)
        if (!nb.count(id) || !(nb[id] == n)) out.insert(id);
    for (const auto& [id, n] : nb)
        if (!na.count(id)) out.insert(id);
    return out;
}

std::set<StableId> idsOf(const Json& a) {
    std::set<StableId> out;
    for (const auto& v : a.asArray()) out.insert(static_cast<StableId>(v.asInt()));
    return out;
}

std::string n(StableId id) { return std::to_string(id); }

// Applies an op file to a fresh project of `f` against its head.
RunOut applyOps(const std::string& proj, Fixture f, const std::string& file, const std::string& ops, std::vector<std::string> extra = {}) {
    project(proj, f);
    const std::string path = writeTemp(file, ops);
    std::vector<std::string> opts = {"--ops", path, "--base-revision", headOf(proj).revision.id.str()};
    for (auto& e : extra) opts.push_back(e);
    return studio({"edit", "apply"}, proj, opts);
}

// ---------------- mode ops ----------------
void eachOpOnlyTargets() {
    const mg::Composition s = song();
    const StableId lead = trackId(s, "Lead");
    struct Case {
        const char* name;
        std::string ops;
        std::set<StableId> targets;  // empty: one added note expected
        const char* list;            // which changed list holds the targets
    };
    const std::vector<Case> cases = {
        {"add", "[{\"op\":\"add\",\"track\":" + n(lead) + ",\"start\":480,\"duration\":240,\"pitch\":76,\"velocity\":70}]", {}, "added"},
        {"remove", "[{\"op\":\"remove\",\"notes\":[" + n(noteId(s, "Lead", 2)) + "]}]", {noteId(s, "Lead", 2)}, "removed"},
        {"modify", "[{\"op\":\"modify\",\"note\":" + n(noteId(s, "Bass", 3)) + ",\"pitch\":47,\"velocity\":50,\"duration\":480}]",
         {noteId(s, "Bass", 3)}, "modified"},
        {"move", "[{\"op\":\"move\",\"notes\":[" + n(noteId(s, "Lead", 4)) + "," + n(noteId(s, "Bass", 4)) + "],\"delta_ticks\":240,\"delta_pitch\":-2}]",
         {noteId(s, "Lead", 4), noteId(s, "Bass", 4)}, "modified"},
        {"quantize", "[{\"op\":\"quantize\",\"notes\":[" + n(noteId(s, "Lead", 0)) + "," + n(noteId(s, "Lead", 1)) + "," + n(noteId(s, "Lead", 3)) + "],\"division\":16}]",
         {noteId(s, "Lead", 1), noteId(s, "Lead", 3)}, "modified"},  // bar 0 is on the grid already
        {"transpose", "[{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Bass", 6)) + "],\"semitones\":12}]", {noteId(s, "Bass", 6)}, "modified"},
    };
    for (const auto& c : cases) {
        const std::string proj = std::string("op-") + c.name;
        const Snapshot before = (project(proj, Fixture::Plain), headOf(proj));
        const std::string path = writeTemp(std::string(c.name) + ".json", c.ops);
        auto r = studio({"edit", "apply"}, proj, {"--ops", path, "--base-revision", before.revision.id.str()});
        EXPECT(r.code == 0, std::string("apply ") + c.name + why(r));
        if (r.code != 0) continue;
        const Snapshot after = headOf(proj);
        EXPECT(after.revision.sequence == before.revision.sequence + 1, std::string("one version ") + c.name);
        EXPECT(operationOf(proj, after.revision.id.str()) == "manual_edit", std::string("manual_edit ") + c.name);
        const auto diff = diffIds(before.envelope.score, after.envelope.score);
        const Json& changed = r.env["result"]["changed"];
        std::set<StableId> listed = idsOf(changed["added"]);
        for (const auto& id : idsOf(changed["removed"])) listed.insert(id);
        for (const auto& id : idsOf(changed["modified"])) listed.insert(id);
        EXPECT(listed == diff, std::string("changed ids == diff ") + c.name);
        if (c.targets.empty()) {
            EXPECT(diff.size() == 1 && changed["added"].size() == 1, std::string("one note added ") + c.name);
        } else {
            EXPECT(diff == c.targets, std::string("only the targets changed ") + c.name);
            EXPECT(idsOf(changed[c.list]) == c.targets, std::string("listed as ") + c.list + " " + c.name);
        }
        EXPECT(r.env["result"]["content_hash"].asString() == after.revision.envelopeHash, "content hash reported");
        EXPECT(r.env["result"]["file"].asString() == std::string(c.name) + ".json", "file name only");
    }
}

void lockedUnits() {
    const mg::Composition s = song();
    struct Case {
        const char* name;
        Fixture f;
        std::string ops;
        std::string named;
    };
    const std::vector<Case> cases = {
        {"track", Fixture::TrackLocked, "[{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Bass", 1)) + "],\"semitones\":1}]", "Bass"},
        {"note", Fixture::NoteLocked, "[{\"op\":\"modify\",\"note\":" + n(noteId(s, "Lead", 0)) + ",\"velocity\":20}]", n(noteId(s, "Lead", 0))},
        {"section", Fixture::SectionLocked, "[{\"op\":\"move\",\"notes\":[" + n(noteId(s, "Lead", 5)) + "],\"delta_pitch\":1}]", "chorus"},
        {"region", Fixture::RegionLocked, "[{\"op\":\"remove\",\"notes\":[" + n(noteId(s, "Bass", 2)) + "]}]", "rl1"},
    };
    for (const auto& c : cases) {
        const std::string proj = std::string("locked-") + c.name;
        project(proj, c.f);
        const std::string s0 = stateOf(proj);
        auto r = studio({"edit", "apply"}, proj, {"--ops", writeTemp(std::string("locked-") + c.name + ".json", c.ops), "--base-revision",
                                                  headOf(proj).revision.id.str()});
        EXPECT(r.code == 7 && code(r) == "ws.service.locked", std::string("locked ") + c.name + why(r));
        EXPECT(message(r).find(c.named) != std::string::npos, std::string("the lock is named: ") + c.name + why(r));
        EXPECT(stateOf(proj) == s0, std::string("nothing written ") + c.name);
    }
    // An op beside the locked unit applies.
    auto ok = applyOps("locked-beside", Fixture::TrackLocked, "beside.json",
                       "[{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Lead", 1)) + "],\"semitones\":1}]");
    EXPECT(ok.code == 0, "an op beside a locked track applies" + why(ok));
}

void baseRevision() {
    const mg::Composition s = song();
    project("base", Fixture::Plain);
    const std::string ops = writeTemp("base.json", "[{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Lead", 1)) + "],\"semitones\":1}]");
    const std::string s0 = stateOf("base");
    auto missing = studio({"edit", "apply"}, "base", {"--ops", ops});
    EXPECT(missing.code == 2 && code(missing) == "studio.usage.base_revision", "missing base" + why(missing));
    EXPECT(stateOf("base") == s0, "missing base writes nothing");
    const std::string old = headOf("base").revision.id.str();
    auto first = studio({"edit", "apply"}, "base", {"--ops", ops, "--base-revision", old});
    EXPECT(first.code == 0, "apply on head" + why(first));
    const std::string s1 = stateOf("base");
    auto stale = studio({"edit", "apply"}, "base", {"--ops", ops, "--base-revision", old});
    EXPECT(stale.code == 7 && code(stale) == "ws.service.stale", "stale base" + why(stale));
    EXPECT(stateOf("base") == s1, "stale base writes nothing");
}

void equalsStudioPath() {
    const mg::Composition s = song();
    const StableId lead = trackId(s, "Lead");
    const std::string file = "mixed.json";
    const std::string ops = "[{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Lead", 2)) + "],\"semitones\":2}," +
                            "{\"op\":\"move\",\"notes\":[" + n(noteId(s, "Bass", 5)) + "],\"delta_ticks\":120}," +
                            "{\"op\":\"remove\",\"notes\":[" + n(noteId(s, "Bass", 7)) + "]}," +
                            "{\"op\":\"add\",\"track\":" + n(lead) + ",\"start\":960,\"duration\":480,\"pitch\":79}]";
    auto r = applyOps("golden-cli", Fixture::Plain, file, ops);
    EXPECT(r.code == 0, "mixed op file" + why(r));
    EXPECT(r.env["result"]["ops"].asInt() == 4 && r.env["result"]["summary"].size() == 4, "four ops reported");
    // The studio path on an identical copy: the same piano-roll edits, one gesture of the person through the bridge.
    project("golden-studio", Fixture::Plain);
    auto svc = WorkspaceService::open(*g_stores["golden-studio"]);
    auto bridge = DocumentBridge::attach(svc.value(), "main");
    EXPECT(bridge.ok(), "bridge");
    if (!bridge.ok() || r.code != 0) return;
    mg::Composition c = bridge->score();
    mg::roll::EditScope scope;
    scope.mode = mg::roll::EditMode::MultiTrack;
    for (const auto& t : c.tracks) scope.tracks.push_back(t.id);
    std::sort(scope.tracks.begin(), scope.tracks.end());
    auto edit = [&](mg::roll::NoteEdit e) {
        e.scopeToken = scope.token();
        auto st = mg::roll::applyEdit(c, e, scope);
        EXPECT(st.ok(), "studio edit " + (st.ok() ? std::string() : st.error().message));
    };
    mg::roll::NoteEdit t;
    t.kind = mg::roll::EditKind::Move;
    t.targets = {{noteId(s, "Lead", 2), lead}};
    t.deltaPitch = 2;
    edit(t);
    mg::roll::NoteEdit m;
    m.kind = mg::roll::EditKind::Move;
    m.targets = {{noteId(s, "Bass", 5), trackId(s, "Bass")}};
    m.deltaTick = 120;
    edit(m);
    mg::roll::NoteEdit d;
    d.kind = mg::roll::EditKind::Delete;
    d.targets = {{noteId(s, "Bass", 7), trackId(s, "Bass")}};
    edit(d);
    mg::roll::NoteEdit a;
    a.kind = mg::roll::EditKind::Create;
    a.creations = {mg::roll::NewNote{lead, 960, 480, 79, 100}};
    edit(a);
    auto committed = bridge->edit(c, "edit apply --ops " + file + " (studio cli)");
    EXPECT(committed.ok(), "studio path commit");
    const Snapshot cli = headOf("golden-cli"), gui = headOf("golden-studio");
    EXPECT(cli.revision.envelopeHash == gui.revision.envelopeHash, "same content hash as the studio edit path");
    EXPECT(cli.revision.scoreHash == gui.revision.scoreHash, "same score hash as the studio edit path");
}

void boundsAndFiles() {
    const mg::Composition s = song();
    const std::string one = "{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Lead", 1)) + "],\"semitones\":1}";
    std::string many = "[";
    for (int i = 0; i < 513; ++i) many += (i ? "," : "") + one;
    many += "]";
    project("bounds", Fixture::Plain);
    const std::string base = headOf("bounds").revision.id.str();
    const std::string s0 = stateOf("bounds");
    struct Case {
        const char* name;
        std::string path;
        int exit;
        const char* code;
        const char* says;
    };
    const std::vector<Case> cases = {
        {"513 ops", writeTemp("many.json", many), 5, "studio.validation.ops", "512"},
        {"empty", writeTemp("empty.json", "[]"), 5, "studio.validation.ops", "no op"},
        {"not json", writeTemp("bad.json", "[{\"op\":"), 4, "studio.parse.ops", "not JSON"},
        {"missing", mg::pathToUtf8(g_tmp / "no-such-ops.json"), 3, "studio.io.ops", "cannot read"},
        {"over 1 MiB", writeTemp("big.json", std::string(1024 * 1024 + 1, ' ')), 2, "studio.usage.ops", "1 MiB"},
        {"unknown note", writeTemp("unknown.json", "[{\"op\":\"remove\",\"notes\":[99999]}]"), 5, "studio.validation.ops", "99999"},
        {"unused field", writeTemp("field.json", "[{\"op\":\"remove\",\"notes\":[" + n(noteId(s, "Lead", 1)) + "],\"pitch\":3}]"), 5,
         "studio.validation.ops", "pitch"},
        {"unknown op", writeTemp("op.json", "[{\"op\":\"stretch\",\"notes\":[1]}]"), 5, "studio.validation.ops", "schema"},
        {"pitch range", writeTemp("range.json", "[{\"op\":\"modify\",\"note\":" + n(noteId(s, "Lead", 1)) + ",\"pitch\":200}]"), 5,
         "studio.validation.ops", "schema"},
        {"no-op move", writeTemp("noop.json", "[{\"op\":\"move\",\"notes\":[" + n(noteId(s, "Lead", 1)) + "],\"delta_ticks\":0}]"), 5,
         "studio.validation.ops", "op 1"},
        {"no-op modify", writeTemp("noop2.json", "[{\"op\":\"modify\",\"note\":" + n(noteId(s, "Lead", 1)) + ",\"velocity\":90}]"), 5,
         "studio.validation.ops", "changes nothing"},
        {"second op fails", writeTemp("second.json", "[" + one + ",{\"op\":\"remove\",\"notes\":[99999]}]"), 5, "studio.validation.ops", "op 2"},
    };
    for (const auto& c : cases) {
        auto r = studio({"edit", "apply"}, "bounds", {"--ops", c.path, "--base-revision", base});
        EXPECT(r.code == c.exit && code(r) == c.code, std::string(c.name) + why(r));
        EXPECT(message(r).find(c.says) != std::string::npos, std::string(c.name) + " message names '" + c.says + "'" + why(r));
        EXPECT(stateOf("bounds") == s0, std::string(c.name) + " writes nothing");
    }
    auto noOps = studio({"edit", "apply"}, "bounds", {"--base-revision", base});
    EXPECT(noOps.code == 2, "no --ops" + why(noOps));
}

void dryRun() {
    const mg::Composition s = song();
    project("dry", Fixture::Plain);
    const std::string s0 = stateOf("dry");
    auto r = studio({"edit", "apply"}, "dry",
                    {"--ops", writeTemp("dry.json", "[{\"op\":\"transpose\",\"notes\":[" + n(noteId(s, "Lead", 1)) + "],\"semitones\":1}]"), "--dry-run"});
    EXPECT(r.code == 0 && !r.env["result"]["content_hash"].asString().empty(), "dry run exits 0 with the would-be hash" + why(r));
    EXPECT(r.env["result"]["changed"]["modified"].size() == 1, "dry run lists the changed id");
    EXPECT(stateOf("dry") == s0, "dry run writes nothing");
}

void schemaFile(const std::string& docsSchema) {
    std::ifstream in(mg::pathFromUtf8(docsSchema), std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    auto docs = Json::parse(text.str());
    auto embedded = Json::parse(st::editOpsSchemaText());
    EXPECT(docs.ok() && embedded.ok() && docs.value().dump() == embedded.value().dump(), "docs/cli/schema/edit-ops.schema.json == embedded schema");
}

// ---------------- mode mg2662 ----------------
// The studio route: the piano roll's edit on the bridge's score (MultiTrack scope), committed as one gesture when valid.
struct StudioTry {
    std::string code;  // empty: applied and committed
    bool scoreUnchanged = true;
};
StudioTry studioRoute(const std::string& proj, mg::roll::NoteEdit e) {
    StudioTry out;
    auto svc = WorkspaceService::open(*g_stores[proj]);
    if (!svc.ok()) return {"open failed", false};
    auto bridge = DocumentBridge::attach(svc.value(), "main");
    if (!bridge.ok()) return {"attach failed", false};
    mg::Composition c = bridge->score();
    const std::string before = mg::toJson(c).dump();
    mg::roll::EditScope scope;
    scope.mode = mg::roll::EditMode::MultiTrack;
    for (const auto& t : c.tracks) scope.tracks.push_back(t.id);
    std::sort(scope.tracks.begin(), scope.tracks.end());
    e.scopeToken = scope.token();
    auto st = mg::roll::applyEdit(c, e, scope);
    if (!st.ok()) {
        out.code = st.error().code;
        out.scoreUnchanged = mg::toJson(c).dump() == before;
        return out;
    }
    auto committed = bridge->edit(c, "mg2662 studio route");
    if (!committed.ok()) out.code = committed.error().code;
    return out;
}

void routesRefuseAlike() {
    const mg::Composition s = song();
    const StableId lead = trackId(s, "Lead"), bass = trackId(s, "Bass");
    const StableId leadNote = noteId(s, "Lead", 1), bassNote = noteId(s, "Bass", 1);
    int pitch = 0;
    for (const auto& t : s.tracks)
        for (const auto& nn : t.notes)
            if (nn.id == leadNote) pitch = nn.pitch;
    const int up = 128 - pitch;  // inside the schema's -127..127, so the edit rule refuses, not the schema
    struct Case {
        const char* name;
        Fixture f;
        std::string ops;
        mg::roll::NoteEdit studioEdit;
        int exit;
        const char* cliCode;
        std::string cliSays;
        std::vector<std::string> studioCodes;
    };
    mg::roll::NoteEdit range;
    range.kind = mg::roll::EditKind::Move;
    range.targets = {{leadNote, lead}};
    range.deltaPitch = up;
    mg::roll::NoteEdit missing;
    missing.kind = mg::roll::EditKind::Delete;
    missing.targets = {{99999, lead}};
    mg::roll::NoteEdit locked;
    locked.kind = mg::roll::EditKind::Move;
    locked.targets = {{bassNote, bass}};
    locked.deltaPitch = 1;
    const std::vector<Case> cases = {
        {"range", Fixture::Plain, "[{\"op\":\"transpose\",\"notes\":[" + n(leadNote) + "],\"semitones\":" + std::to_string(up) + "}]", range, 5,
         "studio.validation.ops", "op 1", {"pianoroll.edit_out_of_range"}},
        {"missing", Fixture::Plain, "[{\"op\":\"remove\",\"notes\":[99999]}]", missing, 5, "studio.validation.ops", "99999",
         {"pianoroll.note_missing"}},
        {"locked", Fixture::TrackLocked, "[{\"op\":\"transpose\",\"notes\":[" + n(bassNote) + "],\"semitones\":1}]", locked, 7,
         "ws.service.locked", "Bass", {"pianoroll.track_locked", "ws.service.locked"}},
    };
    EXPECT(up >= 1 && up <= 127, "range example inside the schema bound");
    for (const auto& c : cases) {
        const std::string cliProj = std::string("routes-cli-") + c.name, guiProj = std::string("routes-studio-") + c.name;
        project(cliProj, c.f);
        project(guiProj, c.f);
        EXPECT(headOf(cliProj).revision.envelopeHash == headOf(guiProj).revision.envelopeHash, std::string("identical copies ") + c.name);
        const std::string cli0 = stateOf(cliProj), gui0 = stateOf(guiProj);
        const Snapshot guiHead = headOf(guiProj);
        auto r = studio({"edit", "apply"}, cliProj, {"--ops", writeTemp(std::string("routes-") + c.name + ".json", c.ops), "--base-revision",
                                                     headOf(cliProj).revision.id.str()});
        EXPECT(r.code == c.exit && code(r) == c.cliCode, std::string("CLI refuses ") + c.name + why(r));
        EXPECT(message(r).find(c.cliSays) != std::string::npos, std::string("CLI names '") + c.cliSays + "' " + c.name + why(r));
        EXPECT(stateOf(cliProj) == cli0, std::string("CLI copy unchanged ") + c.name);
        const StudioTry t = studioRoute(guiProj, c.studioEdit);
        EXPECT(std::find(c.studioCodes.begin(), c.studioCodes.end(), t.code) != c.studioCodes.end(),
               std::string("studio route refuses ") + c.name + " with '" + t.code + "'");
        EXPECT(t.scoreUnchanged, std::string("studio working score unchanged ") + c.name);
        const Snapshot guiAfter = headOf(guiProj);
        EXPECT(guiAfter.revision.id.str() == guiHead.revision.id.str() && guiAfter.revision.envelopeHash == guiHead.revision.envelopeHash,
               std::string("studio head unchanged ") + c.name);
        EXPECT(stateOf(guiProj) == gui0, std::string("studio copy unchanged ") + c.name);
    }
    // Schema-breaking files: refused by the running validation (the message names the schema), nothing written.
    project("routes-schema", Fixture::Plain);
    const std::string base = headOf("routes-schema").revision.id.str(), s0 = stateOf("routes-schema");
    const std::vector<std::pair<const char*, std::string>> bad = {
        {"pitch 200", "[{\"op\":\"modify\",\"note\":" + n(leadNote) + ",\"pitch\":200}]"},
        {"unknown op", "[{\"op\":\"stretch\",\"notes\":[" + n(leadNote) + "]}]"},
        {"semitones 300", "[{\"op\":\"transpose\",\"notes\":[" + n(leadNote) + "],\"semitones\":300}]"},
    };
    int i = 0;
    for (const auto& [name, ops] : bad) {
        auto r = studio({"edit", "apply"}, "routes-schema", {"--ops", writeTemp("schema-" + std::to_string(i++) + ".json", ops), "--base-revision", base});
        EXPECT(r.code == 5 && code(r) == "studio.validation.ops" && message(r).find("schema") != std::string::npos,
               std::string("schema refusal ") + name + why(r));
        EXPECT(stateOf("routes-schema") == s0, std::string("schema refusal writes nothing ") + name);
    }
}

void siblingIntact() {
    const mg::Composition s = song();
    const StableId a = noteId(s, "Lead", 2);
    struct Edit {
        const char* name;
        bool removeA;  // remove A, or modify the sibling B
    };
    for (const Edit& e : {Edit{"remove", true}, Edit{"modify", false}}) {
        const std::string proj = std::string("sibling-") + e.name;
        project(proj, Fixture::Plain);
        // Seed the look-alike B as the person.
        StableId b = 0;
        {
            auto svc = WorkspaceService::open(*g_stores[proj]);
            auto bridge = DocumentBridge::attach(svc.value(), "main");
            EXPECT(bridge.ok(), "bridge for the sibling");
            if (!bridge.ok()) continue;
            mg::Composition c = bridge->score();
            for (auto& t : c.tracks)
                for (std::size_t k = 0; k < t.notes.size(); ++k)
                    if (t.notes[k].id == a) {
                        mg::Note copy = t.notes[k];
                        copy.id = b = c.allocateId();
                        t.notes.push_back(copy);
                        break;
                    }
            EXPECT(b != 0 && bridge->edit(c, "look-alike sibling").ok(), "sibling seeded");
        }
        const Snapshot before = headOf(proj);
        const auto& sc = before.envelope.score;
        const mg::Note* na = nullptr;
        const mg::Note* nb = nullptr;
        for (const auto& t : sc.tracks)
            for (const auto& nn : t.notes) {
                if (nn.id == a) na = &nn;
                if (nn.id == b) nb = &nn;
            }
        EXPECT(na && nb && na->start == nb->start && na->duration == nb->duration && na->pitch == nb->pitch && na->velocity == nb->velocity,
               std::string("look-alike pair ") + e.name);
        if (!na || !nb) continue;
        const StableId target = e.removeA ? a : b;
        const std::string ops = e.removeA ? "[{\"op\":\"remove\",\"notes\":[" + n(a) + "]}]"
                                          : "[{\"op\":\"modify\",\"note\":" + n(b) + ",\"velocity\":" + std::to_string(nb->velocity == 40 ? 41 : 40) + "}]";
        const std::string file = writeTemp(std::string("sibling-") + e.name + ".json", ops);
        auto r = studio({"edit", "apply"}, proj, {"--ops", file, "--base-revision", before.revision.id.str()});
        EXPECT(r.code == 0, std::string("sibling edit ") + e.name + why(r));
        const Snapshot after = headOf(proj);
        EXPECT(diffIds(before.envelope.score, after.envelope.score) == std::set<StableId>{target}, std::string("only the target id changed ") + e.name);
        EXPECT(operationOf(proj, after.revision.id.str()) == "manual_edit", std::string("manual_edit ") + e.name);
        // Identity outside the target: tracks (ids, order, names), sections, every other note by id and content.
        const auto& x = before.envelope.score;
        const auto& y = after.envelope.score;
        bool same = x.tracks.size() == y.tracks.size() && x.sections.size() == y.sections.size();
        for (std::size_t k = 0; same && k < x.tracks.size(); ++k) same = x.tracks[k].id == y.tracks[k].id && x.tracks[k].name == y.tracks[k].name;
        for (std::size_t k = 0; same && k < x.sections.size(); ++k)
            same = x.sections[k].label == y.sections[k].label && x.sections[k].startBar == y.sections[k].startBar && x.sections[k].bars == y.sections[k].bars;
        EXPECT(same, std::string("tracks and sections keep their identity ") + e.name);
        const mg::Note* sib = nullptr;
        for (const auto& t : y.tracks)
            for (const auto& nn : t.notes)
                if (nn.id == (e.removeA ? b : a)) sib = &nn;
        EXPECT(sib && *sib == *(e.removeA ? nb : na), std::string("the sibling is intact ") + e.name);
        // The old base is now stale: refused, nothing written.
        const std::string s1 = stateOf(proj);
        auto stale = studio({"edit", "apply"}, proj, {"--ops", file, "--base-revision", before.revision.id.str()});
        EXPECT(stale.code == 7 && code(stale) == "ws.service.stale", std::string("stale base ") + e.name + why(stale));
        EXPECT(stateOf(proj) == s1, std::string("stale base writes nothing ") + e.name);
    }
}

// ---------------- mode locks ----------------
void locks() {
    const mg::Composition s = song();
    struct Case {
        const char* kind;
        std::vector<std::string> add, remove;
        const char* listKey;
    };
    const std::vector<Case> cases = {
        {"track", {"--track", n(trackId(s, "Bass"))}, {"--track", n(trackId(s, "Bass"))}, "tracks"},
        {"section", {"--section", "chorus"}, {"--section", "chorus"}, "sections"},
        {"region", {"--start-bar", "0", "--end-bar", "2", "--reason", "kept opening"}, {"--lock", "rl1"}, "regions"},
        {"note", {"--notes", n(noteId(s, "Lead", 0)) + "," + n(noteId(s, "Lead", 1))}, {"--notes", n(noteId(s, "Lead", 0))}, "notes"},
        {"chord", {"--chord", "1"}, {"--chord", "1"}, "chords"},
    };
    for (const auto& c : cases) {
        const std::string proj = std::string("lock-") + c.kind;
        project(proj, Fixture::Plain);
        std::vector<std::string> opts = {"--kind", c.kind, "--base-revision", headOf(proj).revision.id.str()};
        opts.insert(opts.end(), c.add.begin(), c.add.end());
        auto a = studio({"lock", "add"}, proj, opts);
        EXPECT(a.code == 0, std::string("lock add ") + c.kind + why(a));
        if (a.code != 0) continue;
        EXPECT(operationOf(proj, headOf(proj).revision.id.str()) == "lock_change", std::string("lock_change ") + c.kind);
        auto l = studio({"lock", "list"}, proj);
        EXPECT(l.code == 0 && l.env["result"][c.listKey].size() > 0, std::string("listed ") + c.kind + why(l));
        // Again: already locked.
        std::vector<std::string> again = {"--kind", c.kind, "--base-revision", headOf(proj).revision.id.str()};
        again.insert(again.end(), c.add.begin(), c.add.end());
        if (std::string(c.kind) != "region") {
            const std::string s1 = stateOf(proj);
            auto dup = studio({"lock", "add"}, proj, again);
            EXPECT(dup.code == 5 && code(dup) == "studio.validation.lock", std::string("already locked ") + c.kind + why(dup));
            EXPECT(stateOf(proj) == s1, std::string("already locked writes nothing ") + c.kind);
        }
        // Remove without the override: refused, lock stays.
        std::vector<std::string> rm = {"--kind", c.kind, "--base-revision", headOf(proj).revision.id.str()};
        rm.insert(rm.end(), c.remove.begin(), c.remove.end());
        const std::string s2 = stateOf(proj);
        auto noOverride = studio({"lock", "remove"}, proj, rm);
        EXPECT(noOverride.code == 7 && code(noOverride) == "ws.service.lock_override_required", std::string("remove needs the override ") + c.kind + why(noOverride));
        EXPECT(stateOf(proj) == s2, std::string("refused removal writes nothing ") + c.kind);
        rm.push_back("--allow-lock-override");
        auto removed = studio({"lock", "remove"}, proj, rm);
        EXPECT(removed.code == 0, std::string("remove with the override ") + c.kind + why(removed));
        EXPECT(operationOf(proj, headOf(proj).revision.id.str()) == "lock_change", std::string("unlock is lock_change ") + c.kind);
        auto l2 = studio({"lock", "list"}, proj);
        const std::size_t left = std::string(c.kind) == "note" ? 1 : 0;  // one of the two locked notes was unlocked
        EXPECT(l2.code == 0 && l2.env["result"][c.listKey].size() == left, std::string("lock gone ") + c.kind + why(l2));
    }
    // Refusals.
    project("lock-bad", Fixture::Plain);
    const std::string base = headOf("lock-bad").revision.id.str();
    const std::string s0 = stateOf("lock-bad");
    const std::vector<std::pair<std::vector<std::string>, std::string>> bad = {
        {{"lock", "add", "--kind", "track", "--track", "9999"}, "9999"},
        {{"lock", "add", "--kind", "section", "--section", "bridge"}, "bridge"},
        {{"lock", "add", "--kind", "note", "--notes", "99999"}, "99999"},
        {{"lock", "add", "--kind", "chord", "--chord", "7"}, "chord 7"},
        {{"lock", "add", "--kind", "region", "--start-bar", "3", "--end-bar", "2", "--reason", "x"}, "region"},
        {{"lock", "add", "--kind", "track"}, "--track"},
        {{"lock", "remove", "--kind", "track", "--track", n(trackId(s, "Lead")), "--allow-lock-override"}, "already unlocked"},
        {{"lock", "remove", "--kind", "region", "--lock", "rl9", "--allow-lock-override"}, "rl9"},
    };
    for (const auto& [words, says] : bad) {
        std::vector<std::string> w(words.begin(), words.begin() + 2), opts(words.begin() + 2, words.end());
        opts.push_back("--base-revision");
        opts.push_back(base);
        auto r = studio(w, "lock-bad", opts);
        EXPECT(r.code == 5 && code(r) == "studio.validation.lock", "lock refusal " + says + why(r));
        EXPECT(message(r).find(says) != std::string::npos, "names " + says + why(r));
    }
    auto kind = studio({"lock", "add"}, "lock-bad", {"--kind", "bar", "--base-revision", base});
    EXPECT(kind.code == 2 && code(kind) == "studio.usage.params", "unknown kind" + why(kind));
    auto noBase = studio({"lock", "add"}, "lock-bad", {"--kind", "section", "--section", "verse"});
    EXPECT(noBase.code == 2 && code(noBase) == "studio.usage.base_revision", "lock add without base" + why(noBase));
    EXPECT(stateOf("lock-bad") == s0, "lock refusals write nothing");
    auto badRev = studio({"lock", "list"}, "lock-bad", {"--revision", "not-a-revision"});
    EXPECT(badRev.code == 2, "malformed revision on list" + why(badRev));
    auto dry = studio({"lock", "add"}, "lock-bad", {"--kind", "section", "--section", "verse", "--dry-run"});
    EXPECT(dry.code == 0 && stateOf("lock-bad") == s0, "lock add dry run writes nothing" + why(dry));
    // MG-3561: two sections "chorus", at bars 1 and 5. The name alone changes nothing and lists both; a place locks one, and
    // each can be unlocked alone.
    {
        project("lock-two", Fixture::TwoChoruses);
        const auto section = [&](const char* verb, const std::string& name, bool allow = false) {
            std::vector<std::string> o = {"--kind", "section", "--section", name, "--base-revision", headOf("lock-two").revision.id.str()};
            if (allow) o.push_back("--allow-lock-override");
            return studio({"lock", verb}, "lock-two", o);
        };
        const auto marks = [&] {
            const auto& s2 = headOf("lock-two").envelope.score.sections;
            return std::string(s2[0].locked ? "1" : "-") + (s2[1].locked ? "5" : "-");
        };
        const std::string before = stateOf("lock-two");
        auto several = section("add", "chorus");
        EXPECT(several.code == 5 && message(several).find("chorus, bar 1; chorus, bar 5") != std::string::npos, "both are listed" + why(several));
        EXPECT(section("add", "chorus, bar 3").code == 5, "no chorus at bar 3");
        EXPECT(stateOf("lock-two") == before, "a name of two sections writes nothing");
        EXPECT(section("add", "chorus, bar 5").code == 0 && marks() == "-5", "the second is locked");
        EXPECT(section("add", "chorus, bar 1").code == 0 && marks() == "15", "both are locked");
        auto asked = section("remove", "chorus, bar 5");
        EXPECT(asked.code == 7 && message(asked).find("section:chorus, bar 5") != std::string::npos, "the override is asked for that one" + why(asked));
        EXPECT(section("remove", "chorus, bar 5", true).code == 0 && marks() == "1-", "the second alone is unlocked");
    }
    // MG-3549: the tuning of the song is one version of its own; a wrong name or the tuning it has already writes nothing.
    const auto tuning = [&](const std::string& name) { return studio({"edit", "tuning"}, "lock-tuning", {"--tuning", name, "--base-revision", headOf("lock-tuning").revision.id.str()}); };
    project("lock-tuning", Fixture::Plain);
    auto same = tuning("standard");
    EXPECT(same.code == 5 && code(same) == "studio.validation.tuning", "the song has no tuning yet" + why(same));
    EXPECT(tuning("drop_b").code == 2, "unknown tuning");
    EXPECT(tuning("drop_c").code == 0 && headOf("lock-tuning").envelope.score.metadata.at("mgl.low_tuned") == "drop_c", "the tuning is stored");
    EXPECT(tuning("standard").code == 0 && headOf("lock-tuning").envelope.score.metadata.count("mgl.low_tuned") == 0, "standard removes it");
    // An edit refused by a lock made with the command.
    auto lk = studio({"lock", "add"}, "lock-bad", {"--kind", "note", "--notes", n(noteId(s, "Bass", 0)), "--base-revision", base});
    EXPECT(lk.code == 0, "lock a note" + why(lk));
    auto ed = studio({"edit", "apply"}, "lock-bad",
                     {"--ops", writeTemp("after-lock.json", "[{\"op\":\"remove\",\"notes\":[" + n(noteId(s, "Bass", 0)) + "]}]"), "--base-revision",
                      headOf("lock-bad").revision.id.str()});
    EXPECT(ed.code == 7 && code(ed) == "ws.service.locked", "edit of a note locked by the command is refused" + why(ed));
}

void catalog() {
    for (const char* name : {"edit apply", "edit tuning", "edit hook", "lock add", "lock remove", "lock list"})
        EXPECT(st::builtinRegistry().find(name) != nullptr, std::string("registered: ") + name);
    EXPECT(st::builtinRegistry().validate().ok(), "registry valid");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_edit_check, int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 3 || (std::string(argv[1]) != "ops" && std::string(argv[1]) != "locks" && std::string(argv[1]) != "mg2662")) {
        std::printf("usage: r6_studio_edit_check ops|locks|mg2662 <docs/cli/schema/edit-ops.schema.json> [routes|sibling]\n");
        return 2;
    }
    const std::string mode = argv[1];
    g_tmp = fs::temp_directory_path() / ("mg_r6_studio_edit_" + mode + "_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard tempGuard(g_tmp);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(g_tmp);
    catalog();
    if (mode == "ops") {
        schemaFile(argv[2]);
        eachOpOnlyTargets();
        lockedUnits();
        baseRevision();
        equalsStudioPath();
        boundsAndFiles();
        dryRun();
    } else if (mode == "mg2662") {
        const std::string which = argc > 3 ? argv[3] : "";
        if (which.empty() || which == "routes") routesRefuseAlike();
        if (which.empty() || which == "sibling") siblingIntact();
    } else {
        locks();
    }
    mgtest::cleanupTemp(g_tmp);  // chore C11: read-only files and brief holds no longer leave the folder behind
    if (g_failures) {
        std::printf("r6_studio_edit_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_edit_check: OK\n");
    return 0;
}
