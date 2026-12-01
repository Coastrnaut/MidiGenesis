# Implementation Plan: MG-394 Simple mode

**Branch**: `worktree-agent-ae993ddbb57e86810` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Core (`include/midigenesis/shell/simple.h`, `src/shell/simple.cpp`, mg_core, Qt-free, offline):
- Limits `kMaxPromptChars` 4000, tempo 40..200, length 60..1200 (static_assert-checked).
- `SimpleSettings {optional genre, tempo, seconds, key; seed}`; `simpleRequest(prompt, settings)`: blank prompt and
  no setting -> `shell.simple.empty_brief`; then prompt_too_long, genre (gen::findPreset), tempo, length, key
  (tonic 0..11, theory::findScale); `ai::compilePrompt` -> overlay explicit settings -> `ai::planFromConstraints(seed)`
  (failure -> `shell.simple.plan`) -> `ai::requestFromPlan`; title = first 60 characters of the prompt or "Untitled".
- `FlowState {Empty, Ready, Creating, Created, Listened, Failed, Cancelled}`, `FirstSongFlow` (`setBrief`, `start(job)`
  with busy/empty/no_job refusals, `finished(job, state, detail)` ignoring other jobs, `listened()`, `next()` with one
  `NextAction {id, label, primary}` per state, `statusText()` without percentages or estimates).

Qt:
- `src/gui/simple_compose_page.{h,cpp}` `SimpleComposePage` (object name `composePage`) replacing the MG-393
  placeholder: title, state label `simpleState`, `simplePrompt`, `simpleStyle`, `simpleTempo`, `simpleLength`,
  `simpleKey` ("From the description" special values), `simpleCreate`, `simpleCancel`, `simpleNext`,
  `simpleMoreOptions` (triggers actionCompose), `simpleProgress` (JobManager::state of the job), `simpleSaveState`
  (attached: version saved with revision; read-only; legacy: not saved to a file). Create -> `MainWindow::composeAsync`;
  JobManager::jobFinished -> flow; Listen -> actionPlay (flow.listened when the transport plays); Open in Edit ->
  StudioShell::switchTo(Edit). Seed increments per start.
- `StudioShell` hosts the page as the Compose page and exposes `composePage()`.
- Harness `tests/tools/ux_baseline.cpp`: `--shell studio2` runs only journey S1/simple: fresh temporary song
  workspace + studio2 window (setup, not timed), then typing (not primary), Create song (primary), wait for the job,
  next action Listen (primary); oracle: playing, document attached, revision `w1-`, a second read-only document on the
  same workspace sees the same note count; prints `first song (studio2 simple): primary=N outcome=... runs=R stable=...`;
  exit 1 on script error, unstable counts or primary > 3. CTest `ux.studio2_first_song` (RUN_SERIAL, offscreen).

## Technical Context

C++20 MSVC /W4 /WX, Qt 6 Widgets. Tests: `core.shell_simple` (brief refusal table and overrides; offline compose of
the request; exhaustive flow table; journey count 2 <= 3; no percentage/estimate texts); `test_simple_mode` (page
widgets and names; empty state; refusals shown without a job; create -> job -> Created -> Listen plays -> Open in Edit
switches; cancel and failure leave the song unchanged; legacy and attached save texts) RUN_SERIAL;
`ux.studio2_first_song`. Regression: `ux.usability_baseline` (classic journeys unchanged), `test_workspace_switcher`.

## Constitution Check

| Principle | Status |
|---|---|
| II Offline, Qt-free core | Pass (no provider path on the page; compiler/planner in mg_core) |
| V Test-first | Pass |
| VI Honest claims | Pass (actual job states only; harness counts are automation, not user research) |
| Studio 2.0 durability | Pass (completed job = one committed version through the document) |

## Project Structure

```text
include/midigenesis/shell/simple.h, src/shell/simple.cpp
src/gui/simple_compose_page.{h,cpp}, src/gui/studio_shell.{h,cpp}
tests/core_standalone/shell_simple_check.cpp, tests/gui/test_simple_mode.cpp, tests/shell.cmake
tests/tools/ux_baseline.cpp, tests/CMakeLists.txt (ux.studio2_first_song)
docs/round3/research/simple-mode.md; sources S674, S675
```

## Complexity Tracking

None. Post-design re-check: all gates pass.
