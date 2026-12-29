// MG-2663 core.r6_studio_branch_stock_<mode>: the MG-690 branch verbs on the stock song examples/morning_canon.mgl,
// imported into an in-memory song workspace (MemoryWorkspaceStore, fixed clock, seeded ids; a dry run opens a fresh
// identical import). Qt-free, offline: no provider, no network.
//   semantic  a merge whose result adds parallel fifths is refused (exit 7) without --accept-semantic, changing nothing,
//             and every semantic finding carries a plain sentence naming the problem, the parts, the bar and the beat;
//             with --accept-semantic one version is written and the sentences stay; the wording of all four kinds, an
//             unnamed part and three parts.
//   hashes    merge, promote and restore give the pinned envelope and score hashes; the studio's own path (stageMerge +
//             commitMerge, stagePromotion + commitPromotion, restoreVersion on a DocumentBridge) on a second copy gives
//             the same hashes, operation, parent count and decision.
//   stale     merge, promote and restore with an older --base-revision exit 7 (ws.service.stale) and change nothing.
//   replay    the named script branch-verbs (info, edit apply, branch create, edit apply, branch merge, revision show,
//             part add, branch promote, revision restore, history list, history search) runs with a transcript and pinned --seed/--clock; every line
//             succeeds; studio replay --dry-run reports every line identical.
// Usage: r6_studio_branch_stock_check <semantic|hashes|stale|replay> <song.mgl> <work dir>.
// Prints "r6_studio_branch_stock_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/merge_conflicts.h"
#include "midigenesis/workspace/revision_restore.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
namespace st = mg::studio;
namespace fs = std::filesystem;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

std::string g_song;
fs::path g_work;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

// Every import is identical (fixed clock, seeded ids).
std::shared_ptr<MemoryWorkspaceStore> importSong() {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto read = readLegacy(g_song, *legacyFormatForPath(g_song), 1);
    if (!read.ok()) return nullptr;
    auto state = std::make_shared<std::uint64_t>(0x2663ull);
    IdGenerator ids([] { return std::int64_t(1767225600000); },
                    [state](std::uint8_t* buf, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            *state = *state * 6364136223846793005ull + 1442695040888963407ull;
                            buf[i] = static_cast<std::uint8_t>(*state >> 56);
                        }
                        return true;
                    });
    const UtcTime at{1767225600000};
    auto svc = WorkspaceService::create(*store, "stock branch check", ids, [at] { return at; });
    if (!svc.ok()) return nullptr;
    if (!importLegacy(svc.value(), read.value(), std::nullopt, Actor::user()).ok()) return nullptr;
    return store;
}

st::Host testHost() {
    st::Host h;
    h.program = "r6_studio_branch_stock_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto it = g_stores.find(dir);
        if (it == g_stores.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? importSong() : it->second;
        return a;
    };
    return h;
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out;
};

RunOut studio(std::vector<std::string> args, const std::string& project) {
    args.insert(args.begin(), "studio");
    args.push_back("--project");
    args.push_back(project);
    args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str() + err.str();
    auto j = Json::parse(out.str());
    if (j.ok()) r.env = j.value();
    return r;
}

std::string code(const RunOut& r) { return r.env["error"]["code"].asString(); }
std::string why(const RunOut& r) { return " exit " + std::to_string(r.code) + " " + r.out.substr(0, 1200); }

std::string newProject(const std::string& name) {
    g_stores[name] = importSong();
    return name;
}

std::string stateOf(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return "unreadable";
    std::string out;
    for (const auto& b : rd.value()->branches().value()) out += b.name + "=" + (b.head ? b.head->str() : std::string("-")) + ";";
    out += "seq=" + std::to_string(rd.value()->maxSequence().value());
    out += ";events=" + std::to_string(rd.value()->events(100000).value().size());
    out += ";decisions=" + std::to_string(rd.value()->decisions(100000).value().size());
    return out;
}

std::string headOf(WorkspaceStore& store, const std::string& branch = "main") {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return {};
    auto s = svc->snapshot(branch);
    return s.ok() ? s->revision.id.str() : std::string();
}

// A manual edit of `branch` through the one workspace service.
bool edit(WorkspaceStore& store, const std::string& branch, const std::function<void(mg::Composition&)>& change) {
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return false;
    auto head = svc->snapshot(branch);
    if (!head.ok()) return false;
    mg::Composition c = head->envelope.score;
    change(c);
    auto env = applyManualEdit(head->envelope, std::move(c), "stock check edit");
    if (!env.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    r.proposed = env.value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "stock check edit";
    auto done = svc->commit(r, Actor::user());
    if (!done.ok()) std::printf("edit refused: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
    return done.ok();
}

bool branchFrom(WorkspaceStore& store, const std::string& name, const std::string& from) {
    auto svc = WorkspaceService::open(store);
    return svc.ok() && svc->createBranch(name, BranchKind::Draft, from, Actor::user()).ok();
}

mg::Track* trackNamed(mg::Composition& c, const std::string& name) {
    for (auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// Velocity nudge of note `k` of the named part: a change no semantic check reads.
std::function<void(mg::Composition&)> nudge(const std::string& part, std::size_t k, int velocity) {
    return [=](mg::Composition& c) {
        if (auto* t = trackNamed(c, part); t && k < t->notes.size()) t->notes[k].velocity = velocity;
    };
}

// A new part that doubles LEAD a fifth higher: every move of LEAD becomes a parallel fifth.
void addFifths(mg::Composition& c) {
    const mg::Track* lead = trackNamed(c, "LEAD");
    if (!lead) return;
    mg::Track t = *lead;
    t.id = c.allocateId();
    t.name = "FIFTH";
    t.locked = false;
    for (auto& n : t.notes) {
        n.id = c.allocateId();
        n.pitch += 7;
        n.locked = false;
    }
    c.tracks.push_back(std::move(t));
}

// The semantic list of a merge report, wherever the envelope carries it (result on success, the error report otherwise).
const Json* semanticOf(const Json& env) {
    if (env["result"].isObject() && env["result"]["semantic"].isArray()) return &env["result"]["semantic"];
    if (env["error"].isObject())
        for (const auto& [k, v] : env["error"].asObject())
            if (v.isObject() && v["semantic"].isArray()) return &v["semantic"];
    if (env["error"]["semantic"].isArray()) return &env["error"]["semantic"];
    return nullptr;
}

// ---------------- semantic ----------------
void wording() {
    SemanticFinding f;
    f.kind = "parallel_fifths";
    f.tracks = {4, 9};
    f.trackNames = {"Bass", "Keys"};
    f.bar = 3;
    f.beat = 1.0;
    EXPECT(semanticFindingText(f) == "Parallel fifths between Bass and Keys at bar 3, beat 1.", "fifths: " + semanticFindingText(f));
    f.kind = "parallel_octaves";
    EXPECT(semanticFindingText(f) == "Parallel octaves between Bass and Keys at bar 3, beat 1.", "octaves: " + semanticFindingText(f));
    f.kind = "register_collision";
    f.tracks = {1, 2, 3};
    f.trackNames = {"A", "", "C"};
    f.bar = 1;
    f.beat = 2.5;
    EXPECT(semanticFindingText(f) == "Register collision between A, track 2 and C at bar 1, beat 2.5.", "collision: " + semanticFindingText(f));
    f.kind = "chord_fit_drop";
    f.tracks = {7};
    f.trackNames = {"Keys"};
    f.bar = 2;
    f.beat = 1.25;
    f.evidence = Json(mg::JsonObject{{"before", Json(0.8)}, {"after", Json(0.65)}, {"threshold", Json(0.1)}});
    EXPECT(semanticFindingText(f) == "Chord fit of Keys falls by 15% at bar 2, beat 1.25.", "chord fit: " + semanticFindingText(f));
    EXPECT(semanticFindingJson(f)["text"].asString() == semanticFindingText(f), "the JSON carries the sentence");
}

void semantic() {
    wording();
    const std::string p = newProject("sem");
    MemoryWorkspaceStore& s = *g_stores[p];
    // The stock song is written in MGL, so its import carries an attached plan, and the first manual edit detaches it. Plans
    // are never merged (MG-384, plan_not_merged): main is edited by hand first, so both branches have the same plan state.
    EXPECT(edit(s, "main", nudge("BASS", 0, 71)), "main edited by hand before branching");
    EXPECT(branchFrom(s, "idea", "main") && edit(s, "idea", addFifths), "plant parallel fifths on idea");
    const std::string before = stateOf(s);
    auto refused = studio({"branch", "merge", "--branch", "main", "--from", "idea", "--base-revision", headOf(s)}, p);
    EXPECT(refused.code == 7 && code(refused) == "ws.merge.semantic", "merge with new clashes refused" + why(refused));
    EXPECT(stateOf(s) == before, "a refused merge changes nothing");
    const Json* sem = semanticOf(refused.env);
    EXPECT(sem && sem->size() > 0, "the refusal reports the clashes" + why(refused));
    if (sem)
        for (const auto& f : sem->asArray()) {
            const std::string text = f["text"].asString();
            EXPECT(text.rfind(f["kind"].asString() == "parallel_fifths" ? "Parallel fifths between " : "", 0) == 0, "sentence names the kind: " + text);
            for (const auto& n : f["track_names"].asArray()) EXPECT(text.find(n.asString()) != std::string::npos, "sentence names " + n.asString() + ": " + text);
            EXPECT(text.find(" at bar " + std::to_string(f["bar"].asInt()) + ", beat ") != std::string::npos, "sentence names the place: " + text);
        }
    bool fifths = false;
    if (sem)
        for (const auto& f : sem->asArray())
            fifths = fifths || (f["kind"].asString() == "parallel_fifths" && f["text"].asString().find("FIFTH") != std::string::npos);
    EXPECT(fifths, "the planted parallel fifths are named with the FIFTH part");
    auto accepted = studio({"branch", "merge", "--branch", "main", "--from", "idea", "--accept-semantic", "--base-revision", headOf(s)}, p);
    EXPECT(accepted.code == 0, "accepted merge" + why(accepted));
    EXPECT(stateOf(s) != before, "the accepted merge wrote a version");
    const Json* kept = semanticOf(accepted.env);
    EXPECT(kept && kept->size() == (sem ? sem->size() : 0), "the accepted report keeps the clashes");
    if (kept)
        for (const auto& f : kept->asArray()) EXPECT(!f["text"].asString().empty(), "accepted report keeps the sentences");
}

// MG-3564 FR-008: the approval of a clash applies to a merge whose conflict was answered, and never answers the conflict itself.
void answeredSemantic() {
    const std::string p = newProject("sem-answered");
    MemoryWorkspaceStore& s = *g_stores[p];
    EXPECT(edit(s, "main", nudge("BASS", 0, 71)), "main edited by hand before branching");
    EXPECT(branchFrom(s, "idea", "main") && edit(s, "idea", addFifths) && edit(s, "idea", nudge("BASS", 0, 90)) && edit(s, "main", nudge("BASS", 0, 60)),
           "plant parallel fifths on idea and one note changed on both sides");
    const std::string before = stateOf(s);
    const auto merge = [&](std::vector<std::string> extra) {
        std::vector<std::string> args = {"branch", "merge", "--branch", "main", "--from", "idea", "--base-revision", headOf(s)};
        args.insert(args.end(), extra.begin(), extra.end());
        return studio(args, p);
    };
    auto open = merge({"--accept-semantic"});
    EXPECT(open.code == 7 && code(open) == "ws.merge.conflicts" && stateOf(s) == before, "the approval does not answer the conflict" + why(open));
    auto clash = merge({"--answers", "*=take_incoming"});
    EXPECT(clash.code == 7 && code(clash) == "ws.merge.semantic" && stateOf(s) == before, "the answered merge still asks for the approval" + why(clash));
    auto both = merge({"--answers", "*=take_incoming", "--accept-semantic"});
    EXPECT(both.code == 0 && both.env["result"]["applied"].asBool() && both.env["result"]["answered"].size() == 1, "answers and approval write the merge" + why(both));
    auto svc = WorkspaceService::open(s);
    auto head = svc.ok() ? svc->snapshot("main") : mg::Result<Snapshot>(svc.error());
    EXPECT(head.ok(), "main can be read");
    if (!head.ok()) return;
    mg::Composition song = head->envelope.score;
    const mg::Track* bass = trackNamed(song, "BASS");
    EXPECT(trackNamed(song, "FIFTH") && bass && bass->notes[0].velocity == 90, "main holds the part and the answered note");
}

// ---------------- hashes ----------------
struct Facts {
    std::string envelopeHash, scoreHash, operation, decision;
    std::size_t parents = 0;
    bool operator==(const Facts&) const = default;
};

Facts factsOf(WorkspaceStore& store, const std::string& revision) {
    Facts f;
    auto svc = WorkspaceService::open(store);
    if (!svc.ok()) return f;
    auto snap = svc->snapshotAt(revision);
    auto meta = svc->revisionMetadata(revision);
    if (!snap.ok() || !meta.ok()) return f;
    f.envelopeHash = snap->revision.envelopeHash;
    f.scoreHash = snap->revision.scoreHash;
    f.operation = meta->operation;
    f.parents = snap->revision.parents.size();
    if (auto rd = store.read(); rd.ok())
        if (auto d = rd.value()->decisions(1); d.ok() && !d->empty()) f.decision = std::string(decisionKindName(d->front().kind));
    return f;
}

std::string show(const Facts& f) {
    return f.envelopeHash + "/" + f.scoreHash + "/" + f.operation + "/" + std::to_string(f.parents) + "/" + f.decision;
}

// Pinned after the first run on the stock song (a change is a deliberate version change, recorded with it).
// 2026-12-21: re-pinned because MG-3792 made the stock song lint clean (FOLLOW HARMONY on LEAD and ECHO, a register on PAD);
// with the song text before MG-3792 the program still gives the earlier values.
// {envelope hash, score hash} of the heads after merge, promote and restore.
const char* const kPinned[3][2] = {
    {"047c077f93bb9c19caab919e56b6f4277bd159192ad95340e58d81381d9f560c",
     "4e6b0e8cf538ddbd1f12812f6d25ae7481c73568c7b228d34f6a2c787091c7b9"},
    {"094826b4acc6555590eecb817b7c1b1f5e9de910ea56ac0ad01cef5a7f6b6de0",
     "e6240d11218c51448baa4e39f2592ea29807f6ed41459e6fd385d554c03daa80"},
    {"24d6f2e0076c64495784bd4518d743424d312192858801233f8d49eb83927ce3",
     "be5275ca1e92a0b9872120e48ed433df94fd2e21313ce5ae17bfd4b6a0fd6be0"},
};

// The same setup on any copy: idea and main change different notes; a candidate on main's head.
struct Setup {
    std::string candidate, hash, restoreTarget;
};

Setup prepare(WorkspaceStore& s) {
    Setup out;
    if (!branchFrom(s, "idea", "main") || !edit(s, "idea", nudge("LEAD", 0, 70)) || !edit(s, "main", nudge("BASS", 0, 71))) return out;
    return out;
}

bool saveCand(WorkspaceStore& s, Setup& out) {
    auto svc = WorkspaceService::open(s);
    if (!svc.ok()) return false;
    auto head = svc->snapshot("main");
    if (!head.ok()) return false;
    mg::Composition c = head->envelope.score;
    nudge("PAD", 0, 72)(c);
    auto env = applyManualEdit(head->envelope, std::move(c), "pad velocity");  // keeps main's plan state (never merged)
    if (!env.ok()) return false;
    auto saved = saveCandidate(svc.value(), head.value(), "assistant/c", env.value(), "assistant", "assistant candidate: pad velocity");
    if (!saved.ok()) return false;
    out.candidate = saved->revision.str();
    out.hash = saved->hash;
    return true;
}

std::string olderMain(WorkspaceStore& s, std::size_t back) {
    auto svc = WorkspaceService::open(s);
    if (!svc.ok()) return {};
    auto h = svc->history("main", 50);
    return h.ok() && h->size() > back ? h.value()[back].record.id.str() : std::string();
}

void hashes() {
    const std::string p = newProject("h");
    MemoryWorkspaceStore& a = *g_stores[p];
    auto b = importSong();
    EXPECT(b && stateOf(a) == stateOf(*b), "two imports of the stock song are identical copies");
    if (!b) return;
    Setup sa = prepare(a), sb = prepare(*b);
    Facts cli[3], own[3];
    // Merge.
    auto merged = studio({"branch", "merge", "--branch", "main", "--from", "idea", "--base-revision", headOf(a)}, p);
    EXPECT(merged.code == 0 && merged.env["result"]["applied"].asBool(), "merge" + why(merged));
    cli[0] = factsOf(a, merged.env["result"]["result"]["revision"].asString());
    {
        auto svc = WorkspaceService::open(*b);
        auto bridge = DocumentBridge::attach(svc.value(), "main");
        auto staged = stageMerge(svc.value(), bridge->head().branch.id.str(), "idea", MergeScope{});
        EXPECT(staged.ok(), "studio path stages the merge");
        if (staged.ok()) {
            auto c = commitMerge(bridge.value(), staged.value(), "Merge from idea");
            EXPECT(c.ok(), "studio path merges");
            if (c.ok()) own[0] = factsOf(*b, c->revision.str());
        }
    }
    // Promote.
    EXPECT(saveCand(a, sa) && saveCand(*b, sb), "candidates saved");
    auto promoted = studio({"branch", "promote", "--branch", "main", "--promote", "--candidate", sa.candidate, "--hash", sa.hash, "--base-revision", headOf(a)}, p);
    EXPECT(promoted.code == 0 && promoted.env["result"]["applied"].asBool(), "promote" + why(promoted));
    cli[1] = factsOf(a, promoted.env["result"]["result"]["revision"].asString());
    {
        auto svc = WorkspaceService::open(*b);
        auto bridge = DocumentBridge::attach(svc.value(), "main");
        auto staged = stagePromotion(svc.value(), bridge->head().branch.id.str(), sb.candidate, sb.hash);
        EXPECT(staged.ok(), "studio path stages the promotion");
        if (staged.ok()) {
            auto c = commitPromotion(bridge.value(), staged.value(), "promote candidate");
            EXPECT(c.ok(), "studio path promotes");
            if (c.ok()) own[1] = factsOf(*b, c->revision.str());
        }
    }
    // Restore the version before the merge (third newest of main).
    const std::string ta = olderMain(a, 2), tb = olderMain(*b, 2);
    auto restored = studio({"revision", "restore", "--target", ta, "--base-revision", headOf(a)}, p);
    EXPECT(restored.code == 0, "restore" + why(restored));
    cli[2] = factsOf(a, restored.env["result"]["result"]["revision"].isString() ? restored.env["result"]["result"]["revision"].asString()
                                                                                 : headOf(a));
    {
        auto svc = WorkspaceService::open(*b);
        auto bridge = DocumentBridge::attach(svc.value(), "main");
        auto c = restoreVersion(bridge.value(), tb, "restore " + tb);
        EXPECT(c.ok(), "studio path restores");
        if (c.ok()) own[2] = factsOf(*b, c->revision.str());
    }
    const char* verbs[3] = {"merge", "promote", "restore"};
    for (int i = 0; i < 3; ++i) {
        std::printf("%s head %s\n", verbs[i], show(cli[i]).c_str());
        EXPECT(!cli[i].envelopeHash.empty() && cli[i] == own[i], std::string(verbs[i]) + " equals the studio path: " + show(cli[i]) + " vs " + show(own[i]));
        EXPECT(cli[i].envelopeHash == kPinned[i][0] && cli[i].scoreHash == kPinned[i][1],
               std::string(verbs[i]) + " head matches the pinned hashes (got " + cli[i].envelopeHash + " " + cli[i].scoreHash + ")");
    }
}

// ---------------- stale ----------------
void stale() {
    const std::string p = newProject("stale");
    MemoryWorkspaceStore& s = *g_stores[p];
    Setup su = prepare(s);
    EXPECT(saveCand(s, su), "candidate saved");
    EXPECT(edit(s, "main", nudge("BASS", 1, 73)), "main moves on");
    const std::string old = olderMain(s, 1);
    const std::string before = stateOf(s);
    auto m = studio({"branch", "merge", "--branch", "main", "--from", "idea", "--base-revision", old}, p);
    EXPECT(m.code == 7 && code(m) == "ws.service.stale", "stale merge" + why(m));
    auto pr = studio({"branch", "promote", "--branch", "main", "--promote", "--candidate", su.candidate, "--hash", su.hash, "--base-revision", old}, p);
    EXPECT(pr.code == 7 && code(pr) == "ws.service.stale", "stale promote" + why(pr));
    auto rs = studio({"revision", "restore", "--target", olderMain(s, 2), "--base-revision", old}, p);
    EXPECT(rs.code == 7 && code(rs) == "ws.service.stale", "stale restore" + why(rs));
    EXPECT(stateOf(s) == before, "stale calls change nothing");
}

// ---------------- replay ----------------
std::string writeFile(const std::string& name, const std::string& text) {
    const fs::path p = g_work / name;
    std::ofstream(p, std::ios::binary) << text;
    return p.generic_string();
}

std::vector<Json> readLines(const std::string& path) {
    std::vector<Json> out;
    std::ifstream f(path, std::ios::binary);
    for (std::string line; std::getline(f, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        out.push_back(j.ok() ? j.value() : Json());
    }
    return out;
}

void replay() {
    const std::string ops = writeFile("branch-verbs-ops.json", R"([{"op":"add","track":1,"start":0,"duration":120,"pitch":67,"velocity":64}])");
    const std::string ideaOps = writeFile("branch-verbs-idea-ops.json", R"([{"op":"add","track":1,"start":240,"duration":120,"pitch":67,"velocity":64}])");
    const std::vector<std::string> lines = {
        R"({"command":"info"})",
        R"({"command":"edit apply","params":{"branch":"main","ops":")" + ops + R"("},"base_revision":{"$ref":"1.revision"}})",
        R"({"command":"branch create","params":{"name":"idea","from":"main"}})",
        R"({"command":"edit apply","params":{"branch":"idea","ops":")" + ideaOps + R"("},"base_revision":{"$ref":"3.revision"}})",
        R"({"command":"branch merge","params":{"branch":"main","from":"idea"},"base_revision":{"$ref":"2.revision"}})",
        R"({"command":"revision show","params":{"revision":{"$ref":"5.revision"}}})",
        // part add stores its part as a candidate and leaves main alone; the next line promotes that candidate.
        R"({"command":"part add","params":{"role":"pad"},"base_revision":{"$ref":"5.revision"}})",
        R"({"command":"branch promote","params":{"branch":"main","promote":true,"candidate":{"$ref":"7.result.proposal.id"},"hash":{"$ref":"7.result.proposal.candidate_hash"}},"base_revision":{"$ref":"5.revision"}})",
        R"({"command":"revision restore","params":{"branch":"main","target":{"$ref":"1.revision"}},"base_revision":{"$ref":"8.revision"}})",
        R"({"command":"history list","params":{"branch":"main","limit":"10"}})",
        R"({"command":"history search","params":{"branch":"main"}})",
    };
    std::string text;
    for (const auto& l : lines) text += l + "\n";
    const std::string script = writeFile("branch-verbs.jsonl", text);
    const std::string transcript = (g_work / "branch-verbs.transcript.jsonl").generic_string();
    std::error_code ec;
    fs::remove(transcript, ec);
    const std::string p = newProject("replay");
    auto run = studio({"run", "--script", script, "--transcript", transcript, "--seed", "2663", "--clock", "2026-01-01T00:00:00Z"}, p);
    EXPECT(run.code == 0, "named run branch-verbs" + why(run));
    const auto recs = readLines(transcript);
    EXPECT(recs.size() == lines.size() + 2, "transcript: header, one record per line, summary (" + std::to_string(recs.size()) + ")");
    for (std::size_t i = 1; i + 1 < recs.size(); ++i)
        EXPECT(recs[i]["exit"].asInt(-1) == 0, "line " + std::to_string(i) + " succeeded: " + recs[i].dump());
    const std::string q = newProject("replay-copy");
    auto rp = studio({"replay", "--transcript", transcript, "--dry-run", "--seed", "2663", "--clock", "2026-01-01T00:00:00Z"}, q);
    EXPECT(rp.code == 0 && rp.env["result"]["outcome"].asString() == "identical", "replay identical" + why(rp));
    EXPECT(rp.env["result"]["identity_rate"].asDouble(0) == 1.0, "identity rate 1" + why(rp));
    EXPECT(rp.env["result"]["identical"].asInt(-1) == static_cast<std::int64_t>(lines.size()), "every line identical" + why(rp));
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_studio_branch_stock_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: r6_studio_branch_stock_check <semantic|hashes|stale|replay> <song.mgl> <work dir>\n");
        return 2;
    }
    const std::string mode = argv[1];
    g_song = argv[2];
    g_work = argv[3];
    std::error_code ec;
    fs::create_directories(g_work, ec);
    if (!importSong()) {
        std::printf("FAIL cannot import %s\n", g_song.c_str());
        return 1;
    }
    if (mode == "semantic") {
        semantic();
        answeredSemantic();
    }
    else if (mode == "hashes") hashes();
    else if (mode == "stale") stale();
    else if (mode == "replay") replay();
    else {
        std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (g_failures) {
        std::printf("r6_studio_branch_stock_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("r6_studio_branch_stock_check: OK\n");
    return 0;
}
