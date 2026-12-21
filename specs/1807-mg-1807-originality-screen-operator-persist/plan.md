# Implementation Plan: Copy-only private backup with listed exclusions

**Branch**: `feat/g-originality-perf` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1807-mg-1807-originality-screen-operator-persist/spec.md`

## Summary

New `mg_evidence backup --from SRC --to DEST [--max-mb N] [--dry-run] [--json]` (schema `mg.evidence.backup/1`) in a
new file tools/evidence/backup.cpp. A manual directory walk (no recursive iterator, so excluded folders are never
entered) classifies each entry: folder rules first (sealed: name contains "holdout"; key_path: .ssh, .gnupg, keys,
secrets, credentials; vcs: .git), then non-regular entries (`not_regular`), key/token names and types, then size (from
the directory entry, before any read). Kept files are copied with a temporary name and put into place by a step that
fails when the target exists (hard link, or a copy without overwrite where links are not supported); an existing target is compared by sha256 (unchanged or conflict). Nothing at the
destination is ever removed except the backup's own temporary file after a failed copy. No git, no network.
Test `backlog.cap_0310.ac01_backup_copy_only_listed_exclusions` (tests/evidence/backup/backup.cmake) plants
stand-ins in the build tree.

## Technical Context

**Language/Version**: C++20 (std::filesystem), CMake script test

**Primary Dependencies**: mg_evidence_lib (Qt-free; files.h sha256, cli.h Command)

**Storage**: files only (source and destination folders)

**Testing**: CTest `backlog.cap_0310.ac01_backup_copy_only_listed_exclusions` (LABELS evidence)

**Target Platform**: Windows x64 record; Linux/macOS development

**Project Type**: CLI tool command

**Performance Goals**: one pass; hashes only where a destination file exists

**Constraints**: never delete/overwrite at destination; never enter excluded folders; no git; offline; Qt-free

**Scale/Scope**: 1 source file, 2 registration lines, 1 test script, interface index row

## Constitution Check

- **I Native toolchains**: C++/CMake. PASS.
- **II Offline**: no network, no provider. PASS.
- **III Integrations**: none. PASS.
- **IV MIDI**: untouched. PASS.
- **V Verification**: planted stand-ins cover every exclusion class, conflict, unchanged, dry run and refusals. PASS.
- **VI Honest claims**: the result states that commit and push are the owner's step. PASS.
- **VII Provenance/privacy**: keys, tokens, sealed set never copied; the sealed set is never entered. PASS.

Post-design: PASS.

## Project Structure

```text
tools/evidence/backup.cpp            # the command
tools/evidence/commands.h/.cpp       # registration
tools/evidence/CMakeLists.txt        # source list
tests/evidence/backup/backup.cmake   # planted test
tests/evidence/CMakeLists.txt        # registration
tests/resources/generated/reference/interfaces/interface-index.json  # regenerated if the command is indexed
```

## Complexity Tracking

None.
