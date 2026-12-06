# Implementation Plan: Studio action audit: IA catalogue, legacy commands and experiment instruments

**Branch**: `feat/mg-690-branch-commands` (slot-2 group branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/694-mg-694-studio-action-audit-ia-catalogue-legacy-commands/spec.md`

## Summary

A generator joins six inputs into one audit, written as `docs/lab/reference/cli/studio-action-audit.json` and rendered
as `docs/lab/reference/cli/studio-action-audit.md` beside the studio command catalog: the IA catalogue (actions and
dialogs), the studio command catalog (`midigenesis_ws studio --help --json`), the usage lines of `midigenesis --help`
and `midigenesis_ws --help`, the committed MCP tool fixture, the frozen experiment entries and one hand-edited coverage
map (`tests/cli/studio/audit/coverage-map.json`). The generator is a `mg_repo_check` subcommand
(`studio-action-audit`, C++20, Qt-free, reads files only); a CMake driver runs the three programs to capture their help
output into the build folder and then calls it. `governance.r6_studio_action_audit` regenerates and compares (stale
files, unmapped rows, unknown studio commands, stale map entries and hidden violations fail);
`docs.r6_studio_action_audit` checks the committed JSON row coverage and summary counts.

## Technical Context

**Language/Version**: C++20 (MSVC, installed default toolset), CMake 3.25+ script mode

**Primary Dependencies**: `mg_repo_check` (tools/repo_check, links mg_core for its Qt-free JSON reader only);
`midigenesis`, `midigenesis_ws` (help output captured by the driver; no change to them)

**Storage**: files only (inputs read, two generated files written with `--write`)

**Testing**: CTest `governance.r6_studio_action_audit` and `docs.r6_studio_action_audit` (CMake driver
`tests/cli/studio/audit/studio_action_audit.cmake`); planted cases in the check's `--self-test` (run with every
self-test by `governance.r6_repo_check_helpers`)

**Target Platform**: Windows x64 native (the check itself is portable standard C++)

**Project Type**: repository check and generated documentation

**Performance Goals**: each test under 60 s

**Constraints**: no product (`src/`) change; no Python (owner rule: tooling is C++ and CMake); offline; the frozen
experiment entries are read only; `mg_repo_check` starts no process (the CMake driver runs the programs)

**Scale/Scope**: 133 IA rows, about 50 legacy rows, 77 MCP rows, about 20 experiment rows

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20 and CMake only |
| II Local-first, offline, deterministic core | Pass: no provider, no network; generation is deterministic (sorted rows) |
| III Modular engines, safe integrations | Not affected |
| IV Verified MIDI correctness | Not affected |
| V Test-first, evidence-backed | Pass: named tests and planted self-test cases; evidence under `.autonomy/evidence/MG-694/` |
| VI Honest quality | Pass: an unmapped row fails; a violation cannot be hidden; `none` needs a reason |
| VII Provenance, privacy, license | Pass: no paths, credentials or personal data in the audit |
| Studio 2.0 durable composition | Not affected (read-only documentation) |

## Design

### Inputs

| Input | Source |
|---|---|
| IA items | `docs/lab/engineering/rounds/round4/ux/ia-catalogue.json`, `items[]` of kind `action` or `dialog` |
| Studio commands | `<work>/studio-catalog.json` = `midigenesis_ws studio --help --json` (`result.commands[].id`) |
| Legacy commands | `<work>/midigenesis-help.txt`, `<work>/midigenesis_ws-help.txt`: lines `  <program> <word> [<sub>]`; a first word starting with `-` and `studio` are skipped; the second word counts when it matches `[a-z][a-z-]*(\|[a-z][a-z-]*)*` and is expanded on `\|` |
| MCP tools | `tests/fixtures/mcp/interop/tools.catalog.txt` (first field of each line) |
| Experiment commands | `docs/lab/round6/experiments-r6.md`, inside `## Exx` sections: backticked spans starting with `studio `, `midigenesis `, `midigenesis_ws ` or `midigenesis_mcp`; command words are the tokens up to the first one starting with `-` or holding a character outside `[a-z|-]`, expanded on `\|` |
| Coverage map | `tests/cli/studio/audit/coverage-map.json` (contract: [contracts/audit.md](contracts/audit.md)) |

### Classification

- IA, legacy and MCP rows: the map gives `studio:<command id>`, `planned:R6-NNN`, `none:<reason key>` (IA),
  `legacy:<reason key>` (legacy) or `mcp:<reason key>` (MCP); MCP entries may be prefixes ending in `.*` (the exact
  name wins). No entry: `unmapped`.
- Experiment rows: `studio` when the longest studio command id that is a word prefix of the command words exists;
  otherwise `planned:R6-NNN` by the longest prefix in the map's `planned_commands`; a `midigenesis`/`midigenesis_ws`
  (non-studio)/`midigenesis_mcp` span is a `violation`; a studio span with no command and no planned entry is a
  defect.

### Defects (governance check)

stale JSON or Markdown (first differing line), `unmapped` row, studio coverage naming an unknown command, map entry
naming an id that has no row (stale), unknown reason key, planned id not of the form `R6-NNN`, experiment studio
command with neither a command nor a planned entry, duplicate IA id, a violation row missing from the committed
Markdown.

### Outputs

JSON `mg.studio.action_audit/1`: `summary` (rows per section, coverage kinds, violations, unmapped), `ia`, `legacy`,
`mcp`, `experiments` arrays sorted by id (experiments by entry then command). Markdown: a header saying it is
generated (command line given), the summary table, one table per section, and a Violations section (`None.` when
empty).

## Test mapping and evidence

| Scenario | Test |
|---|---|
| US1 sc.1-3, US2 sc.1-3, US3 sc.1-3, US4 sc.1 | governance.r6_studio_action_audit |
| FR-007 (row coverage and counts of the committed audit) | docs.r6_studio_action_audit |
| SC-003 planted cases (unmapped, stale entry, unknown command, hidden violation, stale Markdown) | `mg_repo_check studio-action-audit --self-test`, run by governance.r6_repo_check_helpers (all self-tests) |

Evidence: `.autonomy/evidence/MG-694/` (test logs, the generated summary, revision).

## Project Structure

```text
tools/repo_check/checks/studio_action_audit.cpp      # generator and checks (new)
tests/cli/studio/audit/coverage-map.json             # the one hand-edited input (new)
tests/cli/studio/audit/studio_action_audit.cmake     # driver: captures help output, runs the check (new)
tests/cli/CMakeLists.txt                             # the two CTest registrations
docs/lab/reference/cli/studio-action-audit.json, .md # generated
```

## Assumptions

- Output location: beside the studio command catalog in `docs/lab/reference/cli/` (owner RP-186 docs layout) instead
  of the prompt's `docs/cli/` (reversible lead decision).
- Generator language: C++ `mg_repo_check` subcommand instead of the prompt's `python -I` script (owner tooling rule;
  reversible lead decision).
- The IA counts are read from the file (70 actions, 63 dialogs today; the plan's 69 and 62 predate later items).

## Known issues

- K1 (analyze, medium): the audit goes stale whenever a studio command, MCP tool, legacy command or IA item is added or
  removed, so later features must add a map entry and regenerate (`governance.r6_studio_action_audit` names the item).
  Accepted: that is the point of FR-006 ("never dropped"); MCP prefixes keep most new tools mapped.
- K2 (analyze, low): unlike most `governance.*` checks this one needs the built `midigenesis` and `midigenesis_ws`
  (their help output is the source); registered only when those targets exist.
- K3 (analyze, low): FR-009 (offline, read only) has no task of its own; it is a property of the check (files only,
  no process start in `mg_repo_check`) and of the driver (local programs with `--help` only).
- Coverage: FR-001..FR-008 map to T003-T010; SC-001..SC-004 to T005, T007, T004/T006/T008 and T011-T012. No
  constitution conflict.
