#pragma once
// Content-addressed blob layer (MG-321). Contract: specs/321-mg-321-content-addressed-storage/contracts/blob-store.md.
// Immutable score/plan/patch/... payloads are stored once under contentHash(kind, bytes) (content_hash.h). Every read
// recomputes the hash and reports corruption instead of returning altered bytes; a dedupe hit is byte-compared, so an
// equal hash is never assumed to mean equal content. Hashes name content; they are never authorization: a store answers
// only for blobs it holds, a caller-supplied hash is verified, and no permission or approval is derived from a hash.
// The SQLite adapter (MG-323) implements BlobStore over the MG-319 blobs table; MemoryBlobStore is the Qt-free
// reference implementation used by core tests. Part of mg_core: no Qt, no network, no filesystem.
#include <cstddef>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::ws {

inline constexpr std::size_t kMaxBlobBytes = 64u * 1024u * 1024u;  // MG-319 blobs.size CHECK

// MG-4922: the refusal of a part of a version above the limit, in every store. Error ws.blob.too_large, with size and limit.
Status tooLargeToStore(BlobKind kind, std::size_t bytes, std::size_t limit = kMaxBlobBytes);

struct BlobRef {
    std::string hash;
    BlobKind kind = BlobKind::Score;
    std::size_t size = 0;
    bool operator==(const BlobRef&) const = default;
};

struct PutResult {
    BlobRef ref;
    bool inserted = false;  // false = an identical blob was already stored (deduplicated)
};

struct BlobStats {
    std::size_t blobs = 0;
    std::size_t bytes = 0;
};

struct BlobProblem {
    std::string hash;
    std::string code;  // ws.blob.corrupt | ws.blob.kind
};

class BlobStore {
public:
    virtual ~BlobStore() = default;
    // Stores bytes under contentHash(kind, bytes). Errors: ws.blob.too_large, ws.blob.collision (same hash, different
    // stored bytes or kind), ws.blob.corrupt (the existing copy no longer matches its hash).
    virtual Result<PutResult> put(BlobKind kind, std::string_view bytes) = 0;
    // Like put, but refuses (ws.blob.hash_mismatch) when `expectedHash` is not the hash of (kind, bytes).
    Result<PutResult> putExpected(BlobKind kind, std::string_view bytes, std::string_view expectedHash);
    // Verified read. Errors: ws.blob.bad_hash (not a content hash), ws.blob.not_found, ws.blob.corrupt,
    // ws.blob.kind (stored under another kind than `expected`, when given).
    virtual Result<std::string> get(std::string_view hash, std::optional<BlobKind> expected = std::nullopt) const = 0;
    virtual bool contains(std::string_view hash) const = 0;
    virtual BlobStats stats() const = 0;
    // Re-hashes every stored blob; empty when all are intact.
    virtual std::vector<BlobProblem> verifyAll() const = 0;
};

// Thread-safe in-memory reference store. The hasher is injectable only so tests can simulate a hash collision.
class MemoryBlobStore final : public BlobStore {
public:
    using Hasher = std::function<std::string(BlobKind, std::string_view)>;
    explicit MemoryBlobStore(std::size_t maxBlobBytes = kMaxBlobBytes, Hasher hasher = {});

    Result<PutResult> put(BlobKind kind, std::string_view bytes) override;
    Result<std::string> get(std::string_view hash, std::optional<BlobKind> expected = std::nullopt) const override;
    bool contains(std::string_view hash) const override;
    BlobStats stats() const override;
    std::vector<BlobProblem> verifyAll() const override;

    // Test hook: overwrite stored bytes in place to simulate on-disk corruption. Returns false if absent.
    bool corruptForTest(std::string_view hash, std::string bytes);

private:
    struct Entry {
        BlobKind kind;
        std::string bytes;
    };
    std::string hashOf(BlobKind k, std::string_view b) const;
    std::size_t max_;
    Hasher hasher_;
    mutable std::mutex mutex_;
    std::map<std::string, Entry, std::less<>> blobs_;
};

}  // namespace mg::ws
