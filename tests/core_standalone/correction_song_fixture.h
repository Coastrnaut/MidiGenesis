#pragma once
// MG-4981: a song with one stored candidate of the bass, and the correction "raise its added note by two", for the kill test of a
// correction: the program that is killed stores it (tests/tools/workspace_crash_child.cpp), and after the restart
// tests/workspace_qt/test_workspace_crash.cpp asks for the same one again. Scripted music only; nothing is sent.
#include <string>

#include "midigenesis/orchestration/inline_correction.h"
#include "session_mode_fixture.h"

namespace mgtest {

// Fills the new workspace `song` and returns its stored candidate, the original of the correction.
inline Result<orch::StoredCandidate> correctionSong(ws::WorkspaceStore& store, ws::WorkspaceService& song) {
    auto person = ws::DocumentBridge::attach(song);
    if (!person.ok()) return person.error();
    if (auto e = person.value().edit(modeSong(), "seed"); !e.ok()) return e.error();
    orch::SessionService sessions(store, ws::processIdGenerator(), StepClock{});
    auto sid = createModeSession(sessions, ws::SessionMode::Guided, "main");
    if (!sid.ok()) return sid.error();
    return produceCandidate(song, sessions, sid.value(), "bass@s01", "main");
}

// What the correction panel's button does: the request, then the corrected candidate with its link.
inline Result<orch::ChildCandidate> correctOriginal(ws::WorkspaceService& song, ws::IdGenerator& ids, const std::string& original) {
    auto parent = orch::loadCandidate(song, original);
    if (!parent.ok()) return parent.error();
    const Composition& score = parent.value().envelope.score;
    orch::RegionInstruction wish;
    wish.text = "Raise the passing tone.";
    wish.fromBar = wish.toBar = 1;
    wish.tracks = {"Bass"};
    wish.role = "bass_specialist";
    for (const auto& n : score.tracks[0].notes)
        if (n.start == kModeBar / 2) wish.notes = {n.id};
    const ws::UtcTime at{1700000200000};
    auto request = orch::requestCorrection(song, ids, original, wish, orch::TaskActor::user(), at);
    if (!request.ok()) return request.error();
    auto raised = orch::nativeCorrectionPatch(score, wish, {orch::NativeCorrectionKind::Transpose, 2});
    if (!raised.ok()) return raised.error();
    return orch::storeCorrectionCandidate(song, ids, request.value().id, raised.value().patch,
                                          {"bass_specialist", "offline", "native-correction:transpose", false}, at);
}

}  // namespace mgtest
