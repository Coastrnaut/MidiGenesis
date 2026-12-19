// MG-1612 backlog.cap_0223.ac05_branch_create_keeps_playing_take: creating an alternative from a favourite (named
// version) while a take plays makes the new branch the active one (name and id) and leaves the playback exactly as it was
// (owner, material key, position, loop, play state, event log), whether a candidate take or the song plays, or nothing;
// only a branch record and its event are written; refusals leave view, playback and song unchanged. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/favourite_branch.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::ws;
using transport::TransportOwner;
using transport::TransportState;

Composition song(int pitch) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (int i = 0; i < 8; ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = pitch + i % 3;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

bool samePlayback(const TransportState& a, const transport::TransportSnapshot& s, std::size_t eventCount) {
    const auto& b = a.snapshot();
    return b.owner == s.owner && b.label == s.label && b.contentKey == s.contentKey && b.duration == s.duration && b.position == s.position &&
           b.state == s.state && b.loopStart == s.loopStart && b.loopEnd == s.loopEnd && b.stale == s.stale && a.events().size() == eventCount;
}

struct Counts {
    std::size_t versions = 0, events = 0, branches = 0;
    bool operator==(const Counts&) const = default;
};
Counts counts(WorkspaceService& s, MemoryWorkspaceStore& st) {
    return {s.graph().take().size(), st.read().take()->events(1000000).take().size(), s.branches().take().size()};
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(song(60), "first").ok());
    const RevisionId favourite = main.head().revision.id;
    CHECK(svc.nameVersion(favourite.str(), "Chorus v2 good", Actor::user()).ok());
    CHECK(main.edit(song(64), "later").ok());

    SessionView view{"main", main.branchId()};
    // Take 2 of a candidate is playing, half way through, with a loop.
    TransportState player;
    CHECK(player.claim(TransportOwner::CandidateAudition, "take 2", "cand:take2", 20.0).ok());
    CHECK(player.play().ok());
    player.seek(7.5);
    player.setLoop(4.0, 12.0);
    const transport::TransportSnapshot before = player.snapshot();
    const std::size_t eventsBefore = player.events().size();
    const Counts c0 = counts(svc, store);

    auto r = branchFromFavourite(svc, view, player, "chorus v2 good", "chorus-alt", Actor::user());
    CHECK(r.ok());
    // The new branch is active (shown by name and id) and its head is the favourite.
    CHECK(view.branch == "chorus-alt" && view.branchId == r->branch.id);
    CHECK(r->view.branch == "chorus-alt" && r->view.branchId == r->branch.id);
    CHECK(r->branch.head && *r->branch.head == favourite && r->branch.kind == BranchKind::Alternative);
    CHECK(svc.snapshot("chorus-alt").take().revision.id == favourite);
    // The playback is exactly as it was: same take, position, loop and state; no playback event.
    CHECK(samePlayback(player, before, eventsBefore));
    CHECK(r->playing.contentKey == "cand:take2" && r->playing.state == transport::PlayState::Playing && r->playing.position == 7.5);
    // Only the branch record and its event were written.
    const Counts c1 = counts(svc, store);
    CHECK(c1.versions == c0.versions && c1.branches == c0.branches + 1 && c1.events == c0.events + 1);
    CHECK(svc.snapshot("main").take().revision.id == main.head().revision.id);

    // The song of the branch that was active keeps playing too (not reloaded from the new branch).
    TransportState songPlayer;
    CHECK(songPlayer.claim(TransportOwner::Song, "song", "song:" + main.token(), 30.0).ok());
    CHECK(songPlayer.play().ok());
    const auto songBefore = songPlayer.snapshot();
    const std::size_t songEvents = songPlayer.events().size();
    CHECK(branchFromFavourite(svc, view, songPlayer, "Chorus v2 good", "chorus-alt-2", Actor::user()).ok());
    CHECK(view.branch == "chorus-alt-2");
    CHECK(samePlayback(songPlayer, songBefore, songEvents));

    // Nothing playing: stays stopped.
    TransportState idle;
    CHECK(branchFromFavourite(svc, view, idle, "Chorus v2 good", "chorus-alt-3", Actor::user()).ok());
    CHECK(idle.snapshot().owner == TransportOwner::None && idle.snapshot().state == transport::PlayState::Stopped && idle.events().empty());

    // Refusals: view, playback and song unchanged.
    const SessionView kept = view;
    const Counts c2 = counts(svc, store);
    const auto pb = player.snapshot();
    const std::size_t pe = player.events().size();
    CHECK(CODE(branchFromFavourite(svc, view, player, "no such favourite", "x", Actor::user()), "ws.version.unknown"));
    CHECK(!branchFromFavourite(svc, view, player, "Chorus v2 good", "chorus-alt", Actor::user()).ok());  // name taken
    CHECK(!branchFromFavourite(svc, view, player, "Chorus v2 good", "", Actor::user()).ok());            // empty name
    CHECK(view.branch == kept.branch && view.branchId == kept.branchId);
    CHECK(samePlayback(player, pb, pe));
    CHECK(counts(svc, store) == c2);
    return 0;
}

}  // namespace

MG_TEST_MAIN(favourite_branch_check) {
    if (int r = run()) return r;
    std::printf("favourite_branch_check: OK\n");
    return 0;
}
