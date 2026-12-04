#pragma once
// Content hashes for workspace objects (MG-320, used by the MG-321 blob layer). Decision: docs/lab/engineering/rounds/round3/adr/0001-workspace.md.
// hash = lowercase hex SHA-256 of "mgblob1 <kind> <size>\0" followed by the bytes (a Git-object-style type header), so
// equal bytes of one kind share a name and kinds cannot alias. Hashes name and verify content; they are never
// authorization. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace mg::ws {

enum class BlobKind { Score, Plan, Constraints, Locks, Envelope, Patch, Candidate, Brief, Diagnostic, Response, Draft };
// "score", "plan", "constraints", "locks", "envelope", "patch", "candidate", "brief", "diagnostic", "response", "draft"
// (the blobs.kind CHECK list of the MG-319 schema).
std::string_view blobKindName(BlobKind k);
std::optional<BlobKind> blobKindFromName(std::string_view name);

std::string contentHash(BlobKind kind, std::string_view bytes);
// 64 lowercase hex characters.
bool isContentHash(std::string_view text);

}  // namespace mg::ws
