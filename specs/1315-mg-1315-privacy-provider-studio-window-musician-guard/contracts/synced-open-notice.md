# Contract: synchronised-folder notice on open (MG-1315)

## Library (mg_core)

```cpp
// include/midigenesis/composer/quickstart.h
enum class LocationRiskKind { SyncFolder, NetworkShare };
struct LocationRisk { LocationRiskKind kind; std::string name; std::string code; };
std::optional<LocationRisk> locationRisk(std::string_view path);

// include/midigenesis/shell/synced_open_notice.h
std::string normalisedSongPath(std::string_view path);
std::string syncedOpenNoticeText(const composer::LocationRisk& risk);
class SyncedOpenNotices {
public:
    std::optional<Notice> onOpened(std::string_view path, bool isWorkspace);
    std::size_t warnedCount() const;
};
```

## Studio window

- On `StudioDocument::projectOpened` with an attached document, and once after the studio shell is created,
  `MainWindow` passes `workspaceFolder()` to `SyncedOpenNotices::onOpened` and posts the returned notice to the notice
  center; the open's own messages are unchanged.
- `NotificationHub::runAction("exportArchive")` triggers `actionExportArchive` (its file dialog decides; nothing is
  exported without a chosen target).

## Invariants

- open A, open A, open B (both at risk) → 2 posts, each notice `count == 1`;
- local folder or classic `.mgproj` → 0 posts;
- the notice text contains the File menu labels "Export Portable Archive" and "Import Portable Archive as New
  Workspace" without the mnemonic `&`;
- `checkLocation` warnings are byte-identical to before.
