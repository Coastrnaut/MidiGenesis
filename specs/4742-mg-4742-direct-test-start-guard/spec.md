# Feature Specification: A test program started directly is guarded too

**Feature Branch**: `feat/mg-4741-4742-test-guards`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4742: "A test program started directly (by hand or by a CI step) runs with MG_NO_LIVE_CALLS=1 unless a person
explicitly turned it off; the CI workflows set it for every step; the guard's own check refuses a test that removes or changes
the variable through ENVIRONMENT_MODIFICATION."

## Background

`MG_NO_LIVE_CALLS=1` keeps a test away from real models (MG-3774) and from the person's stored keys (MG-4741). Only the test tool
(CTest) sets it. Two steps of the Windows build check start test programs directly after a failure, and so does a developer who
runs one by hand. Those runs have no guard. The check that every test carries the variable reads one list of settings and does
not see a second list, `ENVIRONMENT_MODIFICATION`, with which a test could remove the variable again.

The test programs live in three test runners: `mg_core_tests`, `mg_qt_tests` and `mg_studio_tests`.

## Clarifications

### Session 2026-12-25

No one was asked; each answer is a documented default that can be changed later.

- Q: A person set the variable to something themselves. Is that kept? → A: Only `0` (off) and `1` (on) are kept. Every other value
  is read as "on", because the product reads anything but `1` as "off" and a misspelling would drop the guard unseen (FR-002, FR-003).
- Q: Do the two direct steps of the Windows workflow each get the setting, or the whole workflow? → A: The whole workflow, in all
  three files. That covers both steps, the direct starts in the Linux and macOS files, and any step added later (FR-005).
- Q: Is a harmless operation in the second list, such as `MG_NO_LIVE_CALLS=set:1`, allowed? → A: No. One rule without exceptions is
  easier to check, and no test needs it (FR-006).
- Q: Are test programs outside the three runners changed? → A: No, they are listed. They are stand-ins and tests of the evidence
  tools; a later feature can add the guard if the list shows a need (FR-008).
- Q: A tool loop started by hand without the variable could start the real Claude Code program (lead's finding). Who may? → A: Only
  the consented runs of `mg_real_run --backend cli`; every other caller gets marked stand-ins only (FR-009, FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Running a test by hand is safe (Priority: P1)

A developer starts one test program from a shell to look at a failure. It cannot reach a real model or a stored key, although the
developer set nothing.

**Why this priority**: this is the common way to look into a failure, and the one without any protection.

**Independent Test**: start each test runner without the variable and ask it for the guard's state; it says that the guard is on.

**Acceptance Scenarios**:

1. **Given** the variable is absent or empty, **When** any of the three runners starts, **Then** the guard is on before the chosen
   test program starts, and in every program it starts.
2. **Given** the variable is `1`, **When** a runner starts, **Then** the guard is on and nothing extra is printed.

---

### User Story 2 - A person can still turn it off on purpose (Priority: P1)

A person runs one of the two documented tools that contact a real model on purpose (`hybrid_run`, `provider_smoke`), which are
programs of a test runner. They set `MG_NO_LIVE_CALLS=0` for that run.

**Why this priority**: without a documented way the two tools would stop working.

**Independent Test**: start a runner with `0`; it says that the guard is off and prints one line that says so.

**Acceptance Scenarios**:

1. **Given** the variable is exactly `0`, **When** a runner starts, **Then** the guard stays off and one line on standard error says
   that real models and stored keys can be reached.
2. **Given** any other value (for example `true`, `off`, `01` or a space), **When** a runner starts, **Then** the guard is on and one
   line on standard error names the value that was not understood.

---

### User Story 3 - Build checks are guarded in every step (Priority: P1)

Each step of the Windows, Linux and macOS build checks runs with the guard on, whether it starts tests through the test tool or
directly.

**Why this priority**: these runs happen without anyone watching.

**Independent Test**: read the three workflow files; each sets the variable for the whole workflow and no step changes it.

**Acceptance Scenarios**:

1. **Given** the three workflow files, **When** the guard's check reads them, **Then** it passes.
2. **Given** a copy in which the setting is missing or a step gives another value, **When** the check reads it, **Then** it fails and
   names the file.

---

### User Story 4 - No test can quietly drop the guard (Priority: P1)

A test that removes or changes the variable through the second list of settings is refused by the guard's check.

**Why this priority**: the check would otherwise report "every test is guarded" when one is not.

**Independent Test**: give the check a planted test that carries `MG_NO_LIVE_CALLS=1` and also `MG_NO_LIVE_CALLS=unset:`.

**Acceptance Scenarios**:

1. **Given** a planted test with `ENVIRONMENT_MODIFICATION` holding `MG_NO_LIVE_CALLS=unset:`, **When** the check runs, **Then** it
   fails and names the test and the entry.
2. **Given** a test whose second list changes only other variables, **When** the check runs, **Then** it passes.

### Edge Cases

- Any other operation on the variable in the second list (`set:1`, `reset:`, `string_append:x`): refused as well; the one central
  place sets it.
- The name in another case (`mg_no_live_calls`): refused in both lists, because Windows treats it as the same variable.
- A test program that switches the guard off and on inside its own run, to test it, is not affected: the start is over by then.
- Test programs that are not in one of the three runners are not covered; they are listed (FR-008).
- The paid-run program `mg_real_run` is not a test runner. It shares the start routine and must say there that it leaves the variable
  alone, so consented paid runs keep working; a value that a person gives it still holds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the three test runners MUST set `MG_NO_LIVE_CALLS=1` when it is absent or empty, before the chosen test program
  starts; programs started from it inherit the value.
- **FR-002** (narrowed by MG-4879: only for the named paid path): Exactly `0` MUST leave the guard off, with one line on standard error. `1` MUST be kept silently.
- **FR-003**: Any other value MUST be replaced by `1`, with one line on standard error that names the value.
- **FR-004**: Each runner MUST be able to say the state of the guard: `<runner> --live-call-guard` prints
  `MG_NO_LIVE_CALLS=1 guard=on` or `MG_NO_LIVE_CALLS=0 guard=off` and ends with status 0.
- **FR-005**: The Windows, Linux and macOS workflows MUST set `MG_NO_LIVE_CALLS` to `1` for every step, and no step may give another
  value. A command that empties its environment (`env -i`, the Linux package step) MUST set it again as its first value. A check
  MUST fail when that is not so.
- **FR-006**: The guard's check MUST refuse a test whose `ENVIRONMENT_MODIFICATION` names the variable, whatever the operation, and
  MUST name the test and the entry.
- **FR-007**: The guides for `hybrid_run` and `provider_smoke` MUST show how to turn the guard off for that run, and the build guide
  MUST describe the rule for directly started test programs.
- **FR-008**: The test programs outside the three runners MUST be listed in this feature's research, with whether each can reach a
  real model or a stored key.

- **FR-009**: The tool loop that starts the Claude Code program (`tests/tools/cli_bridge/cli_tool_loop.cpp`) MUST refuse a program that
  is not a marked stand-in, also when the variable is absent. The one exception MUST be asked for by its caller: `mg_real_run` with
  `--backend cli` and without `--mock yes`. The variable at `1` still refuses there. The program's name MUST be
  resolved once: the file whose marker was read is the file that starts, and a name that gives no file starts nothing. A check MUST fail when any other test source uses
  the exception, and the same commands driven inside a test runner MUST NOT have it.
- **FR-010**: `mg_real_run` MUST keep the variable as given; it does not turn the guard on or off.
- **FR-011**: There are exactly two deliberate ways from the test programs to a paid model, both started by a person: `mg_real_run`
  with the variable not at `1`, and `mg_qt_tests provider_smoke --key-file FILE` with the variable at `0`. `hybrid_run` reaches
  a model on this computer only. No other test program may get one.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 3 runners, started without the variable, report the guard as on.
- **SC-002**: For absent, empty, `0`, `1` and two other values, the reported state and the number of printed lines are as FR-001 to
  FR-003 say, on all 3 runners.
- **SC-003**: All 3 workflow files pass the check, and 3 planted copies fail it.
- **SC-004**: Planted tests that remove or change the variable are refused in every planted form.
- **SC-005**: Each rule has a planted fault that turns its test red.
- **SC-006**: Without the variable the tool loop refuses an unmarked file (0 starts) and still runs the marked stand-in. With a folder of the program's
  name in the working folder and an unmarked program of that name in PATH there are 0 starts, with and without the variable.

## Assumptions

- `0` is the one spelling of "off", because it is the opposite of the `1` that is already in use and cannot be typed by accident.
  An unknown spelling is read as "on", the safe side.
- The meaning of the variable inside the product does not change: only exactly `1` turns the guard on there (MG-3774).
- Old, already built copies of the test runners are not changed.
