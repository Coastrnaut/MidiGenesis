# Implementation Plan: MG-336 Architecture integration

**Branch**: `worktree-agent-a54e08f268e5d07b4` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-143 architecture rules to the Round 3 workspace modules and add an executable edit-path inventory:

1. `docs/architecture/dependency-rules.json`: core layer also covers `src/workspace`, `src/pianoroll`, `src/timeline`
   and their headers; new layers `storage` (src/workspace_qt, include/midigenesis/workspace_qt; target
   mg_workspace_qt) and `wscli` (src/cli_ws; targets mg_ws_cli, midigenesis_ws, midigenesis_ws_mcp); include rules
   `storage-no-gui-network`, `wscli-no-gui-network`; link rules `storage-links-core-sql-only`,
   `wscli-links-no-gui-network`; construct rules `workspace-writes-service-only` (store write operations only in the
   service and storage implementations) and `workspace-open-hosts-only` (database/lock opens only in the adapter,
   studio document and workspace command line).
2. ADR 0008 `docs/architecture/adr/0008-workspace-single-authority.md` (Accepted, MG-336) listing those rules.
3. `docs/round3/architecture/edit-paths.md` (inventory table) and `scripts/edit_paths_check.py`
   (`governance.edit_paths`): each row's file exists and contains the symbol; every service change kind
   (`changeKindName` strings in src/workspace/service.cpp) is covered; negative cases in
   `tests/scripts/test_edit_paths_check.py` (`governance.edit_paths_negative`).
4. Negative cases for the new architecture rules added to `tests/scripts/test_arch_check.py`.
5. Evidence: `governance.architecture`, `governance.round3_migration` (MG-001..301 preserved), full Release CTest and
   full core-only CTest with counts.

## Technical Context

**Language/Version**: Python 3 (standard library, `python -I`), JSON rules, CMake registration
**Primary Dependencies**: scripts/arch_check.py (unchanged engine), new edit_paths_check.py
**Testing**: governance.architecture(+_negative), governance.edit_paths(+_negative), governance.round3_migration,
full Release and core suites
**Constraints**: no behaviour change in C++; rules cover production sources (src/, include/)
**Scale/Scope**: ~15 rule entries, ~20 inventory rows, two scripts

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Strengthened: core layer now includes workspace, pianoroll, timeline |
| III Modular engines | Strengthened: storage and wscli layers with link rules |
| V Test-first | Pass: negative tests written first (red: rules absent) |
| VI Honest | Pass: full-suite results recorded as run, failures reported |

## Fixture / oracle

Negative tests copy a minimal tree into a temporary directory with the real rules file and inject one violation per
rule (a `<QWidget>` include in src/workspace_qt, `Qt6::Network` linked into midigenesis_ws, `<QString>` in
src/workspace, `insertRevision(` in src/gui, `SqliteWorkspaceStore::open(` in src/gui/mainwindow.cpp); each must fail
with its rule id. Edit-path negatives: a missing symbol, a missing file, an uncovered change kind.

## Project Structure

```text
docs/architecture/dependency-rules.json          docs/architecture/adr/0008-workspace-single-authority.md
docs/round3/architecture/edit-paths.md           scripts/edit_paths_check.py
tests/scripts/test_edit_paths_check.py           tests/scripts/test_arch_check.py (new cases)
tests/workspace_import.cmake (registration of governance.edit_paths*)
```

## Complexity Tracking

None.
