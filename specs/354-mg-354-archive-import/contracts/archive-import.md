# Contract: MG-354 archive import

## `midigenesis/workspace/archive_import.h` (mg_core)

```cpp
inline constexpr const char* kArchiveImportedEventKind = "archive.imported";
struct ImportLimits { std::uint64_t maxArchiveBytes = 0xFFFFFFFF; std::size_t maxEntries = 256; std::size_t maxNameBytes = 240;
                      std::uint64_t maxManifestBytes = 1 MiB, maxSnapshotBytes = 0xFFFFFFFF, maxAssetBytes = 1 GiB,
                      maxTotalBytes = 8 GiB; std::uint64_t maxRatio = 100; };
Status validateArchiveEntryName(std::string_view name);                                   // ws.archive.path
Result<std::vector<ContainerEntry>> validateArchiveEntries(const std::string& archive, const ImportLimits& = {});
    // gate 1: ws.archive.format|limit|path|link|duplicate|method|ratio|entries
Result<ArchiveManifest> readArchiveManifest(const std::string& archive, const std::vector<ContainerEntry>&, const ImportLimits& = {});
    // gate 2: ws.archive.manifest|entries
struct ImportReport { ArchiveManifest manifest; RestoreReport restore; std::size_t assets = 0; };
Result<ImportReport> importArchiveAsNewWorkspace(const std::string& archive, const std::string& targetDirectory,
                                                 const std::string& databaseFileName, const StoreOpener& open,
                                                 const ImportLimits& = {}, std::optional<UtcTime> now = std::nullopt);
    // + ws.import.exists|target|io, gate-3 errors
```

## Studio

`MainWindow::importArchive(const QString& archive, const QString& target)` -> one sentence; File > Import Portable
Archive as New Workspace... (`actionImportArchive`, no default shortcut, access key I).
