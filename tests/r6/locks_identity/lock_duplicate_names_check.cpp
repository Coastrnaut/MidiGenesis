// MG-829 (R6-253) Qt-free check core.r6_lock_duplicate_names (spec US2, RP-178 F2-02): two tracks with the same name
// stay independent. The RP-178 duplicate-name song (two tracks named Piano) and the canon fixture (theme_development
// with ECHO renamed LEAD) through the workspace service; SMF import keeps both names with distinct ids; a
// composition-state lock edit by an ambiguous name is refused.
#include "mg_test_main.h"

#include "fixtures.h"
#include "midigenesis/midi/smf.h"

namespace {
using namespace mg829;
namespace ws = mg::ws;
namespace orch = mg::orch;

int checkDuplicatePiano() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "two pianos").take();
    auto main = ws::DocumentBridge::attach(svc).take();
    CHECK(committed(main.edit(dupSong(), "seed")));
    CHECK(committed(main.edit(withLock(main.score(), 1, true), "lock second Piano")));
    // AS1: edit of the unlocked first Piano commits.
    CHECK(committed(main.edit(editNote(main.score(), 0), "edit first Piano")));
    // AS2: tempo-only change commits.
    CHECK(committed(main.edit(tempoOnly(main.score()), "tempo")));
    // AS3: edit of the locked second Piano refused, named by name and position; nothing stored.
    std::size_t n = versions(svc);
    CHECK(refusedWith(main.edit(editNote(main.score(), 1), "edit second Piano"), "ws.service.locked", "track:Piano#2 (track 2 of 2)"));
    CHECK(versions(svc) == n);
    // AS5: a manual edit (not a lock change) that also locks the first Piano is refused.
    CHECK(refusedWith(commitAs(svc, main, withLock(main.score(), 0, true), ws::ChangeKind::ManualEdit, ws::Actor::user()),
                      "ws.service.locked", "lock_change"));
    CHECK(versions(svc) == n);
    // AS4: the person's unlock of only the second Piano commits.
    CHECK(committed(main.edit(withLock(main.score(), 1, false), "unlock second Piano")));
    // AS4: both locked, unlock only the first: commits, the second stays locked.
    CHECK(committed(main.edit(withLock(withLock(main.score(), 0, true), 1, true), "lock both")));
    CHECK(committed(main.edit(withLock(main.score(), 0, false), "unlock first Piano")));
    CHECK(!main.score().tracks[0].locked && main.score().tracks[1].locked);
    CHECK(committed(main.edit(editNote(main.score(), 0), "edit first Piano again")));
    n = versions(svc);
    CHECK(refusedWith(main.edit(editNote(main.score(), 1), "edit second Piano again"), "ws.service.locked", "track:Piano#2"));
    CHECK(versions(svc) == n);
    std::puts("  duplicate Piano: ok");
    return 0;
}

// AS6: canon fixture, ECHO renamed LEAD, the second LEAD locked: a tempo-only change commits.
int checkCanon() {
    Composition canon = canonSong();
    CHECK(canon.tracks.size() == 2);
    CHECK(canon.tracks[0].name == "LEAD" && canon.tracks[1].name == "LEAD");
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "canon").take();
    auto main = ws::DocumentBridge::attach(svc).take();
    CHECK(committed(main.edit(canon, "seed")));
    CHECK(committed(main.edit(withLock(main.score(), 1, true), "lock second LEAD")));
    CHECK(committed(main.edit(tempoOnly(main.score(), 90.0), "tempo")));
    CHECK(committed(main.edit(editNote(main.score(), 0), "edit first LEAD")));
    CHECK(refusedWith(main.edit(editNote(main.score(), 1), "edit second LEAD"), "ws.service.locked", "track:LEAD#2 (track 2 of 2)"));
    std::puts("  canon: ok");
    return 0;
}

// AS7: MIDI import keeps both names and gives each track its own id.
int checkSmfImport() {
    const auto bytes = mg::midi::writeSmf(mg::midi::compositionToSmf(dupSong()));
    auto smf = mg::midi::readSmf(bytes);
    CHECK(smf.ok());
    mg::midi::ImportReport rep;
    auto imported = mg::midi::smfToComposition(smf.value(), rep);
    CHECK(imported.ok());
    const auto& tracks = imported.value().tracks;
    CHECK(tracks.size() == 2);
    CHECK(tracks[0].name == "Piano" && tracks[1].name == "Piano");
    CHECK(tracks[0].id != 0 && tracks[1].id != 0 && tracks[0].id != tracks[1].id);
    std::puts("  smf import: ok");
    return 0;
}

// AS8: a composition-state lock edit by a name shared by two tracks is refused as ambiguous; nothing changes.
int checkAmbiguousName() {
    auto created = orch::CompositionState::create(mg::mgl::Project{mg::mgl::Document{}, dupSong()});
    CHECK(created.ok());
    auto& st = *created.state;
    auto req = orch::requestOn(*st.current(), "user", orch::ChangeKind::LockUpdate);
    orch::LockEdit e;
    e.target = orch::LockTarget::Track;
    e.name = "Piano";
    req.lockEdits = {e};
    auto staged = st.stage(req);
    CHECK(!staged.ok() && staged.error.code == "orch.state.invalid_request");
    CHECK(staged.error.message.find("matches 2 tracks") != std::string::npos);
    CHECK(st.pending().empty() && st.history().size() == 1);
    std::puts("  ambiguous name: ok");
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_lock_duplicate_names_check) {
    if (checkDuplicatePiano() || checkCanon() || checkSmfImport() || checkAmbiguousName()) return 1;
    std::puts("r6_lock_duplicate_names_check: OK");
    return 0;
}
