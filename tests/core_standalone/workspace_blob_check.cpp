// Qt-free content-addressed blob layer check (MG-321): links only mg_core and runs in every preset.
// Dedupe of identical objects, verified reads, corruption detection, size bounds, simulated hash collisions refused,
// caller-supplied hashes verified, store scoping (a hash is not a capability), concurrency, and envelope storage.
#include "mg_test_main.h"
#include <atomic>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/workspace/blob_store.h"
#include "midigenesis/workspace/envelope.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

int checkDedupeAndReads() {
    MemoryBlobStore s;
    auto a = s.put(BlobKind::Score, "{\"tracks\":[]}");
    CHECK(a.ok() && a->inserted);
    CHECK(a->ref.hash == contentHash(BlobKind::Score, "{\"tracks\":[]}") && a->ref.size == 13);
    auto b = s.put(BlobKind::Score, "{\"tracks\":[]}");
    CHECK(b.ok() && !b->inserted && b->ref == a->ref);  // identical object reuses the blob
    auto c = s.put(BlobKind::Plan, "{\"tracks\":[]}");
    CHECK(c.ok() && c->inserted && c->ref.hash != a->ref.hash);  // same bytes, other kind: separate object
    CHECK(s.stats().blobs == 2 && s.stats().bytes == 26);
    auto g = s.get(a->ref.hash, BlobKind::Score);
    CHECK(g.ok() && g.value() == "{\"tracks\":[]}");
    CHECK(s.get(a->ref.hash, BlobKind::Plan).error().code == "ws.blob.kind");
    CHECK(s.get("not-a-hash").error().code == "ws.blob.bad_hash");
    CHECK(s.get(contentHash(BlobKind::Score, "other")).error().code == "ws.blob.not_found");
    auto empty = s.put(BlobKind::Patch, "");
    CHECK(empty.ok() && s.get(empty->ref.hash).value().empty());
    return 0;
}

int checkCorruption() {
    MemoryBlobStore s;
    auto a = s.put(BlobKind::Score, "original").value();
    auto b = s.put(BlobKind::Plan, "plan").value();
    CHECK(s.verifyAll().empty());
    CHECK(s.corruptForTest(a.ref.hash, "0riginal"));
    CHECK(s.get(a.ref.hash).error().code == "ws.blob.corrupt");  // never returns altered bytes
    const auto problems = s.verifyAll();
    CHECK(problems.size() == 1 && problems[0].hash == a.ref.hash && problems[0].code == "ws.blob.corrupt");
    CHECK(s.get(b.ref.hash).ok());
    // Ruling 611: re-putting the original over a corrupt copy repairs it (never silently "deduplicated").
    const auto again = s.put(BlobKind::Score, "original");
    CHECK(again.ok() && again->inserted);
    CHECK(s.get(a.ref.hash).value() == "original" && s.verifyAll().empty());
    return 0;
}

int checkNoCollisionAssumption() {
    // Simulated collision: a deliberately broken hasher maps every payload to one name.
    const std::string fixed = std::string(64, 'a');
    MemoryBlobStore s(kMaxBlobBytes, [fixed](BlobKind, std::string_view) { return fixed; });
    CHECK(s.put(BlobKind::Score, "first").ok());
    auto second = s.put(BlobKind::Score, "second");
    CHECK(!second.ok() && second.error().code == "ws.blob.collision");  // byte-compared, never assumed equal
    CHECK(s.get(fixed).value() == "first");
    // A caller-supplied hash is verified, never trusted.
    MemoryBlobStore t;
    CHECK(t.putExpected(BlobKind::Score, "abc", contentHash(BlobKind::Score, "abc")).ok());
    CHECK(t.putExpected(BlobKind::Score, "abd", contentHash(BlobKind::Score, "abc")).error().code == "ws.blob.hash_mismatch");
    // Knowing a valid hash grants nothing: another workspace's store does not answer for it.
    MemoryBlobStore other;
    CHECK(other.get(contentHash(BlobKind::Score, "abc")).error().code == "ws.blob.not_found");
    CHECK(!other.contains(contentHash(BlobKind::Score, "abc")));
    return 0;
}

int checkBounds() {
    MemoryBlobStore s(16);
    CHECK(s.put(BlobKind::Draft, std::string(16, 'x')).ok());
    CHECK(s.put(BlobKind::Draft, std::string(17, 'x')).error().code == "ws.blob.too_large");
    static_assert(kMaxBlobBytes == 64u * 1024u * 1024u, "matches the MG-319 blobs.size CHECK");
    return 0;
}

int checkConcurrentDedupe() {
    MemoryBlobStore s;
    std::atomic<int> inserted{0}, failures{0};
    std::vector<std::thread> ts;
    for (int t = 0; t < 8; ++t)
        ts.emplace_back([&] {
            for (int i = 0; i < 500; ++i) {
                auto r = s.put(BlobKind::Candidate, "candidate-" + std::to_string(i % 50));
                if (!r.ok()) ++failures;
                else if (r->inserted) ++inserted;
            }
        });
    for (auto& th : ts) th.join();
    CHECK(failures == 0 && inserted == 50 && s.stats().blobs == 50);
    return 0;
}

int checkEnvelopeStorage() {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    auto e = envelopeFromScore(c).value();
    auto enc = encodeEnvelope(e).value();
    MemoryBlobStore s;
    for (const auto& b : enc.all()) CHECK(s.putExpected(b.kind, b.bytes, b.hash).ok());
    const auto before = s.stats();
    // A second revision with identical content stores nothing new.
    for (const auto& b : encodeEnvelope(e).value().all()) CHECK(!s.put(b.kind, b.bytes)->inserted);
    CHECK(s.stats().blobs == before.blobs);
    // Changing only the score adds exactly one score blob and one envelope blob (constraints/locks reused).
    auto e2 = e;
    e2.score.tracks[0].notes[0].velocity = 64;
    std::size_t added = 0;
    for (const auto& b : encodeEnvelope(e2).value().all()) added += s.put(b.kind, b.bytes)->inserted ? 1 : 0;
    CHECK(added == 2);
    // Decoding straight from the store, verified.
    auto dec = decodeEnvelope(s.get(enc.contentHash(), BlobKind::Envelope).value(), [&s](const std::string& h) -> std::optional<std::string> {
        auto r = s.get(h);
        if (!r.ok()) return std::nullopt;
        return r.value();
    });
    CHECK(dec.ok() && envelopeHash(dec.value()) == enc.contentHash());
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_blob_core_check) {
    if (checkDedupeAndReads()) return 1;
    if (checkCorruption()) return 1;
    if (checkNoCollisionAssumption()) return 1;
    if (checkBounds()) return 1;
    if (checkConcurrentDedupe()) return 1;
    if (checkEnvelopeStorage()) return 1;
    std::printf("workspace_blob_check: OK\n");
    return 0;
}
