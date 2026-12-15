# Implementation Plan: chart_patch and the two-round repair loop

**Branch**: `feat/mg-3596-f3-patch` | **Date**: 2026-12-14 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3596-mg-3596-chart-patch/spec.md` (MG-3596; the lead binds the id at record
time).

## Summary

A Qt-free core in mg_core's orchestration module stages a one-block change of a chart song's kept source:
1. It locates the block in the kept source text.
2. It checks the immutable input: base revision, source and block hashes.
3. It builds the patched text with MG-3573's `chartEnvelope`.
4. It carries the head's own state over to the result: track settings, locks, metadata and the ids of unchanged notes.
5. It runs the checks: F1 new-error keys, a whole-score comparison against the scope and the permitted fields, no-op,
   and locks through `orch::checkLocksBeforeSaving`.
6. It keeps the result as one MG-3590 kept candidate.

Apply runs the same checks again on the head, then calls `CandidateFlow::apply`.

The repair loop works on top of that core. It builds a request from F1's errors and their blocks. It sends the request
through an injected transport function (captured replies in this slice), parses the one block in the reply and stages it.
It repeats at most once more and stops by the rules. The studio commands and the MCP tool only call the core and print
its JSON.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC, Clang)

**Primary Dependencies**: mg_core only:
- MG-3570 reader (`readChart`, `statementSpan`);
- MG-3571 build through MG-3573 `chartEnvelope`, `chartSourceOf` and the metadata keys;
- F1 `checkChart` (MG-3593);
- `orch::checkLocksBeforeSaving` (MG-3558);
- `orch::CandidateFlow` and `edit::ScopedProposal` (MG-3590, MG-1059);
- MG-3580 lane ids (track ids declared by `declareLanes`).

**Storage**: the kept candidate in the workspace candidate storage (MG-3590). Nothing else is written; the song changes
only on the person's Apply.

**Testing**: CTest:
- `core.chart_patch` and `core.chart_repair`: standalone core checks in tests/mgl, beside `core.chart_format`;
- `cli.studio.chart_patch` in the studio CLI suite;
- `mcp.chart_patch` in the MCP suite.

Fixtures: the two `tests/fixtures/chart` charts plus small texts inline in the tests; captured repair replies inline.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: library plus CLI and MCP surfaces.

**Performance Goals**: one staging of a fixture chart under 1 s (two builds, two F1 checks).

**Constraints**:
- offline and deterministic; Qt-free core;
- no provider call in this slice;
- no surface applies except the person's kept-candidate Apply.

**Scale/Scope**: one block per patch; at most 2 repair attempts.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake only. |
| II Offline deterministic core | Pass: Qt-free; the transport is injected; tests use captured replies; same input gives the same JSON. |
| III Modular, safe integrations | Pass: core in mg_core orchestration; MCP tool is propose-only on an opaque project id with no path; no raw apply. |
| IV Verified MIDI correctness | Pass: every staged result is the MG-3571 build of the patched text; Apply rebuilds and compares. |
| V Proportionate verification | Pass: tests per story and per refusal code. |
| VI Honest claims | Pass: no quality claim; the repair outcome reports codes and counts only, never ranks by error count. |
| VII Provenance and privacy | Pass: no prompts, transcripts or credentials in candidate parameters; replies kept as SHA-256 only. |
| Studio 2.0 (person promotes) | Pass: staging keeps a candidate; only a person's Apply commits. |

Post-design re-check: no change.

## Design decisions

1. **Block location** (spec Clarifications). Read the chart. Walk the decoded lines with the reader's header-word rule.
   - A block starts at a `PAT`/`SECTION` line whose name matches. It runs to the line before the next header line (a
     section's own `TEMPO`/`METRE`/`SWING` lines do not end it) or `END OF SONG`.
   - Trailing blank and comment-only lines are left out.
   - The block's bytes are taken from the original text by line offsets, so CRLF and CR sources are kept exactly.
   - Its SHA-256 covers those bytes.
2. **The head must match its source.** The head score must equal `chartEnvelope(kept source)`'s score under the
   comparison of decision 4. If it does not, the song holds edits the text does not carry: `chart.patch.source_stale`
   (F8's refresh is the way back). This keeps "staged against immutable input" honest.
3. **Carry-over.** The patched build gets the head's state:
   - every metadata key except the five `mgchart.*` keys;
   - track `locked`/`muted`/`solo`/`group`/`program` by track id;
   - section `locked` by label and start bar;
   - note ids and note lock flags: per track, unchanged notes are matched by (start, duration, pitch, velocity,
     articulation) in order and keep the head's id and lock flag;
   - new notes get ids from the head's `nextId` upward.

   So a note the patch does not touch keeps its identity, and the MG-3573 AI-note rule and the lock rules see real
   changes only.
4. **Whole-score comparison.** These must be equal outside the chart metadata keys:
   - the title, the time map (tempo in microseconds, metre), sections, key, key changes and chords;
   - the lane table: order, ids, names, roles, channels and programs.

   Per lane, the notes and controls are compared as sorted multisets:
   - A note difference is in scope when its lane is a scope lane and its start lies in the scope ticks: `[begin, end)`,
     or the pass's ticks when a placement and iteration are given.
   - A control difference is in scope under the same rule, using its tick.
   - The first difference outside scope is named: lane name, tick and what differs.
5. **Permitted fields.** For the in-scope notes of each lane:
   - Remove the permitted fields from each note and compare the base and result multisets. A count change needs `notes`.
   - Controls in scope must be equal unless `controls` is permitted.
6. **Pass ticks.** The placement's ticks come from the build: the section's start tick plus the placement's bar range,
   split into passes of the pattern's length in bars. Iteration k is `[start + k*len, start + (k+1)*len)` clipped to the
   placement's end. Placement and iteration are read from the base document (`Use` and `Pattern`).
   A note belongs to the pass by its MG-3595 trace (placement and repeat, from the same build), never by its tick: the
   build can move a downbeat across the bar line (the funk build put a bar-2 note at tick 1919). Controls, which have
   no trace, belong by the pass's bar ticks. The result object reports placement, iteration and the bar ticks
   (`pass_begin`, `pass_end`). (Second-reader M2: an earlier tick widening let a pass-0 patch change pass 1's
   downbeat; core.chart_patch now refuses exactly that.)
   A change of the note count in one lane also shifts the seeded humanising of later lanes, so such a patch is
   refused as `out_of_scope` unless its scope covers those lanes (core.chart_patch checks both).
7. **New errors.** Each F1 error gets a key: code plus mapped line, code plus `block`, or code plus `song` (spec
   Clarifications). Base and result keys are compared as multisets.
8. **Staging.** The result is made into an `edit::ScopedProposal`:
   - the base is the head score;
   - the result is the carried-over build;
   - the scope is the scope lanes over the scope ticks.

   It is kept with `CandidateFlow::keep`. The details hold only the fields of spec FR-008: the base revision, the source
   SHA-256, the list of replaced blocks (kind, name, old and new SHA-256), the scope and the fields. They never hold
   prompt or reply text. The source is `ai_verb` for MCP and the repair loop and `tool` for the studio command. Kept
   candidates are saved with their result score, so the patched text travels in the result's `mgchart.source`.
9. **Apply** (`applyPatch(flow, service, id, person)`). It reads the candidate and requires:
   - the head token is the candidate's base;
   - the head's source and each recorded block still have the recorded hashes;
   - `checkLocksBeforeSaving(head, result)` passes;
   - re-splicing each recorded new block (taken from the result's `mgchart.source` by kind and name, with its recorded
     new SHA-256) into the head's source and rebuilding with carry-over gives a score equal to the stored result.

   This is the same for one block and for two-block repair candidates. Then it calls `CandidateFlow::apply`.
10. **Repair loop** (`repairChart`). Inputs: the flow, the song head, a `RepairTransport` function (request text →
    `{status: ok|uncertain|failed|cancelled, reply}`), a cancel flag and a size limit of 64 KiB by default. It keeps one
    working text, which starts as the head's kept source. Per attempt:
    - Build the request: the errors with line, code and message, then each block that holds an error, with its kind and
      name, then the lane table.
    - Send it once, then parse the reply:
      - strip one code fence;
      - read the reply as a chart fragment and require exactly one header line of a sent block's kind and name;
      - check the block against the working text (FR-002 block checks), splice it into a trial text, and stage the
        trial text against the head: F1 error keys per replaced block (spec Clarifications), carry-over, no-op and
        locks, with the scope of all lanes over the whole song and all fields permitted.
    - Progress: the attempt is staged and fixes at least one error key it was sent. Then the trial text becomes the
      working text.
    - The second attempt's candidate replaces the first: the first is discarded with `CandidateFlow::discard`.
    - Uncertain, failed and cancelled dispatches stop the loop at once. Nothing is resent and no other transport exists
      to switch to.
11. **Surfaces.**
    - `studio chart patch --project DIR --patch FILE [--branch B]` prints `mg.chart.patch/1`.
    - `studio chart repair --project DIR --replies FILE` replays captured replies in order. It never sends; a missing
      reply is an uncertain dispatch.
    - MCP `chart.patch` takes `project_id` plus the patch fields. It is registered in the MCP registry only, with the
      MCP tools/list goldens regenerated; no role table changes.

    Exits follow F8: 0 for `staged` and `refused`, 2 for usage errors, 3 when the project cannot be opened.

## Project Structure

### Documentation (this feature)

```text
specs/3596-mg-3596-chart-patch/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/chart-patch.md
├── checklists/requirements.md, checklists/review.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/chart_patch.h   # patch request, result, stage, apply, repair loop
src/orchestration/chart_patch.cpp                  # block location, carry-over, comparison, staging, apply
src/orchestration/chart_repair.cpp                 # repair request, reply parsing, the two-attempt loop
src/cli/studio/studio_chart.cpp                    # studio chart patch, studio chart repair
src/mcp/tools/mgl_tools.cpp                        # MCP chart.patch (propose only)
tests/mgl/chart_patch_check.cpp                    # core.chart_patch, core.chart_repair
tests/cli/studio/...                               # cli.studio.chart_patch
tests/mcp/...                                      # mcp.chart_patch
```

**Structure Decision**: the core sits in orchestration because it combines the workspace, candidate flow, lock check and
mgl; orchestration already depends on all of them.

## Complexity Tracking

No constitution violations.
