// Content-addressed blob layer (MG-321).
#include "midigenesis/workspace/blob_store.h"

#include <cstdio>

namespace {
// Ruling 611: the diagnostic line of a damaged stored copy that the same content repaired.
void logBlobRepaired(const std::string& hash) { std::fprintf(stderr, "ws.blob.repaired %s\n", hash.c_str()); }
}  // namespace

#include "midigenesis/core/project.h"

namespace mg::ws {

Status tooLargeToStore(BlobKind kind, std::size_t bytes, std::size_t limit) {
    const char* what = kind == BlobKind::Score         ? "this version of the song"
                       : kind == BlobKind::Plan        ? "the plan of this version"
                       : kind == BlobKind::Constraints ? "the list of wishes of this version"
                       : kind == BlobKind::Candidate   ? "the candidate"
                                                       : "this part of the song's record";
    return Status::fail("ws.blob.too_large", std::string(what) + " needs " + mebibytesText(bytes) + ", and a song folder holds at most " +
                                                 mebibytesText(limit) + " for each version; it was not saved");
}

Result<PutResult> BlobStore::putExpected(BlobKind kind, std::string_view bytes, std::string_view expectedHash) {
    if (contentHash(kind, bytes) != expectedHash)
        return Result<PutResult>::fail("ws.blob.hash_mismatch", "the supplied hash does not name these bytes");
    return put(kind, bytes);
}

MemoryBlobStore::MemoryBlobStore(std::size_t maxBlobBytes, Hasher hasher) : max_(maxBlobBytes), hasher_(std::move(hasher)) {}

std::string MemoryBlobStore::hashOf(BlobKind k, std::string_view b) const { return hasher_ ? hasher_(k, b) : contentHash(k, b); }

Result<PutResult> MemoryBlobStore::put(BlobKind kind, std::string_view bytes) {
    if (bytes.size() > max_) return tooLargeToStore(kind, bytes.size(), max_).error();
    const std::string h = hashOf(kind, bytes);
    std::lock_guard lock(mutex_);
    if (auto it = blobs_.find(h); it != blobs_.end()) {
        if (hashOf(it->second.kind, it->second.bytes) != h) {  // ruling 611: the new bytes are the blob; they repair the damaged copy
            it->second = Entry{kind, std::string(bytes)};
            logBlobRepaired(h);
            return PutResult{BlobRef{h, kind, bytes.size()}, true};
        }
        if (it->second.kind != kind || it->second.bytes != bytes)
            return Result<PutResult>::fail("ws.blob.collision", "a different blob is stored under the same hash; refusing to merge");
        return PutResult{BlobRef{h, kind, bytes.size()}, false};
    }
    blobs_.emplace(h, Entry{kind, std::string(bytes)});
    return PutResult{BlobRef{h, kind, bytes.size()}, true};
}

Result<std::string> MemoryBlobStore::get(std::string_view hash, std::optional<BlobKind> expected) const {
    if (!isContentHash(hash)) return Result<std::string>::fail("ws.blob.bad_hash", "not a content hash");
    std::lock_guard lock(mutex_);
    const auto it = blobs_.find(hash);
    if (it == blobs_.end()) return Result<std::string>::fail("ws.blob.not_found", "no such blob in this workspace");
    if (hashOf(it->second.kind, it->second.bytes) != hash)
        return Result<std::string>::fail("ws.blob.corrupt", "stored bytes do not match their hash");
    if (expected && *expected != it->second.kind)
        return Result<std::string>::fail("ws.blob.kind", "blob is a '" + std::string(blobKindName(it->second.kind)) + "', expected '" +
                                                             std::string(blobKindName(*expected)) + "'");
    return it->second.bytes;
}

bool MemoryBlobStore::contains(std::string_view hash) const {
    std::lock_guard lock(mutex_);
    return blobs_.find(hash) != blobs_.end();
}

BlobStats MemoryBlobStore::stats() const {
    std::lock_guard lock(mutex_);
    BlobStats s;
    for (const auto& [h, e] : blobs_) {
        ++s.blobs;
        s.bytes += e.bytes.size();
    }
    return s;
}

std::vector<BlobProblem> MemoryBlobStore::verifyAll() const {
    std::lock_guard lock(mutex_);
    std::vector<BlobProblem> out;
    for (const auto& [h, e] : blobs_)
        if (hashOf(e.kind, e.bytes) != h) out.push_back({h, "ws.blob.corrupt"});
    return out;
}

bool MemoryBlobStore::corruptForTest(std::string_view hash, std::string bytes) {
    std::lock_guard lock(mutex_);
    const auto it = blobs_.find(hash);
    if (it == blobs_.end()) return false;
    it->second.bytes = std::move(bytes);
    return true;
}

}  // namespace mg::ws
