# Implementation Plan: Plan edit and MGL apply commands

**Branch**: `feat/mg-690-branch-commands` (slot-2 group branch) | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/686-mg-686-plan-edit-and-mgl-apply-commands/spec.md`

## Summary

Four studio commands (`plan show`, `plan lint`, `plan diff`, `plan apply`) join the R6-061 studio command family
(`mg.studio.cli/1` envelope, one exit-code table, MG-684 catalog). They are thin handlers over the existing Qt-free
API: `mgl::checkPlan` (parse plus the generator-free compile stages, MG-831: the one validation shared with
`midigenesis mgl validate`, MCP `mgl.validate` and the studio check), `mgl::lintPlan` (MG-619), the workspace compile
guard (`ws::compileGuard`, MG-464) and the studio's single compile path `ws::compilePlan` (MG-328) on a person's
`DocumentBridge`. `plan diff` compiles over the head without committing and diffs with `ws::diffEnvelopes`; `plan
apply` previews the same way, checks the guard, then commits through `compilePlan` against `--base-revision`.

## Technical Context

**Language/Version**: C++20 (MSVC, installed default toolset), CMake presets, Ninja + sccache for slot builds

**Primary Dependencies**: mg_core (mgl check/lint/compile, workspace plan bridge, compile guard, document bridge,
version diff), mg_studio_cli (R6-061 command core, MG-684 catalog)

**Storage**: song workspace store (SQLite through the persistent `midigenesis_ws` studio host; MemoryWorkspaceStore
for `--input`, `midigenesis_studio_core` and the core test)

**Testing**: CTest; `core.r6_studio_plan_apply` (Qt-free check program in mg_core_tests, MemoryWorkspaceStore);
`cli.r6_studio_plan` (Qt test program: `midigenesis_ws studio plan ...` in process on temporary project
directories, plus `midigenesis mgl compile` and `midigenesis_ws import` through the real executables for FR-008)

**Target Platform**: Windows x64 native

**Project Type**: CLI command family over a library

**Performance Goals**: each test well under its timeout (300 s core, 600 s cli)

**Constraints**: Qt-free command logic; offline, no provider; no new exit code; no SQL; refusals write nothing

**Scale/Scope**: 4 commands, 1 handler file, 2 tests

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC/CMake presets only |
| II Local-first, offline, deterministic core | Pass: no provider or network; seed-determined compile; command logic Qt-free |
| III Modular engines, safe integrations | Pass: reuses the existing compiler and compile path; no second compiler |
| IV Verified MIDI correctness | Not affected (no export change) |
| V Test-first, evidence-backed | Pass: named tests before handlers; evidence under `.autonomy/evidence/MG-686/` |
| VI Honest quality | Pass: no musical quality claim; lint findings are diagnostics |
| VII Provenance, privacy, license | Pass: plan file reported by name and sha256 only; no paths, credentials or transcripts |
| Studio 2.0 durable composition | Pass: one service, atomic validated commit (kind mgl_compile), lock checks, stale refusal, never silently recompiles over hand edits (guard + `--replace`) |

Post-design re-check: unchanged (Pass).

## Design

### Commands (contract: [contracts/studio-plan.md](contracts/studio-plan.md))

- `plan show [--revision ID] [--branch B]` (read): `ws::planViewOf` of the head or the revision.
- `plan lint --mgl FILE` (read, song optional): read the file (<= 1 MiB), `mgl::checkPlan`, then `mgl::lintPlan` on the
  document (also when validation failed, so structural findings show). Result: `{file, sha256, errors, warnings,
  diagnostics[], lint{rules_run, rules_skipped}}`. Parse failure (no document) -> `studio.parse.mgl` (4); validation
  errors or lint errors -> `studio.validation.mgl` (5) with the same result printed beside the error.
- `plan diff --mgl FILE [--seed N]` (read): lint as above (refusals identical), then `orch::wb::loadPlan(text, seed,
  &head score)` and `ws::compiledEnvelope` over the head, `ws::diffEnvelopes(head, proposed)` -> change report.
- `plan apply --mgl FILE [--seed N] [--replace] --base-revision REV` (write): lint as above; `--base-revision` required
  unless `--dry-run` (`studio.usage.base_revision`); guard: `ws::compileGuard({planState, songHasNotes, planValid,
  dryRunCurrent=true, confirmed=--replace})`; NeedsConfirmation -> `ws.plan.replace` (7); then the diff preview and
  `ws::compilePlan(bridge, {text, seed, head token, "plan apply --mgl <file> (studio cli)"})`. Result: `{file, sha256,
  seed, revision, token, sequence, content_hash, score_hash, music_hash, plan_state, versions, change, warnings}`.

### Change report

`change: {by_track: [{track, name, added, removed, modified, moved}], by_section: [{label, start_bar, added, removed,
modified, moved}], tracks, chords, sections, locks, plan_changed, summary}`. A note counts in the section that holds
its start (after, or before for a removed note); notes outside every section count under label `(none)`.

### Music hash

`music_hash` = content hash (score kind) of the score with the plan mirror metadata key (`mgl.plan`) removed, i.e. the
score that `midigenesis_ws import` of the compiled project stores (FR-008).

### Exit mappings (no new exit code)

Added to `exitCodeFor` beside the MG-690 block: `ws.plan.replace` -> 7, `ws.plan.invalid` -> 5, `ws.plan.compile` -> 5,
`ws.plan.print` -> 5, `ws.plan.too_large` -> 2. `studio.parse.mgl`, `studio.validation.mgl`, `studio.usage.mgl`,
`studio.io.mgl` use the existing studio prefixes.

### Studio core touch points

- Option forwarding: `mgl` (value) and `replace` (flag) join the forwarding lines; `--seed` is already parsed by run()
  and is exposed to handlers as a new trailing `Invocation::seed` member.
- `addPlanCommands(Registry&)` declared in studio_core.h and called from `addBuiltinCommands`.
- Catalog page regenerated (`r6_studio_catalog_check docs ... --write`).

## Test mapping and evidence

| Scenario | Test |
|---|---|
| US1 sc.1 (equality with compile + import) | cli.r6_studio_plan `applyEqualsCompilePlusImport` (3 R6-004 songs, seed 20261203) |
| US1 sc.2-3 (invalid plans exit 4/5, unchanged) | core.r6_studio_plan_apply `invalidPlans`; cli.r6_studio_plan `invalidLeavesProjectUnchanged` |
| US1 sc.4 (dry run) | core `applyDryRun`; cli (byte-identical project files) |
| US1 sc.5 (stale/missing base) | core `baseRevision` |
| US1 sc.6 (replace guard) | core `replaceGuard` |
| US1 sc.7 (locked unit) | core `lockedUnit` |
| US2 (lint, diff == dry-run apply) | core `lintAndDiff` |
| US3 (show) | core `show` |
| FR-010 catalog | core.r6_studio_catalog_* (existing) + catalog page regenerated |

Evidence: `.autonomy/evidence/MG-686/` (commands, exit codes, log sha256, revision, the cli.r6_studio_plan transcript
written to `MG_R6_STUDIO_PLAN_TRANSCRIPT`).

## Project Structure

```text
src/cli/studio_plan.cpp                 # handlers + catalog rows (new)
src/cli/studio_core.h|.cpp              # Invocation::seed, option forwarding, exit mappings, addPlanCommands decl
src/cli/studio_commands.cpp             # addPlanCommands(r)
tests/cli/studio/plan/studio_plan_core_check.cpp   # core.r6_studio_plan_apply
tests/cli/studio/plan/test_r6_studio_plan.cpp      # cli.r6_studio_plan
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt  # registration
docs/lab/reference/cli/command-catalog.md          # regenerated
```

## Assumptions

- FR-008 compares the music hash with the imported score hash, because the compiled project file holds no plan and
  `midigenesis_ws import` of it stores plan state none (a whole-envelope hash cannot match by construction).
- `plan diff` reads but never writes; it opens the song read-only.
- A plan that declares locks is stored as two versions (compile, then lock change), as in the studio; `versions`
  reports 1 or 2.
- The R6-004 fixture songs `main-01..03` with seed 20261203 are the equality fixtures (time budget).

## Known issues

- LOW (analyze C2): FR-012 (offline, privacy) has no dedicated test; the handlers call no provider and print only file names and hashes.
