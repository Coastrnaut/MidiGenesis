// MG-2901 (core.decided_drafts): the drafts that the song's versions took, and what follows for the waiting rows of a saved
// composer session: applied, withdrawn, unknown or unchanged. In memory, Qt-free, offline, scripted music.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/decided_drafts.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/workbench_bridge.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;

namespace {

struct Song {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    ws::WorkspaceService service = ws::WorkspaceService::create(store, "Decided drafts", ids).take();
    ws::DocumentBridge person = ws::DocumentBridge::attach(service).take();
    ws::SessionRecord session;

    // A stored draft on the head of main: the bass note of each bar in `bars` raised by `by`; a waiting row of the session.
    int propose(const std::string& id, std::initializer_list<std::size_t> bars, int by) {
        const auto head = service.snapshot("main").take();
        Composition music = head.envelope.score;
        for (const std::size_t bar : bars) music.tracks[0].notes[bar].pitch += by;
        auto env = ws::envelopeWithScore(head.envelope, music, "draft " + id);
        CHECK(env.ok());
        auto saved = ws::saveCandidate(service, head, "session/" + id, env.value(), "bass_specialist", "draft " + id);
        CHECK(saved.ok());
        ws::SessionProposalRecord row;
        row.id = id;
        row.role = "bass_specialist";
        row.status = "staged";
        row.baseToken = head.token.str();
        row.candidateRevision = saved->revision;
        row.candidateHash = saved->hash;
        row.candidateBranch = saved->branch;
        session.proposals.push_back(row);
        return 0;
    }
    int start() {
        CHECK(person.edit(mgtest::modeSong(), "seed").ok());
        return 0;
    }
    std::string head() { return service.snapshot("main").take().token.str(); }
    ws::BranchId main() { return service.snapshot("main").take().branch.id; }
    // The statuses after the correction, in order.
    std::string seen(const ws::BranchId& branch) {
        auto decided = ws::decidedDrafts(*store.read().take());
        if (!decided.ok()) return decided.error().code;
        ws::SessionRecord copy = session;
        ws::correctDecided(copy, decided.value(), branch);
        std::string out;
        for (const auto& p : copy.proposals) out += (out.empty() ? "" : " ") + p.status;
        return out;
    }
};

// The approval stopped after its version: the approved row is applied, the others withdrawn; also after an edit and an undo.
int approvalNamesItsDraft() {
    Song s;
    if (s.start() || s.propose("p1", {2}, 3) || s.propose("p2", {3}, 5)) return 1;
    CHECK(s.seen(s.main()) == "staged staged");  // stopped before the version
    const auto& p = s.session.proposals[0];
    s.store.failNextCommitForTest();
    CHECK(!ws::acceptStoredCandidate(s.person, *p.candidateRevision, p.candidateHash, p.baseToken, "approve").ok());
    CHECK(s.seen(s.main()) == "staged staged");
    CHECK(ws::acceptStoredCandidate(s.person, *p.candidateRevision, p.candidateHash, p.baseToken, "approve").ok());
    CHECK(s.seen(s.main()) == "applied withdrawn");
    CHECK(s.person.undo().ok());
    CHECK(s.seen(s.main()) == "applied withdrawn");
    CHECK(s.person.refresh().ok());
    Composition later = s.service.snapshot("main").take().envelope.score;
    later.tracks[0].notes[2].pitch += 1;
    CHECK(s.person.edit(later, "by hand").ok());
    CHECK(s.seen(s.main()) == "applied withdrawn");
    // Made on the newer version: it waits.
    if (s.propose("p3", {5}, 2)) return 1;
    CHECK(s.seen(s.main()) == "applied withdrawn staged");
    // On another branch nothing was approved.
    auto other = s.service.createBranch("other", ws::BranchKind::Alternative, "main", ws::Actor::user());
    CHECK(other.ok());
    CHECK(s.seen(other->id) == "staged staged staged");
    // Decided rows are kept.
    s.session.proposals[0].status = "rejected";
    s.session.proposals[1].status = "withdrawn";
    CHECK(s.seen(s.main()) == "rejected withdrawn staged");
    return 0;
}

// MG-2900 with a stop between the rejection's record and the session's: the row is rejected. Taken before, it stays applied;
// restored, it waits again; a row that is only stale isn't called rejected.
int rejectedMeanwhile() {
    Song s;
    if (s.start() || s.propose("p1", {2}, 3) || s.propose("p2", {3}, 5) || s.propose("p3", {5}, 2)) return 1;
    const auto& p = s.session.proposals;
    const auto reject = [&](const ws::SessionProposalRecord& r) {
        return orch::rejectCandidate(s.service, s.ids, {r.candidateRevision->str(), r.candidateHash}, "no", ws::Actor::user(), ws::UtcTime{1700000900000}).ok();
    };
    CHECK(reject(p[1]));
    CHECK(s.seen(s.main()) == "staged rejected staged");
    CHECK(orch::reinstateCandidate(s.service, s.ids, *p[1].candidateRevision, "", ws::Actor::user(), ws::UtcTime{1700001000000}).ok());
    CHECK(s.seen(s.main()) == "staged staged staged");
    CHECK(reject(p[1]));
    CHECK(s.person.refresh().ok());
    CHECK(ws::acceptStoredCandidate(s.person, *p[0].candidateRevision, p[0].candidateHash, p[0].baseToken, "approve").ok());
    CHECK(s.seen(s.main()) == "applied rejected withdrawn");
    CHECK(reject(p[0]));  // in the song already: the row keeps the first fact
    CHECK(s.seen(s.main()) == "applied rejected withdrawn");
    return 0;
}

// A hand edit takes nothing. An approval that names no draft: unknown, only for rows made on the version it replaced.
int noDraftNamed() {
    Song s;
    if (s.start() || s.propose("p1", {2}, 3)) return 1;
    Composition music = s.service.snapshot("main").take().envelope.score;
    music.tracks[0].notes[7].pitch += 1;
    CHECK(s.person.edit(music, "by hand").ok());
    CHECK(s.seen(s.main()) == "staged");
    if (s.propose("p2", {3}, 5)) return 1;
    music.tracks[0].notes[3].pitch += 5;  // the same notes as p2: still not guessed
    CHECK(s.person.approve(music, s.head(), "an older program's approval").ok());
    CHECK(s.seen(s.main()) == std::string("staged ") + ws::kUnknownProposal);
    return 0;
}

// Promotions take their candidate, whole and limited to bars; an ordinary merge does not.
int promotions() {
    for (const bool limited : {false, true}) {
        Song s;
        if (s.start() || s.propose("p1", {2, 9}, 3)) return 1;
        const auto& p = s.session.proposals[0];
        ws::MergeScope scope;
        if (limited) scope.begin = 0, scope.end = 5 * mgtest::kModeBar;
        auto staged = ws::stagePromotion(s.service, "main", p.candidateRevision->str(), p.candidateHash, scope);
        CHECK(staged.ok() && staged->merge.partial() == limited);
        CHECK(ws::commitPromotion(s.person, staged.value(), "promote").ok());
        auto decided = ws::decidedDrafts(*s.store.read().take());
        CHECK(decided.ok() && decided->unnamed.empty());
        const auto taken = decided->taken.find(*p.candidateRevision);
        CHECK(taken != decided->taken.end() && taken->second.size() == 1 && !taken->second[0].chosenParts);
        CHECK(taken->second[0].version == s.service.snapshot("main").take().revision.id);
        CHECK(s.seen(s.main()) == "applied");
    }
    Song s;
    if (s.start() || s.propose("p1", {2}, 3)) return 1;
    const auto& p = s.session.proposals[0];
    auto staged = ws::stageMerge(s.service, "main", p.candidateRevision->str(), {});
    CHECK(staged.ok());
    CHECK(s.person.merge(staged->proposed, staged->currentToken, {*p.candidateRevision}, "an ordinary merge").ok());
    auto decided = ws::decidedDrafts(*s.store.read().take());
    CHECK(decided.ok() && decided->taken.empty() && decided->unnamed.empty());
    return 0;
}

// A commit record that can't be read is an error, never a guess.
int damaged() {
    Song s;
    if (s.start() || s.propose("p1", {2}, 3)) return 1;
    auto tx = s.store.write();
    CHECK(tx.ok());
    CHECK(tx.value()->appendEvent(ws::EventRecord{s.ids.next<ws::IdKind::Event>().value(), "revision.committed", s.main().str(), "{", ws::UtcTime{1700000000000}}).ok());
    CHECK(tx.value()->commit().ok());
    tx.value().reset();
    CHECK(s.seen(s.main()) == "ws.decided.damaged");
    return 0;
}

}  // namespace

MG_TEST_MAIN(decided_drafts_check) {
    if (approvalNamesItsDraft() + rejectedMeanwhile() + noDraftNamed() + promotions() + damaged()) return 1;
    std::printf("decided_drafts_check: OK\n");
    return 0;
}
