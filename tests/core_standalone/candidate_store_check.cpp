// Qt-free MG-363 candidate storage check (mg_core only; every preset including core-only): an accepted result is
// stored (draft branch, record, patch), listed and loaded after reopening the service with transcripts disabled, main
// is unchanged by storing, and the person's approval commits exactly the candidate hash.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/candidate_store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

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
}  // namespace

MG_TEST_MAIN(candidate_store_check) {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "song").take();
    auto person = ws::DocumentBridge::attach(svc).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto base = svc.snapshot("main").take();
    NotePatch p;
    p.add = {NoteAdd{"Bass", 43, 2 * kBar + 960, 240, 90}};
    const auto r = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
    CHECK(r.outcome == IngestOutcome::Accepted);
    const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    auto stored = storeIngestedCandidate(svc, ws::processIdGenerator(), task, CandidateProvenance{"bass_specialist", "offline", "native", false},
                                         base, r, ws::UtcTime{1700000000000});
    CHECK(stored.ok() && stored.value().created);
    CHECK(svc.snapshot("main").take().token.str() == base.token.str());
    auto reopened = ws::WorkspaceService::open(store).take();
    auto list = listCandidates(reopened, task);
    CHECK(list.ok() && list.value().size() == 1 && list.value().front().record == stored.value().record);
    auto loaded = loadCandidate(reopened, stored.value().recordHash);
    CHECK(loaded.ok() && notePatchHash(loaded.value().patch) == r.resultHash);
    auto approver = ws::DocumentBridge::attach(reopened).take();
    auto committed = approveCandidate(approver, stored.value().record, "approve");
    CHECK(committed.ok() && committed.value().token.contentHash == stored.value().record.candidateHash);
    std::printf("candidate_store_check: OK\n");
    return 0;
}
