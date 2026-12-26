// MG-4888 (core.rejected_proposal_records): which records reject a version. In memory, Qt-free, offline. A version is refused
// for promotion when the newest of candidate.rejected, studio.proposal.rejected and candidate.reinstated is a rejection; the
// kind decides, so a damaged record still refuses. The window's list and history read the older command-line record too, and
// the two records of one decision are one entry of the history.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

Composition song(int pitch) {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

bool append(ws::MemoryWorkspaceStore& store, const char* kind, const std::string& subject, const std::string& payload, std::int64_t ms) {
    auto tx = store.write();
    if (!tx.ok()) return false;
    auto id = ws::processIdGenerator().next<ws::IdKind::Event>();
    return tx.value()->appendEvent(ws::EventRecord{id.value(), kind, subject, payload, ws::UtcTime{ms}}).ok() && tx.value()->commit().ok();
}

std::string commandRecord(const std::string& id, const std::string& hash) {
    Json j = Json::object();
    j["schema"] = "mg.studio.proposal/1";
    j["id"] = id;
    j["candidate_hash"] = hash;
    j["state"] = "rejected";
    j["reason"] = "too busy";
    return j.dump();
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Records");
    CHECK(created.ok());
    auto& s = created.value();
    {
        auto person = ws::DocumentBridge::attach(s).take();
        CHECK(person.edit(song(40), "seed").ok());
    }
    const auto candidate = [&](const char* name, int pitch) {
        auto head = s.snapshot("main").value();
        Composition c = head.envelope.score;
        c.tracks[0].notes[0].pitch = pitch;
        return ws::saveCandidate(s, head, name, ws::envelopeFromScore(c).value(), "bass_specialist", "idea").value();
    };
    const auto refusal = [&](const ws::SavedCandidate& c) {
        auto staged = ws::stagePromotion(s, "main", c.revision.str(), c.hash);
        return staged.ok() ? std::string() : staged.error().code;
    };

    // An older program's record alone.
    const auto a = candidate("candidate/a", 43);
    const std::string aId = a.revision.str();
    CHECK(refusal(a).empty());
    CHECK(append(store, "studio.proposal.rejected", aId, commandRecord(aId, a.hash), 1700000100000));
    CHECK(refusal(a) == "ws.promote.rejected");
    auto d = orch::candidateDisposition(s, a.revision);
    CHECK(d.ok() && d->rejected && d->history.size() == 1);
    CHECK(d->history[0].rationale == "too busy" && d->history[0].actor == "user" && d->candidateHash == a.hash);
    auto all = orch::rejectedCandidates(s);
    CHECK(all.ok() && all->size() == 1 && all->front().candidate == a.revision);
    // Already rejected; then withdrawn: open again everywhere.
    ws::IdGenerator& ids = ws::processIdGenerator();
    auto twice = orch::rejectCandidate(s, ids, {aId, a.hash}, "again", ws::Actor::user(), ws::UtcTime{1700000150000});
    CHECK(!twice.ok() && twice.error().code == "cand.reject.already");
    auto back = orch::reinstateCandidate(s, ids, a.revision, "yes", ws::Actor::user(), ws::UtcTime{1700000200000});
    CHECK(back.ok() && !back->rejected && back->history.size() == 2);
    CHECK(refusal(a).empty());
    CHECK(orch::rejectedCandidates(s)->empty());

    // Both records of one decision: one entry; the payload builder gives the window's record.
    const auto b = candidate("candidate/b", 45);
    const std::string bId = b.revision.str();
    CHECK(append(store, ws::kCandidateRejectedEvent, bId, orch::rejectionPayload(b.revision, b.hash, {}, ws::Actor::user(), "too busy"), 1700000300000));
    CHECK(append(store, ws::kStudioProposalRejectedEvent, bId, commandRecord(bId, b.hash), 1700000300000));
    d = orch::candidateDisposition(s, b.revision);
    CHECK(d.ok() && d->rejected && d->history.size() == 1 && d->history[0].rationale == "too busy");
    CHECK(refusal(b) == "ws.promote.rejected");

    // A damaged record of either kind refuses the promotion, is shown as a rejection without a reason, and can be withdrawn.
    int pitch = 47;
    for (const char* kind : {ws::kStudioProposalRejectedEvent, ws::kCandidateRejectedEvent}) {
        for (const char* damaged : {"{\"schema\":\"other\"}", "{\"schema\":"}) {
            const auto c = candidate(("candidate/c" + std::to_string(pitch)).c_str(), pitch);
            ++pitch;
            CHECK(append(store, kind, c.revision.str(), damaged, 1700000400000));
            CHECK(refusal(c) == "ws.promote.rejected");
            d = orch::candidateDisposition(s, c.revision);
            CHECK(d.ok() && d->rejected && d->history.size() == 1 && d->history[0].kind == "rejected" && d->history[0].rationale.empty());
            CHECK(orch::rejectionOptions(s, c.revision)->canReinstate);
            all = orch::rejectedCandidates(s);
            CHECK(all.ok() && all->size() == 2 && all->front().candidate == c.revision && all->back().candidate == b.revision);
            back = orch::reinstateCandidate(s, ids, c.revision, "", ws::Actor::user(), ws::UtcTime{1700000500000});
            CHECK(back.ok() && !back->rejected && back->history.size() == 2);
            CHECK(refusal(c).empty());
        }
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(rejected_proposal_records_check) {
    if (run() != 0) return 1;
    std::printf("rejected_proposal_records_check: OK\n");
    return 0;
}
