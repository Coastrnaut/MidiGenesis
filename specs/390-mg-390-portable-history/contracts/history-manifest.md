# Contract: portable history (MG-390)

`include/midigenesis/workspace/history_manifest.h` (mg_core):

```cpp
inline constexpr const char* kHistoryManifestSchema = "mg.history/1";
struct HistoryManifest { branches, revisions, names, removedSequences, objects, digest; bool operator==; };
Result<HistoryManifest> buildHistoryManifest(StoreReader&);            // ws.store.*
Json historyManifestToJson(const HistoryManifest&);                    // canonical, includes digest
Result<HistoryManifest> historyManifestFromJson(const Json&);          // ws.backup.manifest (malformed, digest mismatch)
Status verifyHistoryObjects(StoreReader&, const HistoryManifest&);     // ws.backup.mismatch (missing or corrupt object)
```

`SnapshotSummary::history` (optional). `summarizeSnapshot` fills it; `verifyBackupFolder` compares it when the manifest
has one; object bytes are covered by the integrity report and the restore decode; `verifyHistoryObjects` checks the
listed objects explicitly (used after import). Archives (MG-353) embed it unchanged.
