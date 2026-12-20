# Tasks: A shared motif needs the same rhythm and the same intervals (MG-2045)

**Input**: Design documents from `specs/2045-mg-2045-evaluation-melody-and-motif-system-guard/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/shared-motifs.md

**Tests**: requested by the spec (planted core case, MCP check, identity test).

## Phase 1: Setup

- [x] T001 Confirm the identity baseline tests/analysis/expected/metrics_identity_w1.tsv is recorded at the base revision

## Phase 2: Foundational

- [x] T002 Create include/midigenesis/analysis/shared_motifs.h (SharedMotifPlace {track, start, first_pitch, transposition}, SharedMotif {offsets, durations, intervals, parts}, SharedMotifs {entries, truncated}, SharedMotifOptions {requirePitchMatch = true}, findSharedMotifs, sharedMotifsJson)

## Phase 3: User Story 1 - Only real shared motifs are listed (P1)

- [x] T003 [US1] Implement findSharedMotifs in src/analysis/shared_motifs.cpp (4-note windows of each non-drum pitched part's melody line; key = offsets, durations, intervals; "at least 2" parts; entries ordered by earliest start tick, ties by offsets, durations, intervals; "at most 64"; `shared_truncated` when more exist)
- [x] T004 [US1] Add `shared` and `shared_truncated` to MCP `score.motifs` and its output schema in src/mcp/tools/inspection_tools.cpp, existing fields unchanged
- [x] T005 [US1] Add `shared` and `shared_truncated` to `studio melody motifs --json` (empty / false with `--track`), built by the same `sharedMotifsJson` as the MCP tool, in src/cli/studio/studio_song_measure.cpp
- [x] T006 [US1] Add case `shared_motif` (rhythm-only pair absent; +5 pair present with transposition 5; planted requirePitchMatch=false lists the rhythm-only pair) to tests/analysis/research_metrics_check.cpp; register `backlog.cap_0461.ac01_require_pitch_match_shared_motif`
- [x] T007 [US1] Add an MCP check that `score.motifs` returns `shared` equal to the core list on a planted workspace song (tests/core_standalone or the existing MCP test folder) and register `mcp.score_motifs_shared`
- [x] T008 [US1] Add a CLI check that `studio melody motifs --json` on the planted shared-motif song writes the same `shared` list as the MCP tool (tests/cli), registered as `cli.studio_melody_motifs_shared`
- [x] T009 [US1] Update the `score.motifs` schema line in tests/fixtures/mcp/interop/tools.catalog.txt with the digest the catalogue check reports

## Phase 4: User Story 2 - No metric moves (P1)

- [x] T010 [US2] Run `core.metrics_identity_w1`, `cli.chart_bytes_mg3527`, and the touched MCP and CLI suites; 0 changed metric rows

## Phase 5: Polish

- [x] T011 Keep the reader list of spec FR-005 current if the search changes before merge

## Dependencies

T001 first; T002 before T003; T003 before T004-T007; T008 after T005; T009 after T004; T010-T011 last.

## Parallel Example

T004 (MCP) and T005 (CLI) touch different files once T003 is done.

## Implementation Strategy

MVP = core list + MCP output (T002-T004, T006); CLI output and catalogue pin complete it.
