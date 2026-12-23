# Implementation Plan: The restore procedure runs end to end (additions to MG-572)

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3070-mg-3070-additions-mg-572-eng/spec.md`

## Summary

Test-only residual of MG-572. Every step of the restore procedure already exists in the workspace command line
(`health`, `export`, `backup`, `restore`, `validate`, `history`, `library rebuild|resolve|forget`). One check program
drives the command line in-process on real workspace files, in the order of the guide, checks each step's documented
outcome, and checks that the guide text still names each command it runs. No product code changes (FR-009).

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: the workspace command line library (`mg::wscli::run`), mg_core, mg_workspace_qt, Qt6::Core
(temporary folders, file hashing)
**Storage**: SQLite workspace folders, a backup folder, a library file, all in one QTemporaryDir
**Testing**: CTest through the multi-call runner `mg_qt_tests`; test `workspace.rescue_procedure`
**Target Platform**: Windows x64 (primary), Linux and macOS CI
**Project Type**: desktop application libraries; test-only change
**Performance Goals**: the run takes under 10 s (CTest timeout 300 s)
**Constraints**: offline, no provider; reads only the guide outside its temporary folder
**Scale/Scope**: one test source, one registration block

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- Qt-free core: mg_core unchanged. PASS.
- Single durable workspace service; no in-place repair: the run proves the damaged folder is never written. PASS.
- Offline default: no provider, no network. PASS.
- Goldens, fixtures and schema byte-identical: nothing changes. PASS.
- Spec Kit per MG id: this folder. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3070-mg-3070-additions-mg-572-eng/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/rescue-procedure-check.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/workspace_qt/mg3070_rescue_procedure.cpp   # the end-to-end run
tests/workspace_cli.cmake                        # registration (shared file, beside the workspace CLI checks)
```

**Structure Decision**: same pattern as `tests/workspace_qt/test_ws_cli.cpp` (in-process `mg::wscli::run`) and the
MG-2458 program (one OK line matched by PASS_REGULAR_EXPRESSION). The guide path is passed as the program's argument.

## Design

Steps (each a function returning nonzero with a `CHECK failed` line on the first broken outcome):

0. **Set-up**: `create` a song in `r1/song.mgworkspace`, three `command change.commit` edits, `library rebuild --index
   lib.json --root r1`, `backup DIR` (default backups folder inside the song folder), note the backup's main head and
   the history. Then overwrite one 4 KiB block at offset 8192 of `workspace.sqlite`. Hash every file under the song
   folder (relative path -> SHA-256).
1. **Check**: `health DIR --json` exits 5, `writesAllowed` false, at least one problem; hashes unchanged.
2. **Keep the folder**: the hash map is compared after every later step (FR-003).
3. **Rescue export**: `export DIR --out rescue.mgproj` (outside the folder). Exit 0: the file loads as a project and
   its content hash equals one stored version's; otherwise the file does not exist. The outcome is printed.
4. **Restore**: `restore <backup> --into r2/restored.mgworkspace` exits 0. An altered copy of the backup (one byte
   flipped in its database) restored into `r2/altered.mgworkspace` is refused and that folder does not exist.
5. **Validate and history**: `validate NEW` prints `no problems found` (exit 0); `history NEW --json` lists every
   version id of the backup and the newest content equals the backed-up head's (each version's score hash read with
   `export NEW --revision ID --format json --json` into a scratch folder outside both song folders; history lists ids only).
6. **Library**: `library resolve <id> --index lib.json --root r1 --root r2 --json` lists the restored folder in `path`
   or `candidates`; then `library forget <id> --index lib.json` exits 0 and `library list` no longer shows it. The hash
   maps of the damaged folder and of the restored folder are unchanged by both.
7. **Guide check (FR-008)**: the "Restore procedure" section of the guide names `midigenesis_ws health`,
   `midigenesis_ws export`, `midigenesis_ws validate`, `midigenesis_ws history` and `library resolve`, plus the restore
   step (`Restore Backup as New Workspace` or `midigenesis_ws restore`).

**Planted faults (SC-004)**, one per step, run during implement through a `--plant NAME` argument of the program and
never by CTest: `write-damaged` (a file is added to the damaged folder before step 6), `partial-rescue` (a stray
`rescue.mgproj` that does not load is left behind), `accept-altered` (the byte flip is skipped, so the "altered" backup
is accepted), `drop-version` (one backed-up version id is added to the expected list that the restore cannot have),
`resolve-without-copy` (resolve without the r2 root) and `guide-drift` (one command is removed from the section text).
Each must make the run fail.

## Complexity Tracking

None.
