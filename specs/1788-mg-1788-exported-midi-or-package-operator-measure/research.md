# Research: MG-1788

## R1 Scope "every export command"
- Decision: the five workspace and studio export commands; the older `midigenesis` CLI is split MG-1788b.
- Rationale: these share the exit table with 7 = refused (studio_core.cpp); the older CLI's table has no 7, so the AC's exit
  would be a new public code there.

## R2 One helper
- Decision: move MG-1520's `missingFolders` and `MadeFolders` (production_midi.cpp:851-878) into core/paths.h.
- Rationale: the production export already creates and cleans folders this way and is tested (MG-1520); reuse keeps one rule.

## R3 Order of checks
- Decision: string checks, inside-workspace/project, existing destination, then create folders, then write.
- Rationale: nothing is created for an export that is refused.

## R4 Planted failure
- Decision: no new product switch. ws: `--revision no-such-revision` is refused by `snapshotAt` (ws_cli.cpp ~588), which runs
  after the folders are made, so it exercises the cleanup. Studio: the existing test-only `Host::exportFaults.outputSave`
  (used by export_take_check.cpp:174).
- Alternatives considered: a read-only folder in the parent chain (Windows does not reliably refuse creating a subfolder in a
  read-only folder); a new environment fault variable (a product switch, rejected).

## R5 Test shape
- Decision: one CTest whose cmake driver runs the ws binary and an in-process studio check.
- Rationale: studio commands are tested in process with a Host (tests/core/CMakeLists.txt:1171); ws commands through the binary
  (tests/cli/ws_export_compact.cmake pattern).
