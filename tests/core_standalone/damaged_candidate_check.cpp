// MG-4186: a damaged kept candidate no longer blocks the list (specs/4186-mg-4186-damaged-kept-candidate-named). Kept
// candidates 1 and 3 readable, 2 not a readable record, 4 a copy of 1 under another id: reading lists 1 and 3, names 2
// (candidate.record) and 4 (candidate.altered) by number, writes nothing, and refuses to apply or discard a damaged one;
// a damaged copy of a readable id is not named; a discarded damaged record is not named; an all-damaged branch lists
// none and names each. Planted: reading stops at the first damaged record (the old behaviour) and these checks fail.
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "damaged_candidate_plant.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::printf("damaged_candidate_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

Composition song() {
    Composition c;
    c.title = "damaged";
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    for (int beat = 0; beat < 16; ++beat) lead.notes.push_back({c.allocateId(), beat * 480, 400, 64 + beat % 5, 90});
    c.tracks = {lead};
    return c;
}

edit::ScopedProposal proposal(ws::WorkspaceService& svc, int semitones) {
    auto head = svc.snapshot("main").value();
    const Composition& base = head.envelope.score;
    Composition r = base;
    for (auto& n : r.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += semitones;
    edit::RegenScope s;
    s.tracks = {base.tracks[0].id};
    s.begin = 1920;
    s.end = 3840;
    return edit::makeScopedProposal(base, head.token.str(), r, s).value();
}

edit::CandidateDetails details(std::uint64_t seed) {
    edit::CandidateDetails d;
    d.tool = "generator.apply";
    d.parameters = {{"bars", "2"}};
    d.seed = seed;
    return d;
}

std::optional<ws::WorkspaceService> seeded(ws::WorkspaceStore& store) {
    auto created = ws::WorkspaceService::create(store, "damaged");
    if (!created.ok()) return std::nullopt;
    ws::WorkspaceService svc = std::move(created).take();
    auto head = svc.snapshot("main").value();
    ws::ChangeRequest req{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "song", "song", {}};
    if (!svc.commit(req, ws::Actor::user()).ok()) return std::nullopt;
    return svc;
}

// FR-008 (T013): a store whose reads all fail once `failReads` is set (a disk error, not one damaged record).
class FailingReadStore final : public ws::WorkspaceStore {
public:
    ws::MemoryWorkspaceStore inner;
    bool failReads = false;
    Result<std::unique_ptr<ws::StoreReader>> read() override {
        if (failReads) return Error{"ws.store.io", "the store cannot be read"};
        return inner.read();
    }
    Result<std::unique_ptr<ws::StoreTransaction>> write() override { return inner.write(); }
    bool readOnly() const override { return inner.readOnly(); }
};

const char* kNotACandidate = R"({"schema":"mg.candidate/2","note":"cut short"})";

int listPastDamage() {
    ws::MemoryWorkspaceStore store;
    auto svc = seeded(store);
    CHECK(svc);
    auto fl = orch::CandidateFlow::open(*svc, "main").value();
    auto a = fl.keep(proposal(*svc, 2), details(1), orch::CandidateSource::Tool);
    CHECK(a.ok());
    const std::string branchId = fl.find(a.value())->branch;
    CHECK(test4186::plantKept(*svc, branchId, "kept-damaged-2", kNotACandidate));
    auto b = fl.keep(proposal(*svc, 4), details(2), orch::CandidateSource::Tool);
    CHECK(b.ok());
    CHECK(test4186::plantKept(*svc, branchId, "kept-copy-4", test4186::recordBytes(*svc, fl.find(a.value())->blobHash)));
    CHECK(test4186::plantKept(*svc, branchId, b.value(), kNotACandidate));  // a damaged copy of a readable id

    const auto before = test4186::eventIds(*svc);
    auto again = orch::CandidateFlow::open(*svc, "main");
    CHECK(again.ok());  // planted: the old reading failed here with candidate.record
    auto& f2 = again.value();
    const auto l = f2.list();
    CHECK(l.size() == 2 && l[0].record.id == a.value() && l[1].record.id == b.value());
    CHECK(f2.keptNumber(a.value()) == 1 && f2.keptNumber(b.value()) == 3 && f2.keptNumber("nothing") == 0);
    const auto& d = f2.damaged();
    CHECK(d.size() == 2);
    CHECK(d[0].number == 2 && d[0].id == "kept-damaged-2" && d[0].code == "candidate.record");
    CHECK(d[1].number == 4 && d[1].id == "kept-copy-4" && d[1].code == "candidate.altered");
    for (const auto& x : d) CHECK(x.reason.find("mg.candidate") == std::string::npos && x.reason.find("cut short") == std::string::npos);
    CHECK(f2.reload().ok() && f2.damaged().size() == 2);
    CHECK(test4186::eventIds(*svc) == before);  // reading wrote nothing

    // the damaged ones cannot be applied or discarded; a readable one applies as usual
    for (const char* id : {"kept-damaged-2", "kept-copy-4"}) {
        auto ap = f2.apply(id, ws::Actor::user(), "damaged");
        CHECK(!ap.ok() && ap.error().code == "candidate.unknown");
        auto ds = f2.discard(id);
        CHECK(!ds.ok() && ds.error().code == "candidate.unknown");
    }
    CHECK(test4186::eventIds(*svc) == before);
    CHECK(f2.apply(b.value(), ws::Actor::user(), "b").ok());
    CHECK(f2.reload().ok() && f2.damaged().size() == 2);
    CHECK(f2.find(b.value()) && f2.find(b.value())->state == orch::CandidateState::Approved);

    // a discarded damaged record is no longer named
    CHECK(test4186::plantEvent(*svc, orch::kCandidateDiscardedEvent, branchId, "kept-damaged-2", nullptr));
    CHECK(f2.reload().ok());
    CHECK(f2.damaged().size() == 1 && f2.damaged()[0].id == "kept-copy-4");
    return 0;
}

int allDamaged() {
    // a song whose only kept records are damaged
    ws::MemoryWorkspaceStore store2;
    auto svc2 = seeded(store2);
    CHECK(svc2);
    const std::string branch2 = svc2->snapshot("main").value().revision.branch.str();
    CHECK(test4186::plantKept(*svc2, branch2, "first", kNotACandidate));
    CHECK(test4186::plantKept(*svc2, branch2, "second", "not json at all"));
    auto f = orch::CandidateFlow::open(*svc2, "main");
    CHECK(f.ok());
    CHECK(f.value().list().empty());
    CHECK(f.value().damaged().size() == 2 && f.value().damaged()[0].number == 1 && f.value().damaged()[1].number == 2);
    CHECK(f.value().damaged()[1].code == "candidate.record");
    return 0;
}

// The two other kinds of damage of FR-001, and a child of a damaged parent (recheck q-read-saving 2026-12-22):
// 1 a parent whose saved blob was corrupted (cannot be fetched), 2 its child kept with keepEdit, 3 a record blob that
// is not stored at all (cannot be fetched), 4 a record under its own id whose content no longer matches that id (the
// restore refuses), 5 readable. Reading lists 2 and 5 (the child of a damaged parent is listed: restore does not check
// parents), names 1, 3 and 4 by number and code, and writes nothing. Planted (spec-handover
// planted-4186-fetch.patch or planted-4186-restore.patch, candidate_flow.cpp): the reading stops at that kind of damage and this check fails.
int fetchAndRestore() {
    ws::MemoryWorkspaceStore store;
    auto svc = seeded(store);
    CHECK(svc);
    auto fl = orch::CandidateFlow::open(*svc, "main").value();
    auto parent = fl.keep(proposal(*svc, 2), details(1), orch::CandidateSource::Tool);
    CHECK(parent.ok());
    const std::string branchId = fl.find(parent.value())->branch;
    Composition childScore = *fl.baseOf(parent.value());
    for (auto& n : childScore.tracks[0].notes)
        if (n.start >= 1920 && n.start < 3840) n.pitch += 7;
    auto child = fl.keepEdit(parent.value(), childScore, details(2), orch::CandidateSource::Tool);
    CHECK(child.ok());
    CHECK(fl.find(child.value())->record.details.parentIds == std::vector<std::string>{parent.value()});
    const std::string missing(64, 'a');
    CHECK(test4186::plantKeptHash(*svc, branchId, "kept-missing-3", missing));
    auto forged = Json::parse(test4186::recordBytes(*svc, fl.find(child.value())->blobHash));
    CHECK(forged.ok());
    Json fj = forged.value();
    fj["id"] = Json("kept-forged-4");  // its own id, but the content is the child's
    CHECK(test4186::plantKept(*svc, branchId, "kept-forged-4", fj.dump()));
    auto last = fl.keep(proposal(*svc, 4), details(3), orch::CandidateSource::Tool);
    CHECK(last.ok());
    CHECK(store.corruptBlobForTest(fl.find(parent.value())->blobHash, "{\"schema\":\"overwritten\"}"));

    const auto before = test4186::eventIds(*svc);
    auto again = orch::CandidateFlow::open(*svc, "main");
    CHECK(again.ok());  // planted: the reading failed here with ws.blob.corrupt or candidate.altered
    const auto& f2 = again.value();
    const auto l = f2.list();
    CHECK(l.size() == 2 && l[0].record.id == child.value() && l[1].record.id == last.value());
    CHECK(f2.keptNumber(child.value()) == 2 && f2.keptNumber(last.value()) == 5);
    const auto& d = f2.damaged();
    CHECK(d.size() == 3);
    CHECK(d[0].number == 1 && d[0].id == parent.value() && d[0].code == "ws.blob.corrupt");
    CHECK(d[1].number == 3 && d[1].id == "kept-missing-3" && d[1].code == "ws.blob.not_found");
    CHECK(d[2].number == 4 && d[2].id == "kept-forged-4" && d[2].code == "candidate.altered");
    CHECK(d[0].reason == std::string("the saved record cannot be fetched") && d[1].reason == d[0].reason);
    CHECK(d[2].reason.find(missing) == std::string::npos && d[0].reason.find("overwritten") == std::string::npos);
    CHECK(test4186::eventIds(*svc) == before);  // reading wrote nothing
    return 0;
}

// FR-008 (T013): reading the kept candidates of a store that cannot be read at all still fails, with the store's code.
int storeWideFailure() {
    FailingReadStore store;
    auto svc = seeded(store);
    CHECK(svc);
    {
        auto fl = orch::CandidateFlow::open(*svc, "main");
        CHECK(fl.ok());
        edit::CandidateDetails d;
        d.tool = "generator.apply";
        d.seed = 1;
        CHECK(fl.value().keep(proposal(*svc, 2), d, orch::CandidateSource::Tool).ok());
    }
    store.failReads = true;
    auto again = orch::CandidateFlow::open(*svc, "main");
    CHECK(!again.ok());
    CHECK(again.error().code == "ws.store.io");
    return 0;
}

}  // namespace

MG_TEST_MAIN(damaged_candidate_check) {
    if (int r = listPastDamage()) return r;
    if (int r = allDamaged()) return r;
    if (int r = fetchAndRestore()) return r;
    if (int r = storeWideFailure()) return r;
    std::printf("damaged_candidate_check: OK\n");
    return 0;
}
