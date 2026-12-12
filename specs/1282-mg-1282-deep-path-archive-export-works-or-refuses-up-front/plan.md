# Implementation Plan: Deep-path archive export works or refuses up front

**Branch**: `feat/mg-1246-1283-portability-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`ws::exportArchive` (src/workspace/archive.cpp) computes, before creating anything, the deepest path the export will
write and refuses with `ws.archive.path_too_long` when it reaches 259 characters on Windows. Three fixes make the bound
true: (1) `stagingDepth` counts the real backup folder name (28 characters, `backupFolderName`: 19-character stamp plus
`-xxxxxxxx`; MG-1139 assumed 26), (2) when neither the target folder nor the temporary folder keeps the staging tree
under the limit, refuse instead of falling back to the target folder, (3) the partial file and the target name are in
the bound. The studio export (src/cli/studio/studio_album_export.cpp) runs the same check for its manifest file beside
the archive before calling the export. `exitCodeFor` maps the code to the refusal exit.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: none new (mg_workspace core is Qt-free; the store opener is Qt)
**Testing**: new CTest `cli.archive_deep_path` (CMake script driving `midigenesis_ws`), existing
`workspace_archive_check`, `test_workspace_archive`, studio export tests
**Target Platform**: Windows (limit); Linux/macOS (no refusal)
**Constraints**: archives made today unchanged (FR-006); nothing written on refusal (FR-003)

## Constitution Check

II offline/deterministic: unchanged. Studio 2.0 rules: atomic, validated writes; refusal before any write strengthens
them. V test-first: planted deep project test. PASS.

## Project Structure

```text
include/midigenesis/workspace/archive.h      # declare archivePathBound / kArchivePathLimit (for the studio check)
src/workspace/archive.cpp                    # bound, refusal, depth fix
src/cli/studio/studio_album_export.cpp       # manifest path in the bound
src/cli/studio/studio_core.cpp               # exitCodeFor mapping
tests/cli/archive_deep_path.cmake            # planted deep project test
tests/cli/CMakeLists.txt                     # registration
```

## Complexity Tracking

None.
