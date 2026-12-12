# Implementation Plan: Tool grounding and plan-only versus tool-use (RP-242)

**Branch**: `research/rp-242` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-242-tool-grounding/spec.md`; brief v2 (1ea28e78b).

## Summary

A research-only analysis record. It reads the 40 rows of `docs/lab/paper/findings/RP-242.tsv`, counts tool calls per
cell in every recorded tools-arm run (read-only, outside the holdout), re-reads the MG-375 plan-only windows and the
blocked RQ05 arm against the run evidence, writes a short wrong-fact tool study design, and then gives every row one
outcome in `docs/lab/paper/findings/RP-242-outcomes.tsv`. It distils the rows into the rules file
`docs/lab/paper/rules/RP-242-tool-grounding.md` and writes `status.md`. No product code changes.

## Technical Context

**Language/Version**: Markdown and TSV documents; a throwaway read-only counting script kept in the session scratchpad
(never committed, never run on holdout paths).
**Primary Dependencies**: none (no build, no product binary).
**Storage**: repository files; recorded results in `C:/GIT/MidiGenesis-out` (read-only).
**Testing**: document checks only: row_key set equality between findings and outcomes, outcome vocabulary, rule count
and file size (see quickstart.md). No ctest.
**Target Platform**: n/a (documents).
**Project Type**: research analysis record.
**Performance Goals**: n/a.
**Constraints**: holdout never opened or searched; forbidden files never opened; no spend; only the three output
locations are edited; plain English; commit after every skill and every 25 outcome rows.
**Scale/Scope**: 40 findings rows; about 35 recorded cells files.

## Constitution Check

- I (native toolchains): no build is made. Pass.
- II (offline, deterministic core): no provider call, no network. Pass.
- III (optional integrations): not touched. Pass.
- IV (MIDI correctness): no MIDI is written. Pass.
- V (evidence-backed delivery): every outcome cites a file:line or recorded result. Pass.
- VI (honest, measurable quality, no unsupported claims): counts are labelled unregistered and descriptive, never
  pooled, never called a quality result; "ok" means the cell ended without an error, not that the music is good. Pass.
- VII (provenance): sources cited by path, line and commit; no copied music. Pass.

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/rp-242-tool-grounding/
├── spec.md
├── plan.md
├── research.md          # Phase 0: tool-call counts, MG-375 and RQ05 re-read, decisions
├── data-model.md        # Phase 1: outcome line, count line, rule entry
├── quickstart.md        # Phase 1: how to check the deliverables
├── study-design.md      # wrong-fact tool study (implement step)
├── checklists/
├── tasks.md
└── status.md
docs/lab/paper/findings/RP-242-outcomes.tsv   # off main
docs/lab/paper/rules/RP-242-tool-grounding.md # to main
```

### Source Code (repository root)

None. This record changes no source, test, tool, script or CMake file.

**Structure Decision**: documents only, in the three locations the brief allows.

## Child mapping

RP-340 (rule): rows 1-6, 9, 12-14; RP-341 (study): rows 7, 10, 11, 17-31; RP-342 (study): rows 8, 15, 16; rows
32-40 dropped by the split (still given an outcome). The converge report states each child's outcome against its
acceptance and the status research proposes; the coordinator records it.

## Steps

1. Count: for every `cells.jsonl` under MidiGenesis-out (rp031, rc1-supp, x38, midi, evidence; holdout pruned), per
   folder and arm, the cells, cells with at least one tool call, total calls, cells ending without error, and the
   folder's `tool_iterations` and effort from `result.json`. Record in research.md.
2. Re-read MG-375 (technical-report.md MG-375 rows, ai-composer.md:254-258) and RQ05 (preregistration.json:62) against
   the counts and against the T1 report.
3. Write study-design.md (wrong-fact cells, arms by offer, analysis by offered arm, no spend without an owner cap).
4. Judge the 40 rows in table order; commit after rows 1-25 and 26-40.
5. Distil rules; write status.md.

## Complexity Tracking

No violations.
