# Implementation Plan: MG-504 Preference feedback

**Branch**: `504-mg-504-preference-feedback` (worktree branch `worktree-agent-a3ec55a21e8212cf4`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free preference feedback in `mg_core` (`include/midigenesis/orchestration/preference_feedback.h`,
`src/orchestration/preference_feedback.cpp`). `recordPreference(song, ids, {first, second, choice, reason}, actor, at)`
(person only, writable, two different hash-verified candidates of the same task, reason checked by the shared MG-503
`validatePersonText` rule without line breaks, <= 500 bytes) appends one `candidate.preference` event (subject = task;
payload {schema, first, second, choice first|second|no_preference, reason, actor}). `resetPreferences(task)` (person
only, refuses when nothing is active) appends one `candidate.preference.reset` event {retired}. `activePreferences` and
`preferenceResets` replay the task's events (choices after the latest reset are active). `preferenceSummary` tallies
chosen / not chosen / no preference per stored candidate and fits the existing MG-283 `pref::fitBradleyTerry` on the
active choices (provenance User, outcome +1/-1/0) with its sufficiency and data label. Nothing touches versions,
branches, candidates, annotations or tasks; nothing has a network path. The undocked Qt `PreferenceFeedbackPanel`
records, lists, summarizes and resets (confirmation with the history notice).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets.

**Primary Dependencies**: MG-363 candidate store, MG-283 preference model, MG-503 `validatePersonText`, workspace events.

**Storage**: events only; no migration.

**Testing**: `core.preference_feedback` (Qt-free): refusal table storing nothing; choices; tallies and fit equal an
independent `fitBradleyTerry` of the same comparisons; label "insufficient"; no attempts and no reason in the role
context; reset retires choices with heads, revision count, candidate records/music and annotations unchanged; reset
refusals (nothing active, agent); later choices count; reopen; read-only. `test_candidate_feedback_sqlite` gains a
preferences restart slot. `test_preference_feedback_panel` (offscreen).

**Constraints**: Qt-free, no network; person-owned records.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| V Test-first | Pass. |
| VI No unsupported claims | Pass: summary says stated preference, not quality; provisional label. |
| VII Personal preference data stays local | Pass: no network path; never in role context. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/preference_feedback.h, src/orchestration/preference_feedback.cpp
src/gui/preference_feedback_panel.{h,cpp}
tests/core_standalone/preference_feedback_check.cpp, tests/candidate_feedback.cmake,
tests/workspace_qt/test_candidate_feedback_sqlite.cpp, tests/gui/test_preference_feedback_panel.cpp
docs/round3/research/mg-504-preference-feedback.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

One store transaction per choice or reset; reads replay one snapshot. UI thread only.

## Complexity Tracking

None.
