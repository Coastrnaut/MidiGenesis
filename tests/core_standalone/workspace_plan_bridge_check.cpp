// Qt-free MGL bridge check (MG-328): links only mg_core and runs in every preset including core-only.
// Manual edits detach an attached plan and remove the score's plan mirror (no plan-driven path can rebuild music from
// it), lock-only gestures keep the plan attached, compiles are explicit versions prepared against a token (stale and
// invalid refused, undo restores the hand-edited version), and drafts are bounded and never become the accepted plan.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <optional>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/merge_numbers.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/midi/lyric_marks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

const char* kPlan =
    "MGL 1\nCOMPOSITION \"Plan bridge\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";

std::string canonical(const mg::Composition& c) { return mg::toJson(c).dump(); }

mg::Composition handEdit(mg::Composition c) {
    for (auto& t : c.tracks)
        if (!t.notes.empty()) {
            t.notes.front().pitch += 1;
            break;
        }
    return c;
}

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<DocumentBridge> bridge;
    Fixture() {
        svc.emplace(WorkspaceService::create(store, "plan").take());
        bridge.emplace(DocumentBridge::attach(*svc).take());
    }
};

int checkCompileAttachesAndEditDetaches() {
    Fixture f;
    auto& b = *f.bridge;
    CompileRequest req{kPlan, 7, b.token(), "compile"};
    auto c = compilePlan(b, req);
    CHECK(c.ok());
    CHECK(b.head().envelope.planState == PlanState::Attached);
    auto view = planViewOf(b.head().envelope);
    CHECK(view.state == PlanState::Attached && !view.planText.empty() && view.detachReason.empty());
    CHECK(b.score().metadata.at(kPlanMirrorKey) == view.planText);  // mirror equals the attached plan
    auto h = f.svc->history("main", 1);
    CHECK(h.ok() && h->front().record.author == "user");
    // The workbench sees the plan while attached.
    CHECK(mg::orch::wb::planState(b.score()).project.has_value());
    CHECK(!mg::orch::wb::offlineProposals(b.score(), 1).proposals.empty());

    // A hand edit detaches, keeps the edit exactly and removes the mirror.
    mg::Composition edited = handEdit(b.score());
    CHECK(b.edit(edited, "nudge").ok());
    CHECK(b.head().envelope.planState == PlanState::Detached);
    CHECK(b.head().envelope.detachReason == "manual edit: nudge");
    CHECK(!b.score().metadata.count(kPlanMirrorKey));
    edited.metadata.erase(kPlanMirrorKey);
    CHECK(canonical(b.score()) == canonical(edited));
    CHECK(b.head().envelope.plan.has_value());  // reference kept
    // No plan-driven path can rebuild music now.
    const std::string before = canonical(b.score());
    auto set = mg::orch::wb::offlineProposals(b.score(), 1);
    CHECK(set.proposals.empty());
    mg::orch::wb::Proposal fake;
    fake.id = "p1";
    auto pv = mg::orch::wb::preview(b.score(), fake, false);
    CHECK(!pv.ok && !pv.diagnostics.empty() && pv.diagnostics.front().code == "workbench.no_plan");
    CHECK(canonical(b.score()) == before);
    // Further edits keep the first reason.
    CHECK(b.edit(handEdit(b.score()), "second").ok());
    CHECK(b.head().envelope.detachReason == "manual edit: nudge");
    return 0;
}

int checkLockOnlyKeepsAttached() {
    Fixture f;
    auto& b = *f.bridge;
    CHECK(compilePlan(b, {kPlan, 3, b.token(), "compile"}).ok());
    mg::Composition locked = b.score();
    locked.tracks.front().locked = true;
    CHECK(sameMusic(locked, b.score()));
    CHECK(b.edit(locked, "lock lead").ok());
    CHECK(b.head().envelope.planState == PlanState::Attached);
    CHECK(b.score().metadata.count(kPlanMirrorKey) == 1);
    // A compile over the locked track keeps it (compiler lock rules) or refuses; never alters it silently.
    const auto lead = b.score().tracks.front();
    auto again = compilePlan(b, {kPlan, 99, b.token(), "recompile"});
    if (again.ok()) {
        CHECK(b.score().tracks.front().notes == lead.notes);
    } else {
        CHECK(again.error().code == "ws.plan.invalid" || again.error().code == "ws.service.locked");
    }
    return 0;
}

// The first note of the first track that starts inside bar 2 (or after it), one semitone higher.
mg::Composition raiseNote(mg::Composition c, bool insideBar2) {
    const mg::Tick from = c.timeMap.barToTick(1), to = c.timeMap.barToTick(2);
    for (auto& n : c.tracks.front().notes)
        if (insideBar2 ? n.start >= from && n.start < to : n.start >= to) {
            n.pitch += 1;
            break;
        }
    return c;
}

// MG-3933: the same for locked bars (a region lock): the plan stays attached, so the workbench still has its proposals.
// A change of notes still detaches it, outside the locked bars and, where the lock allows the change, inside them.
int checkLockedBarsKeepAttached() {
    for (const bool timingOnly : {false, true}) {
        Fixture f;
        auto& b = *f.bridge;
        CHECK(compilePlan(b, {kPlan, 3, b.token(), "compile"}).ok());
        const mg::Composition compiled = b.score();
        mg::Composition locked = compiled;
        mg::RegionLock bar;
        bar.id = "rl1";
        bar.start = locked.timeMap.barToTick(1);
        bar.end = locked.timeMap.barToTick(2);
        bar.tracks = {locked.tracks.front().id};
        bar.reason = "approved riff";
        if (timingOnly) {
            bar.kinds = mg::kRegionNotes;
            bar.aspect = "time";
        }
        CHECK(mg::setRegionLocks(locked, {bar}).ok());
        CHECK(sameMusic(locked, compiled));
        CHECK(b.edit(locked, "lock bar 2").ok());
        CHECK(b.head().envelope.planState == PlanState::Attached);
        CHECK(b.score().metadata.count(kPlanMirrorKey) == 1);
        CHECK(!mg::orch::wb::offlineProposals(b.score(), 1).proposals.empty());
        const std::string kept = canonical(b.score());

        // A note inside the locked bar: refused when the lock covers its pitch (nothing changes), else the plan detaches.
        const mg::Composition inside = raiseNote(b.score(), true);
        CHECK(!sameMusic(inside, b.score()));
        if (timingOnly) {
            CHECK(b.edit(inside, "raise inside").ok());
            CHECK(b.head().envelope.planState == PlanState::Detached);
            CHECK(b.head().envelope.detachReason == "manual edit: raise inside");
            CHECK(b.undo().ok());
        } else {
            CHECK(CODE(b.edit(inside, "raise inside"), "ws.service.locked"));
        }
        CHECK(canonical(b.score()) == kept && b.head().envelope.planState == PlanState::Attached);

        // A note outside: detached as before, and the lock is still stored.
        const mg::Composition outside = raiseNote(b.score(), false);
        CHECK(!sameMusic(outside, b.score()));
        CHECK(b.edit(outside, "raise outside").ok());
        CHECK(b.head().envelope.planState == PlanState::Detached);
        CHECK(b.head().envelope.detachReason == "manual edit: raise outside");
        CHECK(b.score().metadata.count(kPlanMirrorKey) == 0 && b.score().metadata.count(mg::kRegionLocksKey) == 1);
        CHECK(b.undo().ok());

        // Unlocking changes no music either.
        mg::Composition unlocked = b.score();
        CHECK(mg::setRegionLocks(unlocked, {}).ok());
        CHECK(b.edit(unlocked, "unlock bar 2").ok());
        CHECK(b.head().envelope.planState == PlanState::Attached);
        CHECK(canonical(b.score()) == canonical(compiled));
    }
    return 0;
}

int checkCompileRefusalsAndUndo() {
    Fixture f;
    auto& b = *f.bridge;
    const std::string t0 = b.token();
    CHECK(compilePlan(b, {kPlan, 1, t0, "compile"}).ok());
    CHECK(b.edit(handEdit(b.score()), "hand").ok());
    const std::string handScore = canonical(b.score());
    const std::string tHand = b.token();
    // Stale: prepared against t0.
    CHECK(CODE(compilePlan(b, {kPlan, 2, t0, "stale"}), "ws.service.stale"));
    CHECK(b.token() == tHand);
    // Invalid plan.
    auto bad = compilePlan(b, {"MGL 1\nTRACK {", 1, tHand, "bad"});
    CHECK(CODE(bad, "ws.plan.invalid") && bad.error().message.find("not compiled") != std::string::npos);
    CHECK(CODE(compilePlan(b, {std::string(kMaxDraftTextBytes + 1, 'x'), 1, tHand, "big"}), "ws.plan.too_large"));
    CHECK(CODE(compilePlan(b, {kPlan, 1, "", "no token"}), "ws.bridge.token"));
    // MG-5023: a source with a (made-up) access key makes no version.
    CHECK(CODE(compilePlan(b, {std::string(kPlan) + "\n# sk-ant-fake0123456789\n", 1, tHand, "key"}), "ws.plan.key_text"));
    CHECK(CODE(compilePlan(b, {std::string(kPlan) + "\n# one\\nsk-0123456789abcdef\n", 1, tHand, "key"}), "ws.plan.key_text"));  // behind a written-out escape
    CHECK(b.token() == tHand && canonical(b.score()) == handScore);
    // Explicit compile over the detached plan: a new version, attached; undo restores the hand-edited version exactly.
    CHECK(compilePlan(b, {kPlan, 5, tHand, "recompile"}).ok());
    CHECK(b.head().envelope.planState == PlanState::Attached);
    auto h = f.svc->history("main", 1);
    CHECK(h.ok() && h->front().record.reason == "recompile");
    CHECK(b.undo().ok());
    CHECK(canonical(b.score()) == handScore && b.head().envelope.planState == PlanState::Detached);
    // Read-only.
    f.store.setReadOnly(true);
    CHECK(CODE(compilePlan(b, {kPlan, 5, b.token(), "ro"}), "ws.service.read_only"));
    return 0;
}

// Follow-up F2 (MG-552..557 journeys): a plan that declares LOCK is compiled through the workspace: the compiled music
// is one mgl_compile version and the plan's locks are the person's lock change (kind lock_change) on top of it, so the
// service no longer refuses the compile as a content edit that changes locks. The plan stays attached.
int checkCompileWithPlanLock() {
    Fixture f;
    auto& b = *f.bridge;
    const char* locked =
        "MGL 1\nCOMPOSITION \"Plan lock\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\n"
        "HARMONY { C | Am | F | G; LOCK BAR 2 }\nTRACK BASS { ENGINE bass_root_fifth; ROLE bass }\n";
    const std::string t0 = b.token();
    auto h0 = f.svc->history("main", 50);
    CHECK(h0.ok());
    const std::size_t before = h0->size();
    auto c = compilePlan(b, {locked, 4, t0, "compile locked"});
    if (!c.ok()) std::fprintf(stderr, "compile with LOCK refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
    CHECK(c.ok());
    CHECK(b.head().envelope.planState == PlanState::Attached);
    CHECK(!b.head().envelope.locks.chords.empty());  // the plan's LOCK BAR 2 is stored with the song
    CHECK(b.score().metadata.at(kPlanMirrorKey) == planViewOf(b.head().envelope).planText);
    auto h = f.svc->history("main", 50);
    CHECK(h.ok() && h->size() == before + 2);  // the compiled music, then the plan's locks
    CHECK(h->front().record.reason == "compile locked (locks declared by the plan)");
    CHECK(h.value()[1].record.reason == "compile locked");
    CHECK(h->front().record.author == "user" && h.value()[1].record.author == "user");
    // The music version carries no lock change; the lock version changes no music.
    CHECK(c->token.str() == b.token());
    // Recompiling the same plan over the locked song keeps the locks and needs no second lock version.
    auto again = compilePlan(b, {locked, 4, b.token(), "recompile locked"});
    CHECK(again.ok() || again.error().code == "ws.bridge.noop");
    CHECK(!b.head().envelope.locks.chords.empty());
    // A stale compile with a lock writes nothing.
    const std::string tNow = b.token();
    CHECK(CODE(compilePlan(b, {locked, 9, t0, "stale"}), "ws.service.stale"));
    CHECK(b.token() == tNow);
    return 0;
}

int checkDrafts() {
    Fixture f;
    auto& svc = *f.svc;
    auto empty = latestDrafts(svc, "main");
    CHECK(empty.ok() && empty->all().empty());
    const std::string before = f.bridge->token();
    CHECK(saveDraft(svc, "main", "mgl.source", "MGL 1\n// work in progress\n").ok());
    CHECK(saveDraft(svc, "main", "composer.session", "{\"x\":1}").ok());
    auto d = latestDrafts(svc, "main");
    CHECK(d.ok() && d->get("mgl.source") == std::string("MGL 1\n// work in progress\n") && d->get("composer.session"));
    // A draft never changes the song or its plan.
    auto snap = svc.snapshot("main");
    CHECK(snap.ok() && snap->token.str() == before && snap->envelope.planState == PlanState::None);
    // Round trip and validation.
    auto parsed = DraftBundle::parse(d->dump());
    CHECK(parsed.ok() && parsed->dump() == d->dump());
    DraftBundle bb;
    CHECK(CODE(bb.set("Bad Key", "x"), "ws.draft.key"));
    CHECK(CODE(bb.set("", "x"), "ws.draft.key"));
    CHECK(CODE(bb.set("k", std::string(kMaxDraftTextBytes + 1, 'a')), "ws.draft.limit"));
    for (int i = 0; i < 3; ++i) CHECK(bb.set("k" + std::to_string(i), std::string(kMaxDraftTextBytes, 'a')).ok());
    CHECK(CODE(bb.set("k3", std::string(kMaxDraftTextBytes, 'a')), "ws.draft.limit"));  // MG-5018: the names count, too
    CHECK(CODE(DraftBundle::parse("{\"schema\":\"other/1\"}"), "ws.draft.schema"));
    CHECK(CODE(DraftBundle::parse("not json"), "ws.draft.schema"));
    // A foreign (non-bundle) draft is passed over: the older bundle is still offered (MG-4387), and a save builds on it.
    CHECK(svc.checkpoint("main", CheckpointReason::Manual, std::string("plain text"), Actor::user()).ok());
    auto ignored = latestDrafts(svc, "main");
    CHECK(ignored.ok() && ignored->dump() == d->dump());
    CHECK(saveDraft(svc, "main", "mgl.source", "x").ok());
    CHECK(latestDrafts(svc, "main")->get("mgl.source") == std::string("x"));
    CHECK(latestDrafts(svc, "main")->get("composer.session") == std::string("{\"x\":1}"));
    return 0;
}

// MG-5018: what a branch takes, it gives back. Quotes and line breaks are longer when stored, non-English letters are not.
// [planted: the texts added up instead of the stored form -> stored and not read again]
int checkDraftsStayReadable() {
    Fixture f;
    auto& svc = *f.svc;
    const auto repeated = [](std::string_view s, std::size_t bytes) {
        std::string out;
        while (out.size() + s.size() <= bytes) out += s;
        return out;
    };
    // Each kind of character fills the branch as far as it goes.
    for (const std::string_view s : {std::string_view("\n"), std::string_view("\""), std::string_view("\\"), std::string_view("\t"), std::string_view("\x01"),
                                     std::string_view("\xC3\xA4\xE6\x9B\xB2\xF0\x9F\x8E\xB5"), std::string_view("a \"b\"\r\n")}) {
        // Each kind on a song of its own: a newer empty bundle does not clear a branch, the older texts are still offered (MG-4387).
        Fixture each;
        auto& ws = *each.svc;
        std::map<std::string, std::string> taken;
        bool refused = false;
        for (int i = 0; i < 9 && !refused; ++i) {
            const std::string key = "k" + std::to_string(i), text = repeated(s, kMaxDraftTextBytes / 2);
            const auto saved = saveDraft(ws, "main", key, text);
            if (saved.ok()) taken[key] = text;
            else {
                CHECK(CODE(saved, "ws.draft.limit"));
                refused = true;
            }
            const auto read = latestDrafts(ws, "main");
            CHECK(read.ok() && read->all().size() == taken.size());
            CHECK(read->storedBytes() == read->dump().size() && read->storedBytes() <= kMaxDraftBundleBytes);
            for (const auto& [k, v] : taken) CHECK(read->get(k) == v);
        }
        CHECK(refused);
    }
    // To the byte: the last one that fits is taken, one more is refused and changes nothing.
    DraftBundle full;
    for (int i = 0; i < 3; ++i) CHECK(full.set("k" + std::to_string(i), std::string(kMaxDraftTextBytes, 'a')).ok());
    CHECK(full.set("k3", "").ok());
    const std::size_t room = kMaxDraftBundleBytes - full.storedBytes();
    CHECK(full.set("k3", std::string(room, 'a')).ok() && full.storedBytes() == kMaxDraftBundleBytes && full.dump().size() == kMaxDraftBundleBytes);
    CHECK(DraftBundle::parse(full.dump()).ok());
    CHECK(CODE(full.set("k3", std::string(room - 1, 'a') + "\n"), "ws.draft.limit"));
    CHECK(full.get("k3") == std::string(room, 'a') && full.storedBytes() == full.dump().size());
    full.erase("k1");
    CHECK(full.storedBytes() == full.dump().size());
    // As an earlier version stored them: 4 MiB of texts, whatever they take in the bundle.
    for (const char c : {'a', '\n', '\x01'}) {
        mg::Json drafts = mg::Json::object();
        for (int i = 0; i < 4; ++i) drafts["k" + std::to_string(i)] = mg::Json(std::string(kMaxDraftTextBytes, c));
        mg::Json old = mg::Json::object();
        old["schema"] = mg::Json(kDraftBundleSchema);
        old["drafts"] = std::move(drafts);
        CHECK(svc.checkpoint("main", CheckpointReason::Manual, old.dump(), Actor::user()).ok());
        auto read = latestDrafts(svc, "main");
        CHECK(read.ok() && read->all().size() == 4);
        for (const auto& [k, v] : read->all()) CHECK(v == std::string(kMaxDraftTextBytes, c));
        CHECK(read->storedBytes() == old.dump().size() && read->storedBytes() > kMaxDraftBundleBytes);
        // Longer is refused; the same length and shorter are taken, although the bundle stays above the limit.
        CHECK(CODE(saveDraft(svc, "main", "more", "x"), "ws.draft.limit"));
        CHECK(latestDrafts(svc, "main")->all().size() == 4);
        if (c != 'a') {
            CHECK(saveDraft(svc, "main", "k0", std::string(kMaxDraftTextBytes - 1, c)).ok());
            CHECK(latestDrafts(svc, "main")->get("k0")->size() == kMaxDraftTextBytes - 1);
            CHECK(latestDrafts(svc, "main")->get("k3")->size() == kMaxDraftTextBytes);
        }
    }
    CHECK(CODE(DraftBundle::parse(std::string(kMaxReadableDraftBundleBytes + 1, ' ')), "ws.draft.limit"));
    return 0;
}

// MG-4263: what the song remembers about earlier merges changes no note, so a version that only adds merge.numbers or
// merge.decided keeps the plan attached; a note edit afterwards still detaches it, and another stored setting still
// counts. [planted: the merge keys kept in the comparison -> detached after the merge memory is written]
int checkMergeMemoryKeepsAttached() {
    Fixture f;
    auto& b = *f.bridge;
    CHECK(compilePlan(b, {kPlan, 3, b.token(), "compile"}).ok());
    mg::Composition remembered = b.score();
    remembered.metadata[kMergeNumbersKey] = R"({"r-1":{"notes":{"7":"9"}}})";
    remembered.metadata[kMergeDecidedKey] = R"({"r-1":{"note:7":"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"}})";
    CHECK(sameMusic(remembered, b.score()));
    CHECK(b.edit(remembered, "merge memory only").ok());
    CHECK(b.head().envelope.planState == PlanState::Attached);
    CHECK(b.score().metadata.count(kPlanMirrorKey) == 1);
    CHECK(b.score().metadata.count(kMergeNumbersKey) == 1);
    mg::Composition other = b.score();
    other.metadata["merge.other"] = "x";
    CHECK(!sameMusic(other, b.score()));
    CHECK(b.edit(handEdit(b.score()), "nudge").ok());
    CHECK(b.head().envelope.planState == PlanState::Detached);
    return 0;
}

// MG-4123: words fitted to a part change no note, so the plan stays attached and the workbench keeps its proposals; a
// note edit afterwards still detaches it, and any other stored setting still counts as a change (the hook mark is a
// known limit). [planted: the lyric entries kept in the comparison -> detached after the fit]
int checkFittedWordsKeepAttached() {
    Fixture f;
    auto& b = *f.bridge;
    CHECK(compilePlan(b, {kPlan, 3, b.token(), "compile"}).ok());
    mg::Composition fitted = b.score();
    const mg::StableId lead = fitted.tracks.front().id;
    CHECK(mg::gen::fitLyricToTrack(fitted, lead, "'la-la 'la").ok());
    CHECK(fitted.metadata.count(mg::midi::lyricEntryKey(lead)) == 1);
    CHECK(sameMusic(fitted, b.score()));
    CHECK(b.edit(fitted, "Fit words to melody").ok());
    CHECK(b.head().envelope.planState == PlanState::Attached);
    CHECK(b.score().metadata.count(kPlanMirrorKey) == 1);
    CHECK(b.score().metadata.count(mg::midi::lyricEntryKey(lead)) == 1);
    CHECK(!mg::orch::wb::offlineProposals(b.score(), 1).proposals.empty());
    // A stored setting that is not a lyric entry still counts.
    mg::Composition other = b.score();
    other.metadata["lyric.trackless"] = "x";
    CHECK(!sameMusic(other, b.score()));
    CHECK(b.edit(handEdit(b.score()), "nudge").ok());
    CHECK(b.head().envelope.planState == PlanState::Detached);
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_plan_bridge_core_check) {
    int fails = 0;
    fails += checkCompileAttachesAndEditDetaches();
    fails += checkLockOnlyKeepsAttached();
    fails += checkLockedBarsKeepAttached();
    fails += checkCompileRefusalsAndUndo();
    fails += checkCompileWithPlanLock();
    fails += checkDrafts();
    fails += checkDraftsStayReadable();
    fails += checkMergeMemoryKeepsAttached();
    fails += checkFittedWordsKeepAttached();
    if (fails) {
        std::fprintf(stderr, "workspace_plan_bridge_check: %d group(s) failed\n", fails);
        return 1;
    }
    std::printf("workspace_plan_bridge_check: OK\n");
    return 0;
}
