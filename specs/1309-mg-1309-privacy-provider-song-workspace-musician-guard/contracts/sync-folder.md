# Contract: synced-folder warning (MG-1309)

```cpp
// include/midigenesis/workspace/durability.h (mg_core)
inline constexpr std::string_view kSyncFolderWarning = "sync_folder";
struct DurabilityRequest { bool readOnly = false; bool allowRollbackFallback = false; bool networkPath = false;
                           bool syncFolder = false; };  // MG-1309
```

- `assessDurability`: after the network warning, `if (request.syncFolder) warnings.emplace_back(kSyncFolderWarning)`.
- SQLite store open: `syncFolder` is true when `mg::locationRisk(<full path>)` is a synced folder. The rule for the names is MG-1315's
  (include/midigenesis/core/song_location.h); the quick start and the studio's notice use it too.
