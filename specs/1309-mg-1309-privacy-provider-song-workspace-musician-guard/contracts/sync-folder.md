# Contract: synced-folder warning (MG-1309)

```cpp
// include/midigenesis/workspace/durability.h (mg_core)
inline constexpr std::string_view kSyncFolderWarning = "sync_folder";
struct DurabilityRequest { bool readOnly = false; bool allowRollbackFallback = false; bool networkPath = false;
                           bool syncFolder = false; };  // MG-1309
// The first folder of `utf8Path` (split on '\' and '/') whose whole name is a synced cloud folder (FR-002), as written;
// nullopt when none. Pure text; never probes the disk, the sync client or the network.
std::optional<std::string> syncFolderComponent(std::string_view utf8Path);
```

- `assessDurability`: after the network warning, `if (request.syncFolder) warnings.emplace_back(kSyncFolderWarning)`.
- SQLite store open: `DurabilityRequest{readOnly, allowRollbackFallback, isNetworkPath(path), syncFolderComponent(path).has_value()}`.
- Quick start `checkLocation`: `if (auto name = ws::syncFolderComponent(p)) warning("composer.location.sync_folder", "'" + *name + "' is a synchronised folder: ...")`, with the message unchanged.
