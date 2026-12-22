// Qt-free MG-2012 diverse candidate archive check (mg_core only). A song with a short bass line and an empty lead track;
// six stored candidates add a 16-note lead line each: A, A transposed up a fourth (a copy of A: the fingerprint ignores
// transposition), B, B with one more note (a near copy of B), C and D. Oracles: the archive keeps A, B, C, D in order;
// every kept pair is below the threshold (computed here again with compareFingerprints); A' and B' are left out naming
// A and B; threshold 1 leaves out only the exact copy A'; the same input gives the same archive; each kept member opens
// on its own draft branch with its record's revision and content hash; a candidate whose draft branch moved is left out
// with "content"; choosing writes nothing; empty list, bad threshold and unknown record; 100 candidates within 1 s.
#include "mg_test_main.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/orchestration/candidate_archive.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/utc_time.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

Composition baseSong() {
    Composition c = mgtest::modeSong();
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    c.tracks.push_back(lead);
    return c;
}

std::vector<int> line(unsigned seed, int n = 16) {
    std::vector<int> out;
    unsigned x = seed;
    int p = 67;
    for (int i = 0; i < n; ++i) {
        x = x * 1103515245u + 12345u;
        p += static_cast<int>((x >> 16) % 9) - 4;
        if (p < 60) p += 7;
        if (p > 81) p -= 7;
        out.push_back(p);
    }
    return out;
}

Result<std::string> store(ws::WorkspaceService& song, ws::IdGenerator& ids, const std::vector<int>& pitches, int at) {
    auto base = song.snapshot("main");
    if (!base.ok()) return base.error();
    auto task = ids.next<ws::IdKind::Task>();
    if (!task.ok()) return task.error();
    NotePatch p;
    const Tick step = mgtest::kModeBar / 4;
    for (std::size_t i = 0; i < pitches.size(); ++i)
        p.add.push_back(NoteAdd{"Lead", pitches[i], static_cast<Tick>(i) * step, step / 2, 90});
    auto r = checkNotePatch(base.value().envelope.score, IngestScope::bars("melody_specialist", 1, 20, {"Lead"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Error{"test.ingest", "candidate " + std::to_string(at)};
    auto s = storeIngestedCandidate(song, ids, task.value(), CandidateProvenance{"melody_specialist", "fixture", "scripted-fixture", true},
                                    base.value(), r, ws::UtcTime{1700000005000 + at});
    if (!s.ok()) return s.error();
    return s.value().recordHash;
}

double recompute(ws::WorkspaceService& song, const std::string& a, const std::string& b) {
    auto fa = analysis::invariantFingerprint(loadCandidate(song, a).value().envelope.score);
    auto fb = analysis::invariantFingerprint(loadCandidate(song, b).value().envelope.score);
    return analysis::compareFingerprints(fa, fb).similarity;
}

}  // namespace

MG_TEST_MAIN(candidate_archive_check) {
    ws::MemoryWorkspaceStore store_;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store_, "archive", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(baseSong(), "seed").ok());

    const auto a = line(1), b = line(2), c = line(3), d = line(4);
    auto a2 = a;
    for (int& p : a2) p += 5;
    auto b2 = b;
    b2.push_back(b.back() + 2);
    std::vector<std::string> h;
    int at = 0;
    const std::vector<const std::vector<int>*> lines{&a, &a2, &b, &b2, &c, &d};
    for (const auto* l : lines) {
        auto r = store(song, ids, *l, at++);
        CHECK(r.ok());
        h.push_back(r.value());
    }

    // Empty list, bad threshold, unknown record.
    CHECK(chooseDiverseArchive(song, {}).ok() && chooseDiverseArchive(song, {}).value().members.empty());
    for (double bad : {-0.1, 1.5, std::nan("")}) {
        auto r = chooseDiverseArchive(song, h, DiverseArchiveOptions{bad, 4});
        CHECK(!r.ok() && r.error().code == "archive.options");
    }
    CHECK(!chooseDiverseArchive(song, {std::string(64, '0')}).ok());

    const auto before = events(store_);
    auto arch = chooseDiverseArchive(song, h);
    CHECK(arch.ok());
    const auto& A = arch.value();
    std::fprintf(stderr, "kept %zu, left out %zu\n", A.members.size(), A.leftOut.size());
    CHECK(A.members.size() == 4 && A.leftOut.size() == 2);
    CHECK(A.members[0].recordHash == h[0] && A.members[1].recordHash == h[2] && A.members[2].recordHash == h[4] &&
          A.members[3].recordHash == h[5]);
    // Pairwise below the threshold, computed again here.
    for (std::size_t i = 0; i < A.members.size(); ++i)
        for (std::size_t j = i + 1; j < A.members.size(); ++j) {
            const double s = recompute(song, A.members[i].recordHash, A.members[j].recordHash);
            std::fprintf(stderr, "pair %zu-%zu similarity %.3f\n", i, j, s);
            CHECK(s < 0.8);
            CHECK(std::fabs(A.similarity[i][j] - s) < 1e-12 && std::fabs(A.similarity[j][i] - s) < 1e-12);
        }
    CHECK(A.leftOut[0].recordHash == h[1] && A.leftOut[0].reason == "similar" && A.leftOut[0].like == h[0]);
    CHECK(A.leftOut[1].recordHash == h[3] && A.leftOut[1].reason == "similar" && A.leftOut[1].like == h[2]);
    CHECK(A.leftOut[0].similarity >= 0.8 && A.leftOut[1].similarity >= 0.8);
    std::fprintf(stderr, "left out: A' %.3f, B' %.3f\n", A.leftOut[0].similarity, A.leftOut[1].similarity);

    // Each kept member opens as a draft with its record's content.
    for (const auto& m : A.members) {
        const auto rec = loadCandidate(song, m.recordHash).value().record;
        auto snap = song.snapshot(m.branch);
        CHECK(snap.ok());
        CHECK(snap.value().branch.kind == ws::BranchKind::Draft && m.branch != "main" && m.branch == rec.candidateBranch);
        CHECK(snap.value().revision.id.str() == m.revision && m.revision == rec.candidateRevision.str());
        CHECK(m.contentHash == rec.candidateHash && snap.value().revision.envelopeHash == rec.candidateHash);
    }
    CHECK(events(store_) == before);

    // Determinism and threshold 1 (only the exact copy A' goes).
    auto again = chooseDiverseArchive(song, h);
    CHECK(again.ok() && again.value().members.size() == A.members.size());
    for (std::size_t i = 0; i < A.members.size(); ++i) CHECK(again.value().members[i].recordHash == A.members[i].recordHash);
    auto loose = chooseDiverseArchive(song, h, DiverseArchiveOptions{1.0, 4});
    CHECK(loose.ok() && loose.value().members.size() == 5 && loose.value().leftOut.size() == 1 && loose.value().leftOut[0].recordHash == h[1]);

    // 100 candidates within one second.
    std::vector<std::string> many;
    for (int i = 0; i < 100; ++i) {
        auto r = store(song, ids, line(100 + i), 100 + i);
        CHECK(r.ok());
        many.push_back(r.value());
    }
    const auto t0 = std::chrono::steady_clock::now();
    auto big = chooseDiverseArchive(song, many);
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    std::fprintf(stderr, "100 candidates: %lld ms, kept %zu\n", static_cast<long long>(ms), big.ok() ? big.value().members.size() : 0);
    CHECK(big.ok() && ms < 1000);

    // A candidate whose draft branch moved is left out with "content".
    {
        auto moved = ws::DocumentBridge::attach(song, A.members[3].branch);
        CHECK(moved.ok());
        Composition edited = loadCandidate(song, h[5]).value().envelope.score;
        edited.title = "moved";
        CHECK(moved.value().edit(edited, "moved on").ok());
        auto r = chooseDiverseArchive(song, h);
        CHECK(r.ok() && r.value().members.size() == 3 && r.value().leftOut.size() == 3);
        CHECK(r.value().leftOut[2].recordHash == h[5] && r.value().leftOut[2].reason == "content");
    }
    // No fingerprint (fewer notes than a unit needs, on a song without notes): the first is kept, the second is like it.
    {
        ws::MemoryWorkspaceStore emptyStore;
        ws::IdGenerator emptyIds;
        auto bare = ws::WorkspaceService::create(emptyStore, "bare", emptyIds).take();
        Composition empty = baseSong();
        empty.tracks[0].notes.clear();
        CHECK(ws::DocumentBridge::attach(bare).take().edit(empty, "seed").ok());
        auto x = store(bare, emptyIds, {64, 67, 71}, 0);
        auto y = store(bare, emptyIds, {60, 62, 65}, 1);
        CHECK(x.ok() && y.ok());
        auto r = chooseDiverseArchive(bare, {x.value(), y.value()});
        CHECK(r.ok() && r.value().members.size() == 1 && r.value().leftOut.size() == 1);
        CHECK(r.value().leftOut[0].reason == "similar" && r.value().leftOut[0].like == x.value() && r.value().leftOut[0].similarity == 1.0);
    }
    std::printf("candidate_archive_check: OK\n");
    return 0;
}
