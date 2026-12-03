// Qt-free reject-and-retain check (MG-509): links only mg_core and runs in every preset including core-only.
// Three MG-363 candidates (A, B, C) are stored; A is kept as an alternative (MG-507). Rejecting B adds exactly one
// candidate.rejected record and changes nothing else (every revision, branch, blob and other event identical); the
// disposition and its ordered history survive reopening; restore and reject again append records in order; a rejected
// candidate can still be kept as an alternative; refusals (double reject, restore when open, assistant, read-only, long
// reason) store nothing. Options: rejected B (nothing else uses it) offers restore and an exact MG-389 cleanup plan;
// rejected A (kept as an alternative) offers restore but not cleanup, with reasons; the MG-389 list marks both rejected
// with eligibility unchanged; the confirmed cleanup removes exactly B's previewed plan, B's records survive, and
// restoring B afterwards is refused.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

Result<StoredCandidate> storeOne(ws::WorkspaceService& s, const ws::TaskId& task, int pitch, std::int64_t ms) {
    const auto base = s.snapshot("main").value();
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, 2 * kBar + 960, 240, 90}};
    const auto r = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
    return storeIngestedCandidate(s, ws::processIdGenerator(), task, CandidateProvenance{"bass_specialist", "offline", "", false}, base, r,
                                  ws::UtcTime{ms});
}

// Everything but rejection records.
struct Material {
    std::vector<std::string> revisions, branches;
    std::size_t blobs = 0, blobBytes = 0, otherEvents = 0, rejectionEvents = 0;
    bool operator==(const Material&) const = default;
};
Material material(ws::WorkspaceService& s, ws::MemoryWorkspaceStore& store) {
    Material m;
    auto g = s.graph().value();
    for (const auto& r : g.records()) m.revisions.push_back(r.id.str() + "|" + r.envelopeHash);
    for (const auto& b : s.branches().value())
        m.branches.push_back(b.id.str() + "|" + b.name + "|" + (b.head ? b.head->str() : "") + "|" + (b.archived ? "1" : "0"));
    auto rd = store.read();
    m.blobs = rd.value()->blobs().stats().blobs;
    m.blobBytes = rd.value()->blobs().stats().bytes;
    for (const auto& e : rd.value()->events(1000000).value()) {
        if (e.kind == ws::kCandidateRejectedEvent || e.kind == ws::kCandidateReinstatedEvent)
            ++m.rejectionEvents;
        else
            ++m.otherEvents;
    }
    return m;
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Reject");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    auto a = storeOne(s, task, 43, 1700000000000);
    auto b = storeOne(s, task, 45, 1700000001000);
    auto c = storeOne(s, task, 47, 1700000002000);
    CHECK(a.ok() && b.ok() && c.ok());
    {
        Composition e = person.score();
        e.tracks[0].notes[6].pitch = 38;
        CHECK(person.edit(e, "later").ok());
    }
    CHECK(keepAsAlternative(s, {a->recordHash, a->record.candidateHash}, "Kept A", "", "", ws::Actor::user()).ok());
    const auto bRev = b->record.candidateRevision;
    ws::IdGenerator& ids = ws::processIdGenerator();

    // ---- reject B: one record, nothing else ----
    const Material before = material(s, store);
    auto rej = rejectCandidate(s, ids, {b->recordHash, b->record.candidateHash}, "too busy", ws::Actor::user(), ws::UtcTime{1700000100000});
    CHECK(rej.ok() && rej->rejected && rej->history.size() == 1 && rej->history[0].kind == "rejected");
    CHECK(rej->history[0].rationale == "too busy" && rej->history[0].actor == "user" && rej->candidateHash == b->record.candidateHash);
    {
        Material after = material(s, store);
        CHECK(after.rejectionEvents == before.rejectionEvents + 1);
        after.rejectionEvents = before.rejectionEvents;
        CHECK(after == before);  // every revision, branch, blob and other record unchanged
        auto rd = store.read();
        auto evs = rd.value()->eventsFor(bRev.str()).value();
        CHECK(!evs.empty() && evs.back().kind == ws::kCandidateRejectedEvent);
        auto j = Json::parse(evs.back().payload).value();
        CHECK(j["schema"].asString() == kRejectionSchema && j["candidate"].asString() == bRev.str() &&
              j["candidate_hash"].asString() == b->record.candidateHash && j["record"].asString() == b->recordHash);
        CHECK(s.snapshotAt(bRev.str()).ok() && s.snapshotAt(bRev.str())->revision.envelopeHash == b->record.candidateHash);  // material kept
    }

    // ---- refusals store nothing ----
    {
        const Material m0 = material(s, store);
        CHECK(CODE(rejectCandidate(s, ids, {bRev.str(), b->record.candidateHash}, "", ws::Actor::user(), ws::UtcTime{1}), "cand.reject.already"));
        CHECK(CODE(reinstateCandidate(s, ids, c->record.candidateRevision, "", ws::Actor::user(), ws::UtcTime{1}), "cand.reject.not_rejected"));
        CHECK(CODE(rejectCandidate(s, ids, {c->recordHash, c->record.candidateHash}, "", ws::Actor::agent("bass_specialist"), ws::UtcTime{1}),
                   "ws.service.not_permitted"));
        CHECK(CODE(rejectCandidate(s, ids, {c->recordHash, c->record.candidateHash}, std::string(2001, 'x'), ws::Actor::user(), ws::UtcTime{1}),
                   "cand.reject.text"));
        CHECK(CODE(rejectCandidate(s, ids, {c->recordHash, std::string(64, 'a')}, "", ws::Actor::user(), ws::UtcTime{1}), "cand.integrity"));
        store.setReadOnly(true);
        CHECK(CODE(rejectCandidate(s, ids, {c->recordHash, c->record.candidateHash}, "", ws::Actor::user(), ws::UtcTime{1}), "ws.service.read_only"));
        auto ro = candidateDisposition(s, bRev);  // reading works read-only
        CHECK(ro.ok() && ro->rejected);
        store.setReadOnly(false);
        CHECK(material(s, store) == m0);
    }

    // ---- restore, reject again: ordered history, durable across reopening ----
    auto back = reinstateCandidate(s, ids, bRev, "changed my mind", ws::Actor::user(), ws::UtcTime{1700000200000});
    CHECK(back.ok() && !back->rejected && back->history.size() == 2 && back->history[1].kind == "reinstated");
    auto again = rejectCandidate(s, ids, {bRev.str(), b->record.candidateHash}, "still too busy", ws::Actor::user(), ws::UtcTime{1700000300000});
    CHECK(again.ok() && again->rejected && again->history.size() == 3);
    {
        auto reopened = ws::WorkspaceService::open(store);
        CHECK(reopened.ok());
        auto d = candidateDisposition(reopened.value(), bRev);
        CHECK(d.ok() && d->rejected && d->history.size() == 3 && d->history[0].kind == "rejected" && d->history[1].kind == "reinstated" &&
              d->history[2].kind == "rejected" && d->history[2].rationale == "still too busy");
        auto list = rejectedCandidates(reopened.value());
        CHECK(list.ok() && list->size() == 1 && list->front().candidate == bRev);
    }

    // ---- a rejected candidate can still be kept (the decision is the person's); the rejection stays ----
    CHECK(rejectCandidate(s, ids, {a->recordHash, a->record.candidateHash}, "not now", ws::Actor::user(), ws::UtcTime{1700000400000}).ok());
    CHECK(keepAsAlternative(s, {a->recordHash, a->record.candidateHash}, "Kept A again", "", "", ws::Actor::user()).ok());
    CHECK(candidateDisposition(s, a->record.candidateRevision)->rejected);

    // ---- options and MG-389 marks ----
    auto optB = rejectionOptions(s, bRev);
    CHECK(optB.ok() && optB->canReinstate && optB->materialRetained && optB->cleanupEligible && optB->cleanupReasons.empty());
    CHECK(optB->cleanupPreview && optB->cleanupPreview->revisions == std::vector<ws::RevisionId>{bRev} && !optB->cleanupPreview->code.empty());
    auto optA = rejectionOptions(s, a->record.candidateRevision);
    CHECK(optA.ok() && optA->canReinstate && !optA->cleanupEligible && !optA->cleanupReasons.empty() && !optA->cleanupPreview);
    auto optC = rejectionOptions(s, c->record.candidateRevision);
    CHECK(optC.ok() && !optC->canReinstate);
    {
        auto rd = store.read();
        auto list = ws::cleanupCandidates(*rd.value()).value();
        bool sawA = false, sawB = false, sawC = false;
        for (const auto& x : list) {
            if (x.revision == bRev) sawB = x.rejected && x.eligible;
            if (x.revision == a->record.candidateRevision) sawA = x.rejected && !x.eligible;
            if (x.revision == c->record.candidateRevision) sawC = !x.rejected;
        }
        CHECK(sawA && sawB && sawC);
    }

    // ---- explicit cleanup removes exactly the plan; the records survive; restore is then refused ----
    {
        const auto plan = *optB->cleanupPreview;
        auto removed = s.cleanupCandidates({bRev}, plan.code, ws::Actor::user());
        CHECK(removed.ok() && removed->revisions == plan.revisions && removed->blobs == plan.blobs);
        CHECK(!s.snapshotAt(bRev.str()).ok());
        auto d = candidateDisposition(s, bRev);
        CHECK(d.ok() && d->rejected && d->history.size() == 3);  // the decision history is kept
        CHECK(CODE(reinstateCandidate(s, ids, bRev, "", ws::Actor::user(), ws::UtcTime{1}), "ws.service.revision"));
        CHECK(s.snapshotAt(c->record.candidateRevision.str()).ok() && s.snapshotAt(a->record.candidateRevision.str()).ok());
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(candidate_rejection_core_check) {
    const int rc = run();
    if (rc == 0) std::printf("candidate_rejection_check: OK\n");
    return rc;
}
