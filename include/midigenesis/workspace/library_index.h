#pragma once
// Workspace library index (MG-334). Contract: specs/334-mg-334-library-integration/contracts/library.md; decision:
// docs/lab/engineering/rounds/round3/adr/0001-workspace.md ("Library index: rebuildable index only, never authoritative").
// One entry per workspace identity (MG-318), never per path or title. The index is derived from read-only sightings of
// workspaces plus the remembered last-opened times, stored as a JSON file ("mg.workspace.library/1") that can be deleted
// and rebuilt at any time; it never writes to a workspace. Resolution by identity: a moved workspace (one location) is
// found and recorded, copies (several locations) are reported ambiguous and never chosen, and a remembered location
// that now holds another identity is rejected. The file holds identities, titles, counts, times, interrupted reasons and
// locations under folders the musician chose to index - never song content or credentials. Part of mg_core: no Qt, no
// network; file access only through the existing core text I/O.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kLibrarySchema = "mg.workspace.library/1";
inline constexpr std::size_t kMaxLibraryBytes = 16u * 1024u * 1024u;

enum class EntryState { Ok, Missing, Ambiguous };
std::string_view entryStateName(EntryState s);  // ok | missing | ambiguous

// One workspace seen at one location by a read-only scan.
struct WorkspaceSighting {
    std::string path;
    WorkspaceId id;
    std::string title;
    std::uint64_t headSequence = 0;
    std::size_t versions = 0;  // distinct versions reachable from branch heads (first parents, <= 1000 per branch)
    std::size_t branches = 0;
    UtcTime lastCommit;
    bool interrupted = false;
    std::string interruptedReason;
};

struct UnreadableLocation {
    std::string path;
    std::string error;
};

// MG-2214: the facts of one location of an identity found in several places.
struct LocationFacts {
    std::string path;
    std::uint64_t headSequence = 0;
    std::size_t versions = 0, branches = 0;
    std::optional<UtcTime> lastCommit;
    bool interrupted = false;
    std::string interruptedReason;
};

struct LibraryEntry {
    WorkspaceId id;
    std::string title;
    std::string path;                     // empty when ambiguous
    std::vector<std::string> otherPaths;  // every location holding the identity when ambiguous
    EntryState state = EntryState::Ok;
    std::uint64_t headSequence = 0;
    std::size_t versions = 0, branches = 0;
    std::optional<UtcTime> lastCommit, lastOpened;
    bool interrupted = false;
    std::string interruptedReason;
    // MG-2214: one record per location (sorted by path) when the identity was sighted at 2 or more paths, else empty.
    // The facts above stay those of the newest copy. JSON key "locations", written only when non-empty.
    std::vector<LocationFacts> locations;
};

struct LibraryIndex {
    UtcTime builtAt;
    std::vector<LibraryEntry> entries;  // sorted by title, then identity
    std::vector<UnreadableLocation> unreadable;
    const LibraryEntry* find(const WorkspaceId& id) const;
};

Json libraryToJson(const LibraryIndex& idx);
Result<LibraryIndex> libraryFromJson(const Json& j);  // ws.library.schema
// Errors: ws.library.missing (no file), ws.library.corrupt (unreadable or invalid; rebuild keeps a copy and replaces it).
Result<LibraryIndex> loadLibrary(const std::string& path);
Status saveLibrary(const std::string& path, const LibraryIndex& idx);  // temporary sibling + rename, no backup
// MG-1635: copies a damaged library file, byte for byte, to a new file beside it ("<path>.damaged-20261213-050624", then
// "-2", "-3"...) and returns the path of the copy. Never replaces a file. Error: ws.library.keep_failed (nothing was
// changed; a part-written copy is removed).
Result<std::string> keepDamagedLibrary(const std::string& path, UtcTime now);

// Entries from the sightings; last-opened times kept by identity from `previous`; previous entries not sighted are
// kept as missing with their last known data; two or more locations of one identity make it ambiguous.
LibraryIndex rebuildLibrary(const std::vector<WorkspaceSighting>& sightings, const std::vector<UnreadableLocation>& unreadable,
                            const std::optional<LibraryIndex>& previous, UtcTime now);

enum class ResolveKind { Found, Moved, Ambiguous, Missing, Unknown };
std::string_view resolveKindName(ResolveKind k);  // found | moved | ambiguous | missing | unknown
struct LibraryResolution {
    ResolveKind kind = ResolveKind::Unknown;
    std::string path;                     // found or moved
    std::vector<std::string> candidates;  // ambiguous
    bool oldPathRejected = false;         // the remembered location holds another identity
    std::string message;
};
// Identity of the workspace at a location, or nullopt (none, unreadable).
using IdAtPath = std::function<std::optional<WorkspaceId>(const std::string& path)>;
// Moved updates the entry (location, state ok). Never returns a location holding another identity.
LibraryResolution resolveWorkspace(LibraryIndex& idx, const WorkspaceId& id, const IdAtPath& idAtPath,
                            const std::vector<WorkspaceSighting>& sightings);

void recordOpened(LibraryIndex& idx, const WorkspaceSighting& s, UtcTime when);
std::vector<LibraryEntry> recentEntries(const LibraryIndex& idx, std::size_t limit);  // opened only, newest first
bool forgetEntry(LibraryIndex& idx, const WorkspaceId& id);  // removes the entry only

struct SessionAttention {
    bool needed = false;
    std::string reason;
};
// Unfinished: tasks queued, running or interrupted; proposals staged or restaged.
SessionAttention sessionAttention(const SessionRecord& r);

// Read-only sighting of an open workspace: identity, title, counts, newest version and the composer-session attention
// from the main branch's latest checkpoint drafts. The crashed-session diagnosis comes from the host's lock probe.
Result<WorkspaceSighting> sightWorkspace(WorkspaceService& svc, std::string path);

}  // namespace mg::ws
