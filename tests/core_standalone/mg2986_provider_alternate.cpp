// MG-2986 acceptance (backlog.mg2986.ac01_provider_alternate_kept): a landing from a route that used the native fallback
// keeps the provider's own answer as a second candidate and pending proposal of the same attempt, in one transaction.
// Both open to their version, each names the other and its source, approving one leaves the other pending and
// unchanged; an alternate is checked like the main result (a refusal stores nothing); a landing without the fallback
// mark is stored exactly as before. Qt-free, memory store, no provider.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition score(int offset, bool lockFirst = true) {
    mg::Composition c;
    c.title = "Alternate";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + i + (i > 0 ? offset : 0);
        n.locked = lockFirst && i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    TaskId task;
    IdGenerator ids;
};

std::vector<AttemptId> setup(World& w, int n) {
    w.svc.emplace(WorkspaceService::create(w.store, "alternate").value());
    auto head = w.svc->snapshot("main").value();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = head.token.str();
    r.proposed = envelopeFromScore(score(0)).value();
    r.kind = ChangeKind::LockChange;
    r.reason = "base";
    auto committed = w.svc->commit(r, Actor::user()).value();
    auto tx = std::move(w.store.write()).take();
    const UtcTime t = utcNow();
    WorkspaceSessionRecord s{w.ids.next<IdKind::Session>().value(), head.branch.id, SessionMode::Guided, std::nullopt, "{}", SessionStatus::Active, t, t};
    TaskRecord task{w.ids.next<IdKind::Task>().value(), s.id, "harmony", "bars 1-2", committed.revision, "[]", "[]", "claude-default", 4, 2,
                    TaskStatus::Running, "", t, t};
    (void)tx->insertSession(s);
    (void)tx->insertTask(task);
    std::vector<AttemptId> out;
    for (int i = 0; i < n; ++i) {
        AttemptRecord a{w.ids.next<IdKind::Attempt>().value(), task.id, DispatchState::Dispatched, 5000, {}, std::nullopt, t, t};
        (void)tx->insertAttempt(a);
        out.push_back(a.id);
    }
    (void)tx->commit();
    w.task = task.id;
    return out;
}

const char* kProv = "{\"model\":\"native\",\"role\":\"harmony\"}";

ReceiptInput landing(const AttemptId& a, int mainOffset, std::optional<int> altOffset) {
    ReceiptInput in;
    in.attempt = a;
    in.proposed = envelopeFromScore(score(mainOffset)).value();
    in.provenance = kProv;
    in.nativeFallback = true;
    if (altOffset) in.alternate = ReceiptAlternate{envelopeFromScore(score(*altOffset)).value(), "{\"model\":\"provider-x\"}"};
    return in;
}

std::string key(const std::string& json, const char* k) {
    auto j = mg::Json::parse(json).value();
    return j.contains(k) ? j[k].asString() : std::string();
}

int checkPairKept() {
    World w;
    auto at = setup(w, 2);
    RequestJournal j(w.store);
    auto r = j.recordReceipt(landing(at[0], 2, 5));
    CHECK(r.ok() && r->alternateCandidate && r->alternateProposal);
    // SC-001: exactly two pending proposals, both opening to their complete version.
    auto avail = j.availableProposals(10);
    CHECK(avail.ok() && avail->size() == 2);
    auto mainP = j.proposal(r->proposal);
    auto altP = j.proposal(*r->alternateProposal);
    CHECK(mainP.ok() && altP.ok());
    CHECK(envelopeHash(mainP->proposed) == envelopeHash(envelopeFromScore(score(2)).value()));
    CHECK(envelopeHash(altP->proposed) == envelopeHash(envelopeFromScore(score(5)).value()));
    CHECK(mainP->candidate.attempt == at[0] && altP->candidate.attempt == at[0] && altP->candidate.task == w.task);
    // Links name each other and the source.
    CHECK(key(mainP->candidate.provenance, "source") == "native_fallback");
    CHECK(key(mainP->candidate.provenance, "alternate") == r->alternateCandidate->str());
    CHECK(key(mainP->candidate.provenance, "model") == "native");
    CHECK(key(altP->candidate.provenance, "source") == "provider");
    CHECK(key(altP->candidate.provenance, "alternate_of") == r->candidate.str());
    CHECK(key(altP->candidate.provenance, "model") == "provider-x");
    // The event names the alternate; the attempt's main candidate is still the fallback result.
    auto rd = std::move(w.store.read()).take();
    auto ev = rd->events(1).value();
    CHECK(ev.size() == 1 && ev[0].kind == "candidate.received");
    auto pl = mg::Json::parse(ev[0].payload).value();
    CHECK(pl["alternate_candidate"].asString() == r->alternateCandidate->str() && pl["alternate_proposal"].asString() == r->alternateProposal->str());
    CHECK(rd->candidateForAttempt(at[0]).value()->id == r->candidate);
    CHECK(rd->attempt(at[0]).value()->state == DispatchState::Completed);
    rd.reset();
    // SC-003: approving the fallback leaves the alternate pending and unchanged.
    auto head = w.svc->snapshot("main").value();
    ChangeRequest req;
    req.branch = "main";
    req.baseToken = head.token.str();
    req.proposed = mainP->proposed;
    req.kind = ChangeKind::Approval;
    req.reason = "approve the fallback";
    req.decision = DecisionInput{DecisionKind::Approve, r->proposal, "fallback first"};
    CHECK(w.svc->commit(req, Actor::user()).ok());
    {
        auto rd2 = std::move(w.store.read()).take();
        CHECK(rd2->proposal(r->proposal).value()->status == ProposalStatus::Approved);
        CHECK(rd2->proposal(*r->alternateProposal).value()->status == ProposalStatus::Pending);
    }
    auto altAgain = j.proposal(*r->alternateProposal);
    CHECK(altAgain.ok() && altAgain->envelopeHash == altP->envelopeHash);
    // An alternate equal to the main result is still kept (analysis C1).
    auto same = j.recordReceipt(landing(at[1], 3, 3));
    CHECK(same.ok() && same->alternateProposal && j.proposal(*same->alternateProposal).ok());
    return 0;
}

int checkRefusalsAndUnchanged() {
    World w;
    auto at = setup(w, 1);
    RequestJournal j(w.store);
    auto nothing = [&]() {
        auto rd = std::move(w.store.read()).take();
        return !rd->candidateForAttempt(at[0]).value() && rd->attempt(at[0]).value()->state == DispatchState::Dispatched &&
               rd->proposals(std::nullopt, 10).value().empty();
    };
    // The alternate changes a locked note.
    auto lockedNote = landing(at[0], 2, 5);
    auto bad = score(5);
    bad.tracks[0].notes[0].pitch = 99;
    lockedNote.alternate->proposed = envelopeFromScore(bad).value();
    CHECK(CODE(j.recordReceipt(lockedNote), "ws.journal.invalid"));
    // The alternate changes the base's locks.
    auto lockChange = landing(at[0], 2, 5);
    lockChange.alternate->proposed = envelopeFromScore(score(5, false)).value();
    CHECK(CODE(j.recordReceipt(lockChange), "ws.journal.invalid"));
    // An alternate without the native-fallback mark.
    auto noFlag = landing(at[0], 2, 5);
    noFlag.nativeFallback = false;
    CHECK(CODE(j.recordReceipt(noFlag), "ws.journal.invalid"));
    // Caller-written link keys.
    auto callerKey = landing(at[0], 2, 5);
    callerKey.alternate->provenance = "{\"alternate_of\":\"cnd_x\"}";
    CHECK(CODE(j.recordReceipt(callerKey), "ws.journal.invalid"));
    auto callerMain = landing(at[0], 2, 5);
    callerMain.provenance = "{\"source\":\"provider\"}";
    CHECK(CODE(j.recordReceipt(callerMain), "ws.journal.invalid"));
    // The provenance limit counts the journal's keys.
    auto big = landing(at[0], 2, 5);
    big.alternate->provenance = "{\"x\":\"" + std::string(kMaxProvenanceBytes - 12, 'p') + "\"}";
    CHECK(CODE(j.recordReceipt(big), "ws.journal.invalid"));
    CHECK(nothing());  // SC-002 (analysis U1: the attempt is still dispatched)
    // FR-006: a landing without the mark is stored exactly as before.
    ReceiptInput plain;
    plain.attempt = at[0];
    plain.proposed = envelopeFromScore(score(2)).value();
    plain.provenance = kProv;
    auto r = j.recordReceipt(plain);
    CHECK(r.ok() && !r->alternateCandidate && !r->alternateProposal);
    auto rd = std::move(w.store.read()).take();
    CHECK(rd->candidate(r->candidate).value()->provenance == kProv);
    CHECK(rd->proposals(std::nullopt, 10).value().size() == 1);
    auto pl = mg::Json::parse(rd->events(1).value()[0].payload).value();
    CHECK(!pl.contains("alternate_candidate") && !pl.contains("alternate_proposal"));
    return 0;
}

int checkFallbackWithoutAlternate() {
    World w;
    auto at = setup(w, 1);
    RequestJournal j(w.store);
    auto r = j.recordReceipt(landing(at[0], 2, std::nullopt));
    CHECK(r.ok() && !r->alternateCandidate);
    auto prov = std::move(w.store.read()).take()->candidate(r->candidate).value()->provenance;
    CHECK(key(prov, "source") == "native_fallback" && key(prov, "alternate").empty());
    return 0;
}
}  // namespace

MG_TEST_MAIN(mg2986_provider_alternate) {
    try {
        if (checkPairKept()) return 1;
        if (checkRefusalsAndUnchanged()) return 1;
        if (checkFallbackWithoutAlternate()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mg2986_provider_alternate: exception: %s\n", e.what());
        return 1;
    }
    std::printf("mg2986_provider_alternate ac01: OK\n");
    return 0;
}
