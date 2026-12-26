# Feature Specification: Every test program is guarded when it is started by hand

**Feature Branch**: `feat/mg-4879-every-test-program-guarded`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4879: "Every test program is guarded when it's started by hand, also outside the three runners (MG-4742's research R5):
no real key store, no real key-ring record, no program without the marker, no address outside this computer, unless the person
names one of the two paid test paths. A check lists every test program and turns red for one without the guard."

## Background

`MG_NO_LIVE_CALLS=1` keeps a run away from real models (MG-3774), from the person's stored keys and from their key-ring record
(MG-4741). The test tool (CTest) sets it, and since MG-4742 the three test runners `mg_core_tests`, `mg_qt_tests` and
`mg_studio_tests` set it themselves. About sixty smaller test programs do not: tests of the evidence tools, stand-ins, fixture
writers and independent checkers. A person who starts one by hand has no guard, and neither has any program that it starts.

Two more gaps: with the variable at `0`, a test runner opens everything for every one of its test programs, not only for the one
that is meant. And nothing would notice a new test program without the guard.

There are two deliberate ways from the tests to a paid model (MG-4742, FR-011): the program `mg_real_run`, and
`mg_qt_tests provider_smoke --key-file FILE` with the variable at `0`.

## Clarifications

### Session 2026-12-25

No one was asked; each answer is a documented default that can be changed later.

- Q: What is a "program without the marker"? → A: A model program such as Claude Code. Test programs still start the product's own
  programs and helpers; those inherit the guard (FR-002).
- Q: Does the value `0` still open a test runner in general? → A: No. It opens only the paid path that is named on the same command
  line. Everywhere else it counts as "on", with one line that says so (FR-003, FR-004). This narrows FR-002 of MG-4742.
- Q: `hybrid_run` talks to a model server on this computer and needed `0`. Is it a third path? → A: No. It keeps the guard; with `0`
  it may reach only the one address on this computer that it was given (FR-005).
- Q: Is a paid path without its key file a paid path? → A: No. `provider_smoke` without `--key-file FILE` stays guarded (FR-003).
- Q: Which programs count as test programs? → A: Every program that the build makes from the tests folder, stand-ins and independent
  checkers included. Product programs and developer tools do not count, and must not carry the test guard (FR-006, FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Any test program is safe to start by hand (Priority: P1)

A developer starts one of the smaller test programs from a shell. It cannot reach the key store, the key-ring record, a model program
or an address outside this computer, and neither can a program that it starts, although the developer set nothing.

**Why this priority**: the person's money and keys depend on it, and sixty programs have no protection today.

**Independent Test**: start each test program without the variable and let it report its guard before it does anything; each says "on".

**Acceptance Scenarios**:

1. **Given** the variable is absent or empty, **When** any test program starts, **Then** the guard is on before the program's own work
   begins, and in every program that it starts.
2. **Given** the variable has any other value, `0` included, **When** a test program outside the three runners starts, **Then** the
   guard is on, and one line on standard error says why the value was not followed.

---

### User Story 2 - Only a named paid path opens the guard (Priority: P1)

A person who has approved a paid run names it: `mg_real_run`, or `provider_smoke` with its key file and `0`. Nothing else is
opened by `0`.

**Why this priority**: a forgotten `0` in a shell would otherwise open every later test of that shell.

**Independent Test**: ask the Qt test runner for its guard's state with `0`, once with the paid path named and once with another test
program; only the first says "off". Neither starts the test program.

**Acceptance Scenarios**:

1. **Given** the variable is exactly `0`, **When** `mg_qt_tests provider_smoke --key-file FILE` starts, **Then** the guard is off and one
   line on standard error says that real models and stored keys can be reached.
2. **Given** the variable is `0`, **When** any other test program starts, `provider_smoke` without `--key-file FILE` included, **Then**
   the guard is on and one line says which command it would have been followed for.
3. **Given** the variable is absent, **When** the paid path is named, **Then** the guard is on.
4. **Given** the variable is `0`, **When** `hybrid_run` starts with a model address on this computer, **Then** it reaches that address and
   nothing else is open; without `0` it is refused as before.

---

### User Story 3 - A new test program cannot be forgotten (Priority: P1)

Someone adds a test program. It gets the guard without doing anything, and a check lists every test program of the build and fails when
one has no guard.

**Why this priority**: the protection must not depend on memory.

**Independent Test**: run the check on the build: it names the number of test programs and passes. Take the guard out of one
program: the check fails and names that program, without starting it.

**Acceptance Scenarios**:

1. **Given** the build, **When** the check runs, **Then** it lists each program as test, paid or product, and passes only when every test
   program carries the guard and reports it as on.
2. **Given** a test program without the guard, **When** the check runs, **Then** it fails, names the program and does not start it.
3. **Given** a second program that claims to be a paid path, a program of unknown origin, or a product program that carries the test
   guard, **When** the check runs, **Then** it fails and names the program.

### Edge Cases

- A test program that belongs to the default build but was not built: the check fails and says so. One that is left out of the
  default build on purpose and was not built is listed as "not built".
- The setting that asks a program to report its guard is left in a person's shell: every test program then ends with a failure
  status and does nothing. It can never look like a passed test.
- A test that changes the variable during its own run is not affected; the guard acts once, at the start.
- A test program started by another test program with the variable removed: it sets the guard again itself.
- `MG_NO_LIVE_CALLS=1` prints nothing, so programs whose output is compared stay the same under CTest.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every test program of the build MUST set `MG_NO_LIVE_CALLS=1` before its own work begins when the variable is absent,
  empty or not understood. `1` MUST be kept silently.
- **FR-002**: The value MUST be inherited by every program that a test program starts. With it, the rules of MG-3774 and MG-4741 hold: no real
  key store, no key-ring record of the person, no model program without the stand-in marker, no address that is not a planted
  stand-in on this computer.
- **FR-003**: `0` MUST turn the guard off only for `mg_qt_tests provider_smoke` with `--key-file` and a file name on the same command line,
  with one line on standard error. `mg_real_run` MUST keep the variable as given (MG-4742, FR-010).
- **FR-004**: In every other case `0` MUST be replaced by `1`, with one line on standard error that names the command it is followed for.
- **FR-005**: `hybrid_run` with `0` MUST keep the guard on and may reach only the port of its own endpoint, and only when that endpoint is
  on this computer. Without `0` it MUST NOT reach a model server.
- **FR-006**: The guard MUST come from one place that applies to every test program of the build, so that a new one gets it without any
  line of its own.
- **FR-007**: A check in the test suite MUST list every program of the build and MUST fail, naming the program, for: a test program without
  the guard or whose report is not "on" when the variable is absent or `0`; a paid path other than `mg_real_run`; a program of
  unknown origin. It MUST NOT start a program that does not carry the guard.
- **FR-008**: A product program or developer tool MUST NOT carry the test guard; the check MUST fail for one that does.
- **FR-009**: Asked for its report, a guarded program MUST print one line with the guard's state and end with a failure status before its own
  work begins.
- **FR-010**: The build guide and the guides for `hybrid_run` and `provider_smoke` MUST describe the rule.

### Key Entities

- **Program list**: one line per program of the build: its kind (test, paid, product, unknown), name, file, and whether it is left
  out of the default build.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the test programs of the build report "on" when they are started without the variable, and with `0`.
- **SC-002**: Of all commands tried with `0`, exactly one, the named paid path, reports "off".
- **SC-003**: The check fails for each of its four planted lists and for a real test program built without the guard, and names the program each
  time.
- **SC-004**: `hybrid_run` against a stand-in server on this computer: at least 1 request with `0`, exactly 0 without it.
- **SC-005**: No test changes its result under CTest because of this feature.
- **SC-006**: Each rule has a planted fault that turns its test red. No plant and no test contacts a real model or the real key store.

## Assumptions

- Test scripts (Python and CMake files) are not programs of the build. Started by hand, a script that starts a product program has
  the guard only when the shell sets it. The build guide says so.
- Product programs and developer tools (`mg_evidence`, `mg_job_run`) follow the variable but do not set it: a person uses them for approved runs.
- `mg_real_run` stays reachable only by naming it; MG-1081 and MG-4742 keep it out of the runners and out of CTest.
- The guard is a protection against accidents, not against someone who changes the test code.
- Ten existing tests write made-up keys to the real store under names the guard allows (MG-4741, Known limit). MG-4831 moves them off it.
