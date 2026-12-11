# Research: MG-1093

## R1 Product rules under test
- Containment: `mg::isInsideDir` (MG-1025, weakly_canonical + component prefix).
- Export names: `exporter::safeFileName` (package.cpp): replaces reserved characters, strips `..`, trims `_ . space`,
  cuts at 100 bytes (byte count, not code points), prefixes `_` to reserved bases (CON PRN AUX NUL COM1-9 LPT1-9).
- Import names: `ws::validateArchiveEntryName` (archive_import.h): documented device names "also with an extension",
  no component ending with dot or space, max 240 bytes.
- Allowed root: `mcp::WorkspaceSessions::listProjects` (links never followed, canonical path must stay within root).
- Decision: test these four; they are the product's import/export path gates reachable without Qt.

## R2 Link creation on Windows
- `std::filesystem::create_directory_symlink` needs SeCreateSymbolicLinkPrivilege or Developer Mode.
- Decision: try once; on failure the link rows are skipped (CTest not run), never enabled by the test.
- Alternatives: junctions via DeviceIoControl (rejected: Win32 reparse code in a test; listed as a map gap).

## R3 Unicode cut
- `safeFileName` resizes to 100 bytes; a 3-byte character at bytes 99-101 would be split.
- Decision: report as a finding (FR-007); the fix belongs to F08 with the shared name rule.
