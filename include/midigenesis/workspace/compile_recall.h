#pragma once
// MG-3053 (provenance audit: revision record): an MGL compile that names its source keeps, with the version it made,
// the exact text it compiled, that source identity and a digest of the notes the version plays, so the project can be
// recalled exactly and a restored score compared by what it plays. The input is a draft blob and its hash, the source
// and the digest are in the version's commit record (the revision.committed event), all in the version's transaction;
// a compile that names no source stores nothing new. Part of mg_core: no
// Qt. Contract: specs/3053-mg-3053-cap-provenance-audit-revision-record-eng/contracts/compile-recall.md.
#include <cstddef>
#include <string>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ws {

inline constexpr std::size_t kMaxRecallSourceBytes = 128;
inline constexpr std::size_t kMaxRecallInputBytes = 1048576;

struct CompileRecall {
    std::string input;   // the exact text compiled, 1..kMaxRecallInputBytes
    std::string source;  // a portable source identity, 1..kMaxRecallSourceBytes, no control characters
    bool operator==(const CompileRecall&) const = default;
};

struct RecallRecord {
    std::string input;        // the compiled text, read back from its draft blob (verified against inputHash)
    std::string inputHash;    // content hash of that blob
    std::string source;
    std::string eventDigest;  // 64 hex (SHA-256), canonicalEventDigest of the version's score
    bool operator==(const RecallRecord&) const = default;
};

// ws.service.recall for an empty or too long source, a control character in it, or an empty or too long input.
Status validateCompileRecall(const CompileRecall& r);

// SHA-256 (64 hex) of the played notes: ticks per quarter, each track's position, channel and program, and each note's
// start, length, pitch and velocity (notes sorted). Track names, ids, locks and controller events do not count.
std::string canonicalEventDigest(const Composition& score);

}  // namespace mg::ws
