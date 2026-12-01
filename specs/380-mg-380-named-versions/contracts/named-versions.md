# Contract: named versions (MG-380)

`include/midigenesis/workspace/service.h` (mg_core):

```cpp
inline constexpr std::size_t kMaxVersionNameBytes = 128;
struct NamedVersion {
    std::string name;  // as given, trimmed
    RevisionId revision;
    std::string envelopeHash;  // content identity recorded when named
    std::string author;        // Actor label
    UtcTime createdAt;
    EventId event;
};
// Trimmed name or ws.version.name.
Result<std::string> normalizeVersionName(std::string_view name);

class WorkspaceService {
    // Person only. Errors: ws.service.read_only, ws.service.not_permitted, ws.version.name, ws.version.exists,
    // ws.service.revision, ws.store.*.
    Result<NamedVersion> nameVersion(std::string_view revision, std::string_view name, const Actor& caller);
    // Person only. Errors: ws.service.read_only, ws.service.not_permitted, ws.version.unknown, ws.store.*.
    Status removeVersionName(std::string_view name, const Actor& caller);
    // Active names in naming order (one snapshot).
    Result<std::vector<NamedVersion>> namedVersions();
    // Case-insensitive (ASCII) lookup. Errors: ws.version.unknown.
    Result<NamedVersion> findVersionName(std::string_view name);
    // Verified content of a named version; ws.version.content when the stored version's hash differs from the recorded
    // one; ws.blob.* / ws.envelope.* when its content is damaged.
    Result<Snapshot> snapshotNamed(std::string_view name);
};
```
