# Implementation Plan: Approved "more space" control with note diff, and recorded owner task sessions

**Branch**: `specs/r8-next` (spec folder `specs/1095-mg-1095-more-space-control-owner-sessions`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1095-mg-1095-more-space-control-owner-sessions/spec.md`

## Summary

A Qt-free core function computes a "more space" proposal for a selection (lane budget x 0.75, minimum 1, thinning
only unlocked notes in the selected bars, using the existing arrangement thinning rule) and returns the removed notes
per track (R1). The Studio 2.0 shell adds the control, shows the diff and submits the proposal through the workspace
service, present only when the approval file was found at configure time (R2, R3). Owner task sessions are
plain files checked by `mg_repo_check owner-sessions` (R4). Tests compare the shown diff with the independent SMF
oracle (R5).

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets (shell only), CMake 3.28

**Primary Dependencies**: workspace service (staged proposals, undo, stale refusal), arrangement thinning in
`src/generators/rhythm_arrangement.cpp`, independent SMF oracle `tests/oracles/fileformat`, MG-1077 (S19 order)

**Storage**: approval file `docs/lab/engineering/owner-tools/approvals/more-space.json`; sessions
`docs/lab/engineering/owner-tools/sessions/*.md`

**Testing**: `core.more_space` (proposal, locks, budget floor, meter change), `gui.more_space_control` (offscreen,
presence, diff equals oracle, undo, keyboard, accessible name), `governance.owner_sessions` + `_selftest`

**Target Platform**: Windows of record; tests run on Linux/macOS too

**Project Type**: desktop application feature + governance check

**Performance Goals**: proposal for a 16-bar selection on the fixture in under 200 ms

**Constraints**: core stays Qt-free; no provider call or network; no edit to `regenerateSelection` (F14) or export
functions; no participant counts or quotas

**Scale/Scope**: one control, one core function, one check, three test files

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| Qt-free core | PASS | proposal function in `src/generators/`, no Qt |
| Single workspace service | PASS | change goes through a staged proposal; locks and stale revision enforced |
| Offline default | PASS | no provider call |
| Honest evidence | PASS | sessions only from people; automated and human results separate |
| Accessibility | PASS | keyboard, accessible name, existing scans extended |

## Project Structure

```text
include/midigenesis/generators/more_space.h, src/generators/more_space.cpp   (new, Qt-free)
src/gui/studio_shell.cpp                                                    (control, diff view, palette entry)
tests/core/test_more_space.cpp, tests/gui/test_more_space_control.cpp       (new)
tools/repo_check/checks/owner_sessions.cpp                                  (new)
docs/lab/engineering/owner-tools/approvals/, docs/lab/engineering/owner-tools/sessions/
```

**Structure Decision**: no edit to `src/generators/rhythm_arrangement.cpp` (not an F23 file, FR-012). `more_space`
calls the existing thinning if it is callable; otherwise it applies the same documented rule with a parity test
(`core.more_space` compares its result with the arrangement's thinning on the fixtures) and a request goes to the
generator owner to expose the function.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/more-space.md](contracts/more-space.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
