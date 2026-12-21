# Implementation Plan: FS-D, one identical validation call inside the fullsong window loop

**Branch**: `round8/specs` (spec folder `specs/1144-mg-1144-fs-d-one-identical-validation-call-inside`) |
**Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1144-mg-1144-fs-d-one-identical-validation-call-inside/spec.md`

## Summary

One per-draft validation call, one shared issue-text formatter and a new no-tools feedback arm (P+) in the existing
full-song window loop, so the tools study's arms T and P+ see the same validator text (steer §6 FS-D; b19 §2.1, §2.2,
§2.10). No new route, no GEN tool. Code changes, in order:

1. **D1 shared formatter and hash (mg_core, Qt-free)**, `include/midigenesis/orchestration/result_ingestion.h` and
   `src/orchestration/result_ingestion.cpp`:
   - `std::vector<std::string> formatIngestIssueLines(const std::vector<IngestIssue>&)`: copies the issues, stable-sorts
     them by `code`, then `path`, then `message` (byte order), renders each as `<code> <path>: <message>` (today's
     `window_check_draft` line, `rv:2172`) and cuts to `kIssueLineLimit = 20`.
   - `std::string issueTextFormatSha256()`: SHA-256 (`core/project.h` `sha256Hex`) of the formatter output for a fixed
     built-in canonical issue set (`kCanonicalIssueSet`, 3 issues given out of order so the sort is covered), lines
     joined with `\n`. The frozen expected value is a constant in the test only (spec Assumptions).
   - A non-JSON draft keeps its single fixed line `ingest.json: the draft is not valid JSON` (today's tool text), built
     by `formatUnparsableDraftLine()` in the same file, so every arm uses one string.
2. **Per-draft call and P+ in the window loop**, `include/midigenesis/orchestration/full_song_workflow.h`,
   `src/orchestration/full_song_workflow.cpp` (`fsw:383-418`):
   - `WorkflowVariant::PlanFeedback` (`plan_feedback`) added to the enum and `workflowVariantName`.
   - The inline "parse + `ingestRoleResultJson`" block becomes one local lambda `checkDraft(text) -> DraftCheck`
     (accepted, outcome, sorted/cut lines, full count, issue codes in validator order), called exactly once for every
     draft in every arm; it increments the window's `drafts` and `validationCalls` counters together.
   - P and T keep their attempt shape (one draft per attempt: P's reply, T's tool-loop or MG-1101 final text); the
     repair turn between attempts keeps the codes-only text in validator order (byte-identical, FR-011).
   - P+ (no tools): inside an attempt, up to N requests, N = the per-attempt request bound MG-1133 adds to
     `FullSongOptions` (FS-D reads it, never adds a second bound). After a rejected draft, if fewer than N requests were
     sent, append the assistant draft turn and one user turn `kPlanFeedbackSentence` with the lines in place of
     `<issue lines>` (lines joined with `\n`), and send again; an accepted draft returns at once; after N rejected
     drafts the attempt ends and the next repair attempt starts as today.
   - Test seam: `FullSongOptions::draftValidator` (one function per run, default the shared check; never set by any
     CLI) and `FullSongOptions::onDraftChecked` (observer for the spy). Per-window `FsdWindowCounts {key, drafts,
     validationCalls, issueTotals}` are collected (each window job writes only its own slot, pre-sized by window index, so parallel workers need no shared lock) into `FullSongReport::fsdWindows`.
   - `kPlanFeedbackSentence` lives in `full_song_workflow.h` beside `kMockStatement`:
     "The draft was checked and has these issues: <issue lines>. Fix them and answer again." (b19 §2.2, verbatim).
3. **CLI and tool (`mg_real_run fullsong`, `tests/tools/real_validation.cpp`)**:
   - `--variant` accepts `plan_only|plan_feedback|tool_use|offline`; anything else prints
     `fullsong: --variant must be one of plan_only, plan_feedback, tool_use, offline` and exits 2 before the output
     folder, key file or provider is touched (the check moves above `QDir().mkpath`).
   - `--issue-text-sha256 HEX` (64 lower-case hex, else exit 2) compared with `issueTextFormatSha256()` before the
     chain is built; a mismatch prints `fullsong: issue-text format hash mismatch` and exits 7 (refused) with 0 sends.
   - `--check-draft-metric yes|no` (default `yes`; anything else exits 2). With `no`, `window_check_draft` is offered
     with only the `draft` property, a description without the metric clause, and returns `accepted`, `outcome` and
     `issues` only. With `yes` (default) the tool's schema, description and fields are unchanged.
   - `window_check_draft` builds its lines with `formatIngestIssueLines` / `formatUnparsableDraftLine` (FR-003; the only
     default-visible change, FR-011 exception).
   - Study mode = variant `plan_feedback` or either new option given: `result.json` gains one `fsd` block
     (contracts/result-fsd.md): `issue_text_sha256`, `constants` (shared check sentence, T-only sentence and P+
     feedback sentence, quoted from MG-1133's matched-prompt constants and `kPlanFeedbackSentence`),
     `check_draft_metric`, and `windows[]` with `drafts`, `validation_calls`, `issues_total` per window. Without study
     mode no field is added.
   - Mock scripts (MG-1127 adapter): `fsd_invalid_then_valid` (first draft has a planted out-of-range pitch and a
     wrong track, second draft valid), `fsd_25_issues` (25 planted issues), `fsd_all_invalid`; each scripted for P, P+
     and T. `--mock-script` keeps rejecting unknown names with exit 2.
4. **Test `fullsong.fsd_same_call_both_arms`** (new `tests/qt/fsd_same_call_check.cpp`, links `mg_real_validation`,
   registered in `tests/qt/CMakeLists.txt`; `QT_QPA_PLATFORM=offscreen`, `TIMEOUT 300`): runs the 2-window mock form in
   P, P+ and T on the mock adapter with the transport spy, and checks every case listed in quickstart.md (counts, byte
   equality across route / P+ turn / tool, 20-line cut and order, N bound, accepted-first-draft single request, frozen
   hash, extended C7 request-hash equality, the three planted negatives, the exit-2 and exit-7 cases, default byte identity).
   `core.full_song_standalone` (`tests/core_standalone/full_song_check.cpp`) gains the core-only cases of the
   formatter and the P+ loop (gate-built; agents do not build core presets, B6).

**Amendment 2026-12-21 (FR-014, FR-015)**: `formatIngestIssueLines(base, draft, issues)` adds `issueLocation(...)` to each line; it
reads the entry the path names from the draft, so ingestion and its issues do not change. The route, the P+ turn and
`window_check_draft` all call it, so the arms cannot differ. `DraftRecord {outcome, lines}` per draft goes from the window's
own record to `fsd.windows[].checks`. Two new slots: `fullsong.fsd_location`, `fullsong.fsd_record`.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang dev platforms through existing presets)

**Primary Dependencies**: mg_core orchestration (Qt-free) for the loop and formatter; Qt 6 Core only in the
`mg_real_validation` harness (CLI options, the `window_check_draft` tool, result.json)

**Storage**: `result.json` in the run's `--out` folder (new `fsd` block in study mode only); no ledger or workspace format change

**Testing**: CTest `fullsong.fsd_same_call_both_arms` (Qt test, mock adapter + transport spy) and the existing
`core.full_song_standalone` extended; targeted runs per cycle-time rule 2

**Target Platform**: Windows x64 (record); Linux/macOS build the same code unchanged

**Project Type**: native library + harness CLI (`mg_real_run fullsong`)

**Performance Goals**: none new; P+ adds at most N-1 requests per attempt, bounded by MG-1133's N and the existing budget path

**Constraints**: mg_core never links Qt; 0 real sends in every test; no key file read; default runs byte-identical
(FR-011); mock runs pause during quiet windows and never touch the frozen bin-root (steer §3)

**Scale/Scope**: ~5 files changed, 1 new test source; one new enum value; three new strict CLI options

**Dependencies (implement waits on)**: MG-1133 (per-attempt bound N in `FullSongOptions`, matched-prompt constants for
the shared and T-only sentences), MG-1101 (final turn without tools, counted inside N for T), MG-1127 (mock adapter
and transport spy). FS-D specify..analyze proceed now (pipelined Spec Kit); implement starts once they are reported done.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 in existing targets; no platform code; no new tool or Python | Pass |
| II Offline, deterministic core | Formatter, hash and loop live in mg_core with no Qt or network; the sort makes issue text deterministic; provider output stays labelled nondeterministic | Pass |
| III Modular, safe integrations | No new provider path; P+ sends through the same `SharedBudgetProvider` guard; no GEN tool, no second route; offline default untouched | Pass |
| IV MIDI correctness | No MIDI import/export change; validation is the existing `ingestRoleResultJson` | Pass (n/a) |
| V Test-first evidence | `fullsong.fsd_same_call_both_arms` written with the change, with planted negatives that fail without it; mocks never counted as real models | Pass |
| VI Honest claims | Records counts and hashes only; no quality claim | Pass |
| VII Provenance, privacy | No secrets, no key reads in tests; issue lines carry fixed validator text only (never model text, `result_ingestion.h:111`) | Pass |

Post-design re-check (after Phase 1): unchanged, all pass. No violations, Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/1144-mg-1144-fs-d-one-identical-validation-call-inside/
├── plan.md              # This file
├── research.md          # Phase 0
├── data-model.md        # Phase 1
├── quickstart.md        # Phase 1
├── contracts/
│   ├── cli-fullsong-fsd.md   # options, exit codes, messages
│   ├── issue-text.md         # line format, order, cut, hash
│   └── result-fsd.md         # result.json fsd block
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/result_ingestion.h   # formatIngestIssueLines, issueTextFormatSha256, kIssueLineLimit
src/orchestration/result_ingestion.cpp
include/midigenesis/orchestration/full_song_workflow.h # PlanFeedback, kPlanFeedbackSentence, draftValidator, onDraftChecked, FsdWindowCounts
src/orchestration/full_song_workflow.cpp               # checkDraft lambda, P+ inner loop, counters
tests/tools/real_validation.cpp                        # --variant/--issue-text-sha256/--check-draft-metric, tool, fsd block, mock scripts
tests/qt/fsd_same_call_check.cpp                       # new: fullsong.fsd_same_call_both_arms
tests/qt/CMakeLists.txt                                # registration
tests/core_standalone/full_song_check.cpp              # core cases (gate-built)
```

**Structure Decision**: existing single-project layout; the shared parts go in mg_core orchestration beside the validator
they format, the CLI parts in the existing harness that already owns `fullsong` and `window_check_draft`.

## Complexity Tracking

No constitution violations; nothing to justify.
