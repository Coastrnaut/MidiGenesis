// MG-686 (R6-066) core.r6_studio_plan_apply: Qt-free checks of `studio plan show|lint|diff|apply` on in-memory song
// workspaces (MemoryWorkspaceStore; a test host maps a project name to a fixture built deterministically with a fixed
// clock and seeded ids, so a dry run gets an identical copy). Fixtures: the frozen plan item 004 songs main-01..03 (argument 1:
// the songs directory) plus small edits of them written to a temporary directory. Checks: apply to a fresh song exits 0
// with one mgl_compile version, the plan attached and the music hash equal to the stand-alone compile of the same plan
// and seed; syntax, validation and lint errors refuse with 4/5, located diagnostics and nothing written; dry run exits 0
// and writes nothing; stale and missing base revisions refuse (7, 2); the compile guard needs --replace over music not
// from the plan; a plan that drops a locked track refuses with 7 naming the lock; lint needs no song; diff writes nothing
// and its counts equal the dry-run apply; edge files (over 1 MiB, missing, MGL JSON form); show. Offline, no provider.
// Prints "r6_studio_plan_apply_check: OK".
#include "mg_test_main.h"
#include "mg_temp_dir.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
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

constexpr std::uint64_t kSeed = 20261203;
fs::path g_songs;  // tests/fixtures/r6/main/songs
fs::path g_tmp;

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::string writeTemp(const std::string& name, const std::string& text) {
    const fs::path p = g_tmp / name;
    std::ofstream out(p, std::ios::binary);
    out << text;
    return mg::pathToUtf8(p);
}

std::string replaced(std::string text, const std::string& from, const std::string& to) {
    const auto at = text.find(from);
    if (at == std::string::npos) {
        ++g_failures;
        std::printf("FAIL fixture edit: '%s' not found\n", from.c_str());
        return text;
    }
    return text.replace(at, from.size(), to);
}

// ---------------- fixtures ----------------
enum class Fixture { Fresh, Hand, Compiled, LockedLead };

struct Seeded {
    std::int64_t ms = 1767225600000;  // 2026-01-01T00:00:00Z
    std::uint64_t state = 0x6866;
};

mg::Composition handSong() {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Piano";
    for (int bar = 0; bar < 4; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 960;
        n.pitch = 60 + bar;
        n.velocity = 90;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool commitScore(WorkspaceService& svc, const mg::Composition& score, ChangeKind kind) {
    auto head = svc.snapshot("main");
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head->token.str();
    auto env = head->envelope;
    env.score = score;
    env.locks = mg::orch::lockSummaryOf(score);
    r.proposed = env;
    r.kind = kind;
    r.reason = "fixture edit";
    auto c = svc.commit(r, Actor::user());
    if (!c.ok()) std::printf("fixture commit refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    return c.ok();
}

// Fresh: an empty song. Hand: a song with notes and no plan. Compiled: main-01 compiled at kSeed (plan attached).
// LockedLead: Compiled, then the LEAD track locked.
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
    auto svc = WorkspaceService::create(*store, "R6 plan song", ids, clock);
    if (!svc.ok()) return {};
    if (f == Fixture::Hand && !commitScore(svc.value(), handSong(), ChangeKind::ManualEdit)) return {};
    if (f == Fixture::Compiled || f == Fixture::LockedLead) {
        auto loaded = mg::orch::wb::loadPlan(slurp(g_songs / "main-01.mgl"), kSeed, nullptr);
        if (!loaded.ok()) return {};
        auto bridge = DocumentBridge::attach(svc.value(), "main");
        if (!bridge.ok()) return {};
        CompileRequest req;
        req.source = slurp(g_songs / "main-01.mgl");
        req.seed = kSeed;
        req.baseToken = bridge->token();
        req.label = "fixture compile";
        auto compiled = compilePlan(bridge.value(), req);
        if (!compiled.ok()) {
            std::printf("fixture compile refused: %s %s\n", compiled.error().code.c_str(), compiled.error().message.c_str());
            return {};
        }
        if (f == Fixture::LockedLead) {
            auto head = svc->snapshot("main");
            if (!head.ok()) return {};
            mg::Composition c = head->envelope.score;
            for (auto& t : c.tracks)
                if (t.name == "LEAD") t.locked = true;
            if (!commitScore(svc.value(), c, ChangeKind::LockChange)) return {};
        }
    }
    return store;
}

// ---------------- host ----------------
std::map<std::string, Fixture> g_kinds;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

st::Host testHost() {
    st::Host h;
    h.program = "r6_studio_plan_apply_check";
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

RunOut runArgs(std::vector<std::string> args) {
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

RunOut plan(const std::string& verb, const std::string& projectName, std::vector<std::string> opts = {}) {
    std::vector<std::string> args = {"studio", "plan", verb};
    for (auto& o : opts) args.push_back(o);
    if (!projectName.empty()) {
        args.push_back("--project");
        args.push_back(projectName);
    }
    return runArgs(args);
}

std::string code(const RunOut& r) { return r.env["error"]["code"].asString(); }
std::string why(const RunOut& r) { return " exit " + std::to_string(r.code) + " " + r.out.substr(0, 1600) + " " + r.err.substr(0, 200); }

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

std::string musicHashOf(mg::Composition score) {
    score.metadata.erase(kPlanMirrorKey);
    return contentHash(BlobKind::Score, mg::toJson(score).dump());
}

bool hasLocatedDiagnostic(const RunOut& r, const std::string& source) {
    const auto& d = r.env["result"]["diagnostics"].asArray();
    for (std::size_t i = 0; i < d.size(); ++i)
        if (d[i]["source"].asString() == source && d[i]["severity"].asString() == "error" && d[i]["line"].asInt() > 0) return true;
    return false;
}

// ---------------- cases ----------------
void applyFresh() {
    for (const char* name : {"main-01.mgl", "main-02.mgl", "main-03.mgl"}) {
        const std::string proj = std::string("fresh-") + name;
        project(proj, Fixture::Fresh);
        const auto before = headOf(proj);
        const std::string file = mg::pathToUtf8(g_songs / name);
        auto r = plan("apply", proj, {"--mgl", file, "--seed", std::to_string(kSeed), "--base-revision", before.revision.id.str()});
        EXPECT(r.code == 0, std::string("apply fresh ") + name + why(r));
        if (r.code != 0) continue;
        const auto after = headOf(proj);
        EXPECT(after.revision.sequence == before.revision.sequence + 1, std::string("one new version ") + name);
        EXPECT(r.env["result"]["versions"].asInt() == 1, "versions 1");
        EXPECT(after.revision.id.str() == r.env["result"]["revision"].asString(), "revision reported");
        EXPECT(r.env["result"]["plan_state"].asString() == "attached", "plan attached" + why(r));
        auto meta = WorkspaceService::open(*g_stores[proj])->revisionMetadata(after.revision.id.str());
        EXPECT(meta.ok() && meta->operation == "mgl_compile", "operation mgl_compile: " + (meta.ok() ? meta->operation : std::string("?")));
        // MG-1544 amendment 005: a plan applied to a song with no notes makes a new song, which has the pad and bass guard.
        auto loaded = mg::orch::wb::loadPlan(slurp(g_songs / name), kSeed, nullptr, true);
        EXPECT(loaded.ok() && musicHashOf(*loaded.composition) == r.env["result"]["music_hash"].asString(),
               std::string("music hash equals the stand-alone compile ") + name);
        EXPECT(r.env["result"]["music_hash"].asString() == musicHashOf(after.envelope.score), "music hash of the stored score");
    }
}

void invalidPlans() {
    project("invalid", Fixture::Compiled);
    const std::string base = headOf("invalid").revision.id.str();
    const std::string main01 = slurp(g_songs / "main-01.mgl");
    struct Case {
        const char* file;
        std::string text;
        int exit;
        const char* code;
        const char* source;
    };
    const std::vector<Case> cases = {
        {"syntax.mgl", "MGL 1\nCOMPOSITION \"Broken\"\nTRACK LEAD { ROLE LEAD; REGISTER\n", 4, "studio.parse.mgl", "parse"},
        {"validation.mgl", replaced(main01, "ENGINE bass_octave", "ENGINE no_such_engine"), 5, "studio.validation.mgl", nullptr},
        {"lint.mgl", replaced(main01, "ROLE BASS; REGISTER C2..C3", "ROLE BASS; REGISTER C6..C7"), 5, "studio.validation.mgl", "lint"},
        {"beyond.mgl", main01 + "\nPATCH TRACK LEAD BAR 99 { VELOCITY 80 }\n", 5, "studio.validation.mgl", "validation"},  // MG-1716
    };
    for (const auto& c : cases) {
        const std::string path = writeTemp(c.file, c.text);
        const std::string s0 = stateOf("invalid");
        auto r = plan("apply", "invalid", {"--mgl", path, "--seed", std::to_string(kSeed), "--base-revision", base, "--replace"});
        EXPECT(r.code == c.exit && code(r) == c.code, std::string("apply ") + c.file + why(r));
        EXPECT(r.env["result"]["errors"].asInt() > 0, std::string("errors counted ") + c.file);
        if (c.source) EXPECT(hasLocatedDiagnostic(r, c.source), std::string("located diagnostic ") + c.file + why(r));
        EXPECT(stateOf("invalid") == s0, std::string("nothing written ") + c.file);
        // lint needs no song and refuses the same way
        auto l = plan("lint", "", {"--mgl", path});
        EXPECT(l.code == c.exit && code(l) == c.code, std::string("lint ") + c.file + why(l));
        if (std::string(c.file) == "beyond.mgl")  // MG-1716: the person is told that the patch lies after the last bar, 40
            for (const RunOut* out : {&r, &l}) {
                const std::string said = out->env["result"]["diagnostics"].dump();
                EXPECT(said.find("mgl.patch.beyond_song") != std::string::npos && said.find("(bar 40)") != std::string::npos,
                       "a patch at bar 99 of a 40-bar song is refused with its last bar" + why(*out));
            }
    }
}

void dryRunAndBase() {
    project("dry", Fixture::Fresh);
    const std::string file = mg::pathToUtf8(g_songs / "main-02.mgl");
    const std::string s0 = stateOf("dry");
    auto d = plan("apply", "dry", {"--mgl", file, "--seed", std::to_string(kSeed), "--dry-run"});
    EXPECT(d.code == 0, "dry run exits 0" + why(d));
    EXPECT(!d.env["result"]["content_hash"].asString().empty(), "dry run reports the would-be content hash");
    EXPECT(stateOf("dry") == s0, "dry run writes nothing");

    auto missing = plan("apply", "dry", {"--mgl", file, "--seed", std::to_string(kSeed)});
    EXPECT(missing.code == 2 && code(missing) == "studio.usage.base_revision", "missing base revision" + why(missing));
    EXPECT(stateOf("dry") == s0, "missing base writes nothing");

    const std::string old = headOf("dry").revision.id.str();
    auto first = plan("apply", "dry", {"--mgl", file, "--seed", std::to_string(kSeed), "--base-revision", old});
    EXPECT(first.code == 0, "apply on head" + why(first));
    const std::string s1 = stateOf("dry");
    auto stale = plan("apply", "dry", {"--mgl", file, "--seed", "7", "--base-revision", old});
    EXPECT(stale.code == 7 && code(stale) == "ws.service.stale", "stale base revision" + why(stale));
    EXPECT(stateOf("dry") == s1, "stale base writes nothing");
}

void replaceGuard() {
    project("hand", Fixture::Hand);
    const std::string file = mg::pathToUtf8(g_songs / "main-01.mgl");
    const std::string s0 = stateOf("hand");
    const std::string base = headOf("hand").revision.id.str();
    auto r = plan("apply", "hand", {"--mgl", file, "--seed", std::to_string(kSeed), "--base-revision", base});
    EXPECT(r.code == 7 && code(r) == "ws.plan.replace", "music not from the plan needs --replace" + why(r));
    EXPECT(stateOf("hand") == s0, "guard refusal writes nothing");
    auto ok = plan("apply", "hand", {"--mgl", file, "--seed", std::to_string(kSeed), "--base-revision", base, "--replace"});
    EXPECT(ok.code == 0, "--replace applies" + why(ok));
    // A song compiled from its attached plan recompiles without --replace.
    project("attached", Fixture::Compiled);
    auto again = plan("apply", "attached",
                      {"--mgl", mg::pathToUtf8(g_songs / "main-02.mgl"), "--seed", "5", "--base-revision", headOf("attached").revision.id.str()});
    EXPECT(again.code == 0, "attached plan recompiles without --replace" + why(again));
}

// MG-4123 FR-007: words fitted to the melody do not detach the plan, but a compile drops them. The command names them and
// needs --replace; the version before keeps them. Planted: the guard without the words applies at once and says nothing.
void fittedWordsGuard() {
    project("words", Fixture::Compiled);
    const std::string file = mg::pathToUtf8(g_songs / "main-02.mgl");
    mg::Composition song = headOf("words").envelope.score;
    std::string part, key;
    for (const auto& t : song.tracks)
        if (key.empty() && t.name == "LEAD" && mg::gen::fitLyricToTrack(song, t.id, "'la-la 'day").ok()) {
            part = t.name;
            key = mg::midi::lyricEntryKey(t.id);
        }
    EXPECT(!key.empty(), "words fitted to the lead");
    {
        auto svc = WorkspaceService::open(*g_stores["words"]);
        EXPECT(svc.ok() && commitScore(svc.value(), song, ChangeKind::ManualEdit), "the fit is stored");
    }
    const Snapshot fitted = headOf("words");
    EXPECT(fitted.envelope.planState == PlanState::Attached, "a fit keeps the plan attached");
    const std::string s0 = stateOf("words");
    const std::string base = fitted.revision.id.str();
    const std::string named = part + ": \"'la-la 'day\"";
    auto r = plan("apply", "words", {"--mgl", file, "--seed", "5", "--base-revision", base});
    const std::string message = r.env["error"]["message"].asString();
    EXPECT(r.code == 7 && code(r) == "ws.plan.replace", "fitted words need --replace" + why(r));
    EXPECT(message.find(named) != std::string::npos && message.find("stays in the history with these words") != std::string::npos,
           "the words and where they stay are named" + why(r));
    EXPECT(stateOf("words") == s0, "the refusal writes nothing");
    auto ok = plan("apply", "words", {"--mgl", file, "--seed", "5", "--base-revision", base, "--replace"});
    EXPECT(ok.code == 0, "--replace applies" + why(ok));
    bool said = false;
    for (const auto& w : ok.env["result"]["warnings"].asArray())
        said = said || w.asString() == "The words fitted to the melody were dropped (" + named + "); the version before this one keeps them.";
    EXPECT(said, "the answer says which words were dropped" + why(ok));
    EXPECT(headOf("words").envelope.score.metadata.count(key) == 0, "the new version has no words");
    auto svc = WorkspaceService::open(*g_stores["words"]);
    auto before = svc.ok() ? svc->snapshotAt(base) : mg::Result<Snapshot>(mg::Error{"test", "no service"});
    EXPECT(before.ok() && before->envelope.score.metadata.count(key) == 1, "the version before keeps the words");
}

void lockedUnit() {
    project("locked", Fixture::LockedLead);
    const std::string path = writeTemp("no-lead.mgl", replaced(slurp(g_songs / "main-01.mgl"), "TRACK LEAD", "TRACK MELODY"));
    const std::string s0 = stateOf("locked");
    auto r = plan("apply", "locked", {"--mgl", path, "--seed", std::to_string(kSeed), "--base-revision", headOf("locked").revision.id.str()});
    EXPECT(r.code == 7 && code(r) == "ws.service.locked", "plan dropping a locked track refused" + why(r));
    EXPECT(r.env["error"]["message"].asString().find("LEAD") != std::string::npos, "the lock is named" + why(r));
    EXPECT(stateOf("locked") == s0, "lock refusal writes nothing");
    // The same plan keeping the locked track applies and keeps its notes.
    auto keep = plan("apply", "locked",
                     {"--mgl", mg::pathToUtf8(g_songs / "main-01.mgl"), "--seed", "99", "--base-revision", headOf("locked").revision.id.str()});
    EXPECT(keep.code == 0, "plan keeping the locked track applies" + why(keep));
}

void lintAndDiff() {
    const std::string file = mg::pathToUtf8(g_songs / "main-03.mgl");
    auto l = plan("lint", "", {"--mgl", file});
    EXPECT(l.code == 0 && l.env["result"]["errors"].asInt() == 0, "lint of a valid plan" + why(l));
    EXPECT(l.env["result"]["file"].asString() == "main-03.mgl", "file name only");

    project("diff", Fixture::Compiled);
    const std::string s0 = stateOf("diff");
    auto d = plan("diff", "diff", {"--mgl", file, "--seed", std::to_string(kSeed)});
    EXPECT(d.code == 0, "diff exits 0" + why(d));
    EXPECT(stateOf("diff") == s0, "diff writes nothing");
    auto a = plan("apply", "diff", {"--mgl", file, "--seed", std::to_string(kSeed), "--dry-run"});
    EXPECT(a.code == 0, "dry-run apply" + why(a));
    EXPECT(d.env["result"]["change"]["by_track"].dump() == a.env["result"]["change"]["by_track"].dump(), "diff by track == dry-run apply");
    EXPECT(d.env["result"]["change"]["by_section"].dump() == a.env["result"]["change"]["by_section"].dump(), "diff by section == dry-run apply");
    EXPECT(d.env["result"]["change"]["by_section"].size() > 0, "diff counts by section");
    EXPECT(d.env["result"]["to_hash"].asString() == a.env["result"]["content_hash"].asString(), "diff to_hash == dry-run content hash");
    EXPECT(d.env["result"]["music_hash"].asString() == a.env["result"]["music_hash"].asString(), "diff music hash == dry-run");
    // The same plan and seed over its own compile changes no note.
    auto same = plan("diff", "diff", {"--mgl", mg::pathToUtf8(g_songs / "main-01.mgl"), "--seed", std::to_string(kSeed)});
    EXPECT(same.code == 0 && same.env["result"]["change"]["by_track"].size() == 0, "same plan, same music" + why(same));

    // edge files
    auto big = plan("lint", "", {"--mgl", writeTemp("big.mgl", std::string(1024 * 1024 + 1, ' '))});
    EXPECT(big.code == 2 && code(big) == "studio.usage.mgl", "plan over 1 MiB" + why(big));
    auto none = plan("lint", "", {"--mgl", mg::pathToUtf8(g_tmp / "no-such-plan.mgl")});
    EXPECT(none.code == 3 && code(none) == "studio.io.mgl", "missing plan file" + why(none));
    auto noArg = plan("lint", "", {});
    EXPECT(noArg.code == 2, "no --mgl" + why(noArg));
    const fs::path json = g_songs / ".." / ".." / ".." / "mgl" / "valid" / "reference_plan.json";
    auto lj = plan("lint", "", {"--mgl", mg::pathToUtf8(json)});
    // The reference plan has one lint error (BASS register outside its role gate): the JSON form is checked like text.
    EXPECT(lj.code == 5 && code(lj) == "studio.validation.mgl" && lj.env["result"]["errors"].asInt() == 1, "MGL JSON form lints" + why(lj));
    auto loaded = mg::orch::wb::loadPlan(slurp(json), 1, nullptr);
    EXPECT(loaded.ok(), "reference plan compiles");
    if (loaded.ok()) {
        auto lt = plan("lint", "", {"--mgl", writeTemp("reference_plan.mgl", loaded.composition->metadata[kPlanMirrorKey])});
        EXPECT(lt.code == lj.code && lt.env["result"]["errors"].asInt() == lj.env["result"]["errors"].asInt() &&
                   lt.env["result"]["warnings"].asInt() == lj.env["result"]["warnings"].asInt(),
               "JSON form lints like its text form" + why(lt));
    }
}

void show() {
    project("show-fresh", Fixture::Hand);  // notes and no plan, as a MIDI import
    auto none = plan("show", "show-fresh");
    EXPECT(none.code == 0 && none.env["result"]["plan_state"].asString() == "none" && !none.env["result"].contains("plan_text"),
           "song without a plan (as a MIDI import) shows none" + why(none));
    project("show", Fixture::Compiled);
    auto att = plan("show", "show");
    EXPECT(att.code == 0 && att.env["result"]["plan_state"].asString() == "attached" && !att.env["result"]["plan_text"].asString().empty(),
           "compiled song shows its plan" + why(att));
    auto bad = plan("show", "show", {"--revision", "not-a-revision"});
    EXPECT(bad.code == 2, "malformed revision id" + why(bad));
}

void catalog() {
    for (const char* name : {"plan show", "plan lint", "plan diff", "plan apply"}) {
        const st::CommandRow* row = st::builtinRegistry().find(name);
        EXPECT(row != nullptr, std::string("registered: ") + name);
    }
    EXPECT(st::builtinRegistry().validate().ok(), "registry valid");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_plan_apply_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: r6_studio_plan_apply_check <tests/fixtures/r6/main/songs>\n");
        return 2;
    }
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    g_songs = mg::pathFromUtf8(argv[1]);
    g_tmp = fs::temp_directory_path() / ("mg_r6_studio_plan_" + std::to_string(std::random_device{}()));
    const mgtest::TempGuard tempGuard(g_tmp);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    fs::create_directories(g_tmp);
    catalog();
    applyFresh();
    invalidPlans();
    dryRunAndBase();
    replaceGuard();
    fittedWordsGuard();
    lockedUnit();
    lintAndDiff();
    show();
    mgtest::cleanupTemp(g_tmp);  // chore C11: read-only files and brief holds no longer leave the folder behind
    if (g_failures) {
        std::printf("r6_studio_plan_apply_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_plan_apply_check: OK\n");
    return 0;
}
