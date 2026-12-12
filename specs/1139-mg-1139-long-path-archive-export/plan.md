# Implementation Plan: MG-1139 Long-path archive export

**Branch**: `feat/mg-1136-1142-kit-daw` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`exportArchive` (src/workspace/archive.cpp) writes its snapshot and its read-back check into
`<target folder>/.mgarchive-staging-XXXXXXXX/`; the deepest file there (`verify/renders/rev_<uuid>.notes.json`, or
`verify/assets/<name up to 100>`) passes the Windows 260-character limit once the folder is about 155 characters
long, and the extract step fails with ws.archive.io (archive_container.cpp:291). Fix: compute the deepest path the
staging folder will hold (from the request: renders flag, longest asset name, snapshot files); on Windows, when
`staging + deepest suffix` would reach 259 characters, put the staging folder under the system temporary folder
instead (when that one fits). The partial file and the final archive stay beside the target. Short paths take the
unchanged branch.

## Technical Context

**Language/Version**: C++20; mg_workspace (Qt-free part of the workspace library)
**Primary Dependencies**: std::filesystem
**Testing**: Qt test `test_workspace_archive` (new slot `longFolderExport`), `core.workspace_archive_standalone`,
`cli.r6_studio_client_cli_parity` shards (e057), the existing archive fault tests
**Target Platform**: Windows x64 (the limit), Linux/macOS unchanged
**Constraints**: short-path behaviour and archive entries unchanged; no long-path prefixes; no new output fields
**Scale/Scope**: one function in archive.cpp plus a small helper; one test slot

## Constitution Check

- Durable workspace and atomic publish: unchanged (partial beside target, hard link/rename publish). PASS
- Privacy: the snapshot is the same data, removed at the end; no transcript is decrypted (MG-355 rule kept). PASS
- Qt-free core: archive.cpp is in the workspace library, no Qt added. PASS

## Project Structure

```text
src/workspace/archive.cpp                         # staging location choice in exportArchive
tests/workspace_qt/test_workspace_archive.cpp     # longFolderExport slot
```

## Complexity Tracking

None.
