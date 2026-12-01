# Contract: MG-353 portable archive

## `midigenesis/workspace/archive_container.h` (mg_core)

```cpp
std::uint32_t crc32Update(std::uint32_t crc, const unsigned char* data, std::size_t size);
struct ContainerSource { std::string name, filePath, bytes; };
Status writeContainer(const std::string& target, const std::vector<ContainerSource>& entries);
    // ws.archive.exists, ws.archive.io, ws.archive.too_large
struct ContainerEntry { name; versionMadeBy, versionNeeded, flags, method; crc32; compressedSize, uncompressedSize;
                        externalAttributes; localHeaderOffset, dataOffset; bool localMatchesCentral; };
struct ContainerLimits { maxArchiveBytes = 4 GiB - 1; maxEntries = 256; maxNameBytes = 240; };
Result<std::vector<ContainerEntry>> readContainerDirectory(const std::string& path, const ContainerLimits& = {});
    // ws.archive.format, ws.archive.limit
Status extractContainerEntry(const std::string& path, const ContainerEntry&, const std::string& target);
    // ws.archive.method, ws.archive.exists, ws.archive.io, ws.archive.crc
Result<std::string> readContainerEntry(const std::string& path, const ContainerEntry&, std::size_t limit);
```

## `midigenesis/workspace/archive.h` (mg_core)

```cpp
enum class ArchiveTranscripts { Excluded, KeepProtected };          // MG-353 accepts Excluded only
struct ArchiveAsset { std::string name, licence, sourcePath; };
struct ArchiveManifest { archiveId; createdAt; workspaceId; schemaVersion; transcripts; entries; assets; };
std::string archiveManifestToJson(const ArchiveManifest&);
Result<ArchiveManifest> archiveManifestFromJson(std::string_view);  // ws.archive.manifest
struct ArchiveRequest { std::string target; ArchiveTranscripts transcripts; std::vector<ArchiveAsset> assets;
                        std::optional<UtcTime> now; };
struct ArchiveReport { std::string path; ArchiveManifest manifest; BackupManifest snapshot; std::uint64_t bytes; };
Result<ArchiveReport> exportArchive(WorkspaceStore& live, const ArchiveRequest&, const StoreOpener&);
    // ws.archive.target, ws.archive.exists, ws.archive.asset, ws.archive.io, ws.archive.too_large, ws.backup.*,
    // ws.store.*, and the inspectArchive errors
struct ArchiveInspection { ArchiveManifest manifest; BackupManifest snapshot; std::string backupDirectory, assetDirectory; };
Result<ArchiveInspection> inspectArchive(const std::string& archive, const std::string& scratch, const StoreOpener&);
    // ws.archive.format, ws.archive.limit, ws.archive.entries (entry set differs from the manifest), ws.archive.hash,
    // ws.archive.crc, ws.archive.method, ws.archive.manifest, ws.archive.scratch, ws.backup.*
```

## Studio

- `StudioDocument::exportArchive(const QString& target)` -> `Result<ws::ArchiveReport>` (`doc.ws.no_workspace` when no
  song workspace is attached; pending edits stored first).
- `MainWindow::exportArchive(const QString& target)` -> one sentence; File > Export Portable Archive...
  (`actionExportArchive`, no default shortcut).
