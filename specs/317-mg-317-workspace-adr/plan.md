# Implementation Plan: MG-317 Workspace ADR

**Branch**: `worktree-agent-abdf3ed4e67dba437` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/317-mg-317-workspace-adr/spec.md`

## Summary

Write the Round 3 workspace architecture decision record `docs/round3/adr/0001-workspace.md`: one authoritative
project database per workspace, Qt-free contracts in `mg_core` (new `workspace` module: identifiers MG-318, schema
text MG-319, revision envelope MG-320, blob port MG-321, service API MG-322), and the SQLite adapter (MG-323) in a
separate Qt service library using Qt Sql's bundled SQLite driver. The ADR compares three alternatives on ten
criteria with cited sources S360..S377 and local observations, lists every current mutable-score owner and its
migration, and fixes the commit/durability/backup rules. An offline Python checker (CTest `governance.workspace_adr`)
validates the ADR structure; a negative fixture proves the checker rejects an ADR missing the required parts.

## Technical Context

**Language/Version**: Markdown ADR; Python 3.10+ checker (standard library only, `-I`); C++20/MSVC unchanged
**Primary Dependencies**: none new at runtime; CTest + Python3 interpreter (already found by tests/CMakeLists.txt)
**Storage**: decision only (SQLite through Qt Sql in a later feature); nothing persisted by this feature
**Testing**: CTest `governance.workspace_adr` (pass) and `governance.workspace_adr_negative` (WILL_FAIL);
`python -I scripts/research_check.py` (CTest `governance.research_register`)
**Target Platform**: Windows x64 native
**Project Type**: desktop application + library; this feature is documentation + governance check
**Performance Goals**: checker < 2 s
**Constraints**: offline (no downloads, no network), no Qt in mg_core, source IDs only S360..S379
**Scale/Scope**: one ADR (~250 lines), one checker, one negative fixture, 18 sources

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: no toolchain change; the decision keeps MSVC/Qt 6 |
| II Local-first, Qt-free core | Pass: contracts in mg_core stay Qt/network-free; adapter in a Qt service library |
| III Modular engines, safe integrations | Pass: storage is a separate module; no download; vendoring held for owner approval |
| IV Verified MIDI correctness | Not affected (exports remain derivatives) |
| V Test-first evidence | Pass: checker test + negative fixture written and run red before the ADR exists |
| VI Honest claims | Pass: ADR claims no measured durability; availability findings record the method |
| VII Provenance/licence | Pass: SQLite public-domain status and Qt LGPL obligations recorded; nothing vendored |
| Studio 2.0 section | Pass: one authoritative service/transaction path, no competing mutable scores |

Post-design re-check: unchanged, no violations.

## Project Structure

### Documentation (this feature)

```text
specs/317-mg-317-workspace-adr/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/adr-structure.md
├── checklists/requirements.md, checklists/adr-quality.md
└── tasks.md
```

### Source Code (repository root)

```text
docs/round3/adr/0001-workspace.md            # the ADR (new)
docs/round3/research/workspace-storage.md    # Round 3 research note for MG-317..MG-321 (new)
docs/research/sources.json, source-register.md  # S360..S377 added
scripts/workspace_adr_check.py               # checker (new)
scripts/research_check.py                    # accept Round 3 feature IDs MG-302..MG-581 in informs/feature_map
tests/fixtures/workspace/adr_negative.md     # negative fixture (new)
tests/CMakeLists.txt                         # two CTest registrations
```

**Structure Decision**: documentation + governance check only; no C++ change in this feature.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| Edit to shared `scripts/research_check.py` | Round 3 sources must name Round 3 feature IDs in `informs`; the checker allowed only MG-137..MG-301 | Mapping Round 3 sources to Round 2 IDs would be false traceability |
