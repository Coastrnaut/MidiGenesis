// MG-1620 backlog.cap_0225.ac02_oversized_preference_refused_song_saved (Qt-free, links only mg_core).
// A view that is too large (more than 256 hidden tracks, or more than 4096 bytes of saved text) is refused with a message
// that names the view and says the song is not affected; the refusal changes no version, event or decision, the earlier
// view stays, and song changes are saved before and after it in the same session. A view of exactly 4096 bytes is kept.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/shell/view_session.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;
using namespace mg::ws;

namespace {
struct Counts {
    std::uint64_t seq = 0;
    std::size_t events = 0;
    std::size_t versions = 0;  // entries of the history
    std::string head;
};
bool countsOf(MemoryWorkspaceStore& store, WorkspaceService& s, Counts& out) {
    auto rd = store.read();
    if (!rd.ok()) return false;
    const auto seq = rd.value()->maxSequence();
    const auto evs = rd.value()->events(100000);
    const auto snap = s.snapshot("main");
    const auto history = s.history("main", kMaxHistoryLimit);
    if (!seq.ok() || !evs.ok() || !snap.ok() || !history.ok()) return false;
    out = {seq.value(), evs.value().size(), history->size(), snap->token.str()};
    return true;
}
bool commitNote(WorkspaceService& s, int pitch, const char* reason) {
    auto snap = s.snapshot("main");
    if (!snap.ok()) return false;
    mg::Composition score = snap->envelope.score;
    if (score.tracks.empty()) {
        mg::Track t;
        t.id = score.allocateId();
        t.name = "Keys";
        score.tracks.push_back(t);
    }
    mg::Note n;
    n.id = score.allocateId();
    n.start = 480 * pitch;
    n.duration = 480;
    n.pitch = pitch;
    score.tracks[0].notes.push_back(n);
    score.tracks[0].sortEvents();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(score).take();
    r.kind = ChangeKind::ManualEdit;
    r.reason = reason;
    return s.commit(r, Actor::user()).ok();
}
bool headHasPitch(WorkspaceService& s, int pitch) {
    const auto snap = s.snapshot("main");
    if (!snap.ok()) return false;
    for (const auto& t : snap->envelope.score.tracks)
        for (const auto& n : t.notes)
            if (n.pitch == pitch) return true;
    return false;
}
bool namesViewOnly(const std::string& msg, const std::string& code) {
    return msg.find("view") != std::string::npos && msg.find("the song itself is not affected") != std::string::npos &&
           msg.find(code) != std::string::npos;
}
}  // namespace

MG_TEST_MAIN(view_oversize_check) {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Oversized view song");
    CHECK(svc.ok());
    auto& s = svc.value();
    auto branches = s.branches();
    CHECK(branches.ok() && !branches->empty());
    const std::string scope = viewScopeForBranch(branches->front().id.str());
    // Version 1 (one note) and the earlier view V1.
    CHECK(commitNote(s, 60, "version 1"));
    ViewSession v1;
    v1.scrollX = 1234;
    v1.hiddenTracks = {3};
    const auto v1Text = encodeViewSession(v1);
    CHECK(v1Text.ok());
    CHECK(s.setViewPreference(scope, std::string(kViewSessionKey), v1Text.value()).ok());
    Counts before;
    CHECK(countsOf(store, s, before));

    // (a) more than 256 hidden tracks: refused at encoding with shell.view.too_large; nothing is trimmed.
    ViewSession wide = v1;
    wide.hiddenTracks.clear();
    for (StableId id = 1; id <= StableId(kViewSessionMaxTracks) + 1; ++id) wide.hiddenTracks.push_back(id);
    const auto wideText = encodeViewSession(wide);
    CHECK(!wideText.ok());
    CHECK(wideText.error().code == "shell.view.too_large");
    const std::string m1 = viewNotSavedMessage(wideText.error().code);
    CHECK(namesViewOnly(m1, "shell.view.too_large"));
    // exactly 256 hidden tracks is not over the limit (the limit is inclusive).
    ViewSession atLimit = wide;
    atLimit.hiddenTracks.pop_back();
    CHECK(encodeViewSession(atLimit).ok());

    // (b) more than 4096 bytes of saved text: the service refuses with ws.service.view_value.
    const std::string bigText(kViewSessionMaxBytes + 1, 'v');
    const Status big = s.setViewPreference(scope, std::string(kViewSessionKey), bigText);
    CHECK(!big.ok());
    CHECK(big.error().code == "ws.service.view_value");
    const std::string m2 = viewNotSavedMessage(big.error().code);
    CHECK(namesViewOnly(m2, "ws.service.view_value"));

    // The refusals changed nothing: no version, no event, the same head, and V1 reads back.
    Counts afterRefusal;
    CHECK(countsOf(store, s, afterRefusal));
    CHECK(afterRefusal.seq == before.seq);
    CHECK(afterRefusal.versions == before.versions);
    CHECK(afterRefusal.events == before.events);
    CHECK(afterRefusal.head == before.head);
    const auto kept = s.viewPreference(scope, std::string(kViewSessionKey));
    CHECK(kept.ok() && kept->has_value() && kept->value() == v1Text.value());

    // (c) song changes are still saved in the same session.
    CHECK(commitNote(s, 64, "version 2"));
    Counts afterSave;
    CHECK(countsOf(store, s, afterSave));
    CHECK(afterSave.seq > afterRefusal.seq);
    CHECK(afterSave.versions == before.versions + 1);  // exactly one more version
    CHECK(afterSave.head != afterRefusal.head);
    CHECK(headHasPitch(s, 60) && headHasPitch(s, 64));

    // (d) a view text of exactly 4096 bytes is kept (the limit is inclusive).
    const std::string edge(kViewSessionMaxBytes, 'e');
    CHECK(s.setViewPreference(scope, std::string(kViewSessionKey), edge).ok());
    CHECK(s.viewPreference(scope, std::string(kViewSessionKey)).value().value() == edge);
    Counts afterEdge;
    CHECK(countsOf(store, s, afterEdge));
    CHECK(afterEdge.seq == afterSave.seq && afterEdge.head == afterSave.head);

    std::printf("view_oversize_check: OK (2 oversized views refused with the view message, 2 versions saved, 4096 bytes kept)\n");
    return 0;
}
