// MG-2435 (R8-162 AC-1, extends MG-322): the same proposal accepted through the command line, through the calls that the
// studio window makes, and as a selection of every bar gives the same song, byte for byte. Songs in memory, no provider.
#include "mg_test_main.h"

#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "reports_common.h"
#include "studio_proposal_records.h"

using namespace reports;
using namespace mg;

namespace {

Composition bandSong() {
    Composition c;
    addTrack(c, "Bass", TrackRole::Bass);
    addTrack(c, "Lead", TrackRole::Lead);
    play(c, 0, 1, 8, 4, 36);
    play(c, 1, 1, 8, 4, 72);
    for (int bar = 1; bar <= 8; ++bar) addChord(c, bar, 0);
    return c;
}

struct Proposal {
    std::string id, hash;
};
// A waiting proposal on a draft of its own, recorded as `studio role run` records it: other notes in bars 2 and 6.
Proposal propose(Song& song) {
    auto svc = song.service();
    const std::string base = svc.snapshot("main").value().revision.id.str(), branch = "proposal-bass";
    EXPECT(svc.createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user()).ok(), "a draft");
    Composition c = song.notes(branch);
    for (Note& n : c.tracks[0].notes)
        if (n.start == c.timeMap.barToTick(1) || n.start == c.timeMap.barToTick(5)) n.pitch += 2;
    ws::ChangeRequest req{branch, svc.snapshot(branch).value().token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::AgentPatch, "bass", "song", {}};
    const auto done = svc.commit(req, ws::Actor::agent("bass_specialist"));
    EXPECT(done.ok(), "the proposal is stored" + (done.ok() ? std::string() : ": " + done.error().message));
    if (!done.ok()) return {};
    st::ProposalRecord r;
    r.id = done->revision.str();
    r.role = "bass_specialist";
    r.task = "bass";
    r.baseRevision = base;
    r.candidateBranch = branch;
    r.candidateHash = song.head(branch).revision.envelopeHash;
    r.tool = "song_propose";
    const Json none = Json::object();
    auto fresh = song.service();
    st::Invocation inv(fresh, none);
    EXPECT(st::appendProposalEvent(inv, st::kProposalStagedEvent, r).ok(), "the proposal waits");
    return {r.id, r.candidateHash};
}

std::string scoreBytes(Song& song) { return toJson(song.notes()).dump(); }
std::string operation(Song& song) {
    auto svc = song.service();
    return svc.revisionMetadata(song.head().revision.id.str()).value().operation;
}

void parity() {
    Song line(bandSong()), window(bandSong()), selection(bandSong());
    const std::string start = scoreBytes(line);
    EXPECT(start == scoreBytes(window) && start == scoreBytes(selection), "the three songs start equal");

    const Proposal a = propose(line);
    const Answer accepted = line.studio({"proposals", "accept", a.id, "--base", line.head().revision.id.str()});
    EXPECT(accepted.code == 0 && accepted.result()["applied"].asBool(), "the command line accepts: " + accepted.text());

    const Proposal b = propose(window);
    {
        auto svc = window.service();
        auto person = ws::DocumentBridge::attach(svc).take();
        const auto staged = ws::stagePromotion(svc, "main", b.id, b.hash);
        EXPECT(staged.ok() && staged->merge.clean(), "the window's preview is clean");
        if (!staged.ok()) return;
        const auto done = ws::commitPromotion(person, staged.value(), "accept");
        EXPECT(done.ok(), "the window accepts" + (done.ok() ? std::string() : ": " + done.error().message));
    }

    const Proposal c = propose(selection);
    {
        auto svc = selection.service();
        auto person = ws::DocumentBridge::attach(svc).take();
        const auto part = orch::previewSelection(svc, "main", c.id, c.hash, {{}, 1, 8, false, false});
        EXPECT(part.ok() && part->safe(), "every bar can be taken");
        if (!part.ok()) return;
        const auto done = orch::acceptSelection(person, part.value(), part->previewHash, "accept every bar");
        EXPECT(done.ok(), "the selection is accepted" + (done.ok() ? std::string() : ": " + done.error().message));
    }

    EXPECT(a.hash == b.hash && a.hash == c.hash, "the three proposals are the same music");
    const std::string want = scoreBytes(line);
    EXPECT(want != start, "the proposal changed the song");
    EXPECT(scoreBytes(window) == want, "the window gives the same song as the command line");
    EXPECT(scoreBytes(selection) == want, "a selection of every bar gives the same song");
    EXPECT(operation(line) == operation(window), "the same kind of version: " + operation(line) + ", " + operation(window));
}

}  // namespace

MG_TEST_MAIN_ARGS(workspace_parity_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode != "parity") {
        std::printf("usage: workspace_parity_check parity\n");
        return 2;
    }
    try {
        parity();
    } catch (const std::exception& e) {
        std::printf("FAIL exception: %s\n", e.what());
        return 1;
    }
    return finish("workspace_parity_check", mode);
}
