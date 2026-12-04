// MG-829 (R6-253) Qt-free check core.r6_lock_by_track_id (spec US1): a track lock protects exactly the track it was set
// on, identified by its track id; the name only describes it. Shared lock check, workspace service (person and agent)
// and composition-state lock edits by track id; refusal text names the track by name and position.
#include "mg_test_main.h"

#include "fixtures.h"
#include "midigenesis/core/region_locks.h"

namespace {
using namespace mg829;
namespace ws = mg::ws;
namespace orch = mg::orch;

bool has(const std::vector<std::string>& v, const std::string& k) { return std::find(v.begin(), v.end(), k) != v.end(); }

// The shared lock check (orch::lockViolations) and its refusal text.
int checkLockCheck() {
    const Composition base = withLock(songOf({"Bass", "Lead"}), 1, true);
    // AS1: an edit of the unlocked Bass is no violation.
    CHECK(orch::lockViolations(base, editNote(base, 0)).empty());
    // AS2: an edit of the locked Lead is one, named by name; the refusal text adds its position.
    auto v = orch::lockViolations(base, editNote(base, 1));
    CHECK(v.size() == 1 && v[0] == "track:Lead");
    CHECK(mg::describeLockViolations(base, v) == "track:Lead (track 2 of 2)");
    // AS3: renaming the locked track alters it.
    Composition renamed = base;
    renamed.tracks[1].name = "Solo";
    CHECK(has(orch::lockViolations(base, renamed), "track:Lead"));
    // Identity, not name: Bass renamed Lead (now listed first) leaves the locked Lead untouched.
    Composition clash = base;
    clash.tracks[0].name = "Lead";
    CHECK(orch::lockViolations(base, clash).empty());
    // Reordering tracks keeps the identity of the locked track.
    Composition swapped = base;
    std::swap(swapped.tracks[0], swapped.tracks[1]);
    CHECK(orch::lockViolations(base, swapped).empty());
    // Deleting the locked track is a violation.
    Composition gone = base;
    gone.tracks.pop_back();
    CHECK(has(orch::lockViolations(base, gone), "track:Lead"));
    // Exempt by the violation key or by the identity key ("trackid:<id>").
    Composition unlocked = withLock(base, 1, false);
    CHECK(has(orch::lockViolations(base, unlocked), "track:Lead"));
    CHECK(orch::lockViolations(base, unlocked, {"track:Lead"}).empty());
    CHECK(orch::lockViolations(base, unlocked, {orch::trackIdentityKey(base, 1)}).empty());
    CHECK(orch::trackIdentityKey(base, 1) == "trackid:" + std::to_string(base.tracks[1].id));
    CHECK((orch::lockedTrackKeys(base) == std::set<std::string>{"trackid:" + std::to_string(base.tracks[1].id)}));
    // Names with '#' and non-ASCII names are still named with their position.
    const Composition odd = withLock(withLock(songOf({"A#2", "Fl\xC3\xB6te"}), 0, true), 1, true);
    auto w = orch::lockViolations(odd, editNote(editNote(odd, 0), 1));
    CHECK(w.size() == 2);
    CHECK(mg::describeLockViolations(odd, w) == "track:A#2 (track 1 of 2), track:Fl\xC3\xB6te (track 2 of 2)");
    std::puts("  lock check: ok");
    return 0;
}

// Workspace service: the person's edits and lock changes, and an agent's proposal on a draft branch.
int checkWorkspace() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "lock identity").take();
    auto main = ws::DocumentBridge::attach(svc).take();
    CHECK(committed(main.edit(songOf({"Bass", "Lead"}), "seed")));
    CHECK(committed(main.edit(withLock(main.score(), 1, true), "lock Lead")));
    // AS1
    CHECK(committed(main.edit(editNote(main.score(), 0), "edit Bass")));
    // AS2: refused, named by name and position, nothing stored.
    const std::size_t n = versions(svc);
    CHECK(refusedWith(main.edit(editNote(main.score(), 1), "edit Lead"), "ws.service.locked", "track:Lead (track 2 of 2)"));
    CHECK(versions(svc) == n);
    // AS3: rename of the locked track refused.
    Composition renamed = main.score();
    renamed.tracks[1].name = "Solo";
    CHECK(refusedWith(main.edit(renamed, "rename Lead"), "ws.service.locked", "track:Lead"));
    // AS4: an agent's proposal that unlocks Lead (draft branch) is refused; the person's unlock commits.
    CHECK(svc.createBranch("draft-829", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    auto draft = ws::DocumentBridge::attach(svc, "draft-829").take();
    CHECK(refusedWith(commitAs(svc, draft, withLock(draft.score(), 1, false), ws::ChangeKind::AgentPatch, ws::Actor::agent("arranger"),
                               "draft-829"),
                      "ws.service.not_permitted"));
    CHECK(committed(main.edit(withLock(main.score(), 1, false), "unlock Lead")));
    CHECK(committed(main.edit(editNote(main.score(), 1), "edit Lead")));
    std::puts("  workspace: ok");
    return 0;
}

// AS5: composition-state lock edits name the track by id.
int checkCompositionState() {
    auto created = orch::CompositionState::create(mg::mgl::Project{mg::mgl::Document{}, dupSong()});
    CHECK(created.ok());
    auto& st = *created.state;
    const StableId second = st.current()->project.score.tracks[1].id;
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.trackId = second;
    req.lockEdits = {e};
    auto staged = st.stage(req);
    if (!staged.ok()) std::fprintf(stderr, "  stage: %s: %s\n", staged.error.code.c_str(), staged.error.message.c_str());
    CHECK(staged.ok());
    CHECK(st.approve({staged.pending->id, staged.pending->baseRevision, "user"}).ok());
    const auto& tracks = st.current()->project.score.tracks;
    CHECK(!tracks[0].locked && tracks[1].locked);
    // Unlock by id as well; an unknown id is refused.
    auto un = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    e.locked = false;
    un.lockEdits = {e};
    auto s2 = st.stage(un);
    CHECK(s2.ok());
    CHECK(st.approve({s2.pending->id, s2.pending->baseRevision, "user"}).ok());
    CHECK(!st.current()->project.score.tracks[1].locked);
    auto bad = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    e.trackId = 999999;
    bad.lockEdits = {e};
    CHECK(st.stage(bad).error.code == "orch.state.invalid_request");
    std::puts("  composition state: ok");
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_lock_by_track_id_check) {
    if (checkLockCheck() || checkWorkspace() || checkCompositionState()) return 1;
    std::puts("r6_lock_by_track_id_check: OK");
    return 0;
}
