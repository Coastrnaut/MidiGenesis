# Feature Specification: MG-2329 Packaged piano roll draws without OpenGL (extends MG-123)

**Feature Branch**: `feat/spec-ahead-6`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Rule-8 addition to the passed MG-123 Windows deployment (source R8-056, unit CX011-0055). AC-1: apply software piano roll without GL @ piano-roll-screen, test backlog.r8_056.ac01 (planted: MG-123 as passed fails). AC-2 is covered elsewhere (r8_covered, R-IDEA-6154) and is not in scope here.

## What already exists on main

- The package leaves out the software OpenGL library, and the package check refuses a package that ships it (MG-123, MG-133 review).
- The piano roll draws in software by default and falls back to software for every OpenGL problem (MG-429, MG-549). Widget tests cover each refusal reason with simulated probe results.
- The packaged-start check starts the studio only to show its window (`--smoke-test`). It never opens the piano roll screen, and it never shows that the roll draws when OpenGL cannot be used.

## Smallest testable reading

The packaged studio opens its piano roll screen, draws a song in software, and says so, with OpenGL turned off for the whole start, so that no OpenGL context is ever made. The packaged-start check runs this start from the package with the clean path. The start ends with an error when the roll did not draw, or did not draw in software.

## Clarifications

### Session 2026-12-22

- Q: What are the switch and the check called? → A: The switch is `--no-gl` (a person can use it too, for example with a broken driver). The check is `--smoke-roll`. Both are command-line words only; no setting is stored.
- Q: How long does the piano roll check wait for a drawn frame? → A: Up to 5 seconds after the window shows. With no frame by then it prints the line with frames 0 and exits 1.
- Q: Which platforms run the new packaged start? → A: The Windows packaged-start check (the gate's package step and backlog.r8_056.ac01). The switch and the check work on Linux and macOS too, but their package smoke files are not changed by this id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The installed studio's piano roll works on a machine without usable OpenGL (Priority: P1)

A person installs the studio on a machine whose graphics driver has no usable OpenGL (a remote desktop, a basic display driver, a broken driver). They start the studio with OpenGL turned off and open a song. The piano roll shows the notes and can be edited as usual. Its status says it draws in software because OpenGL is turned off.

**Why this priority**: The only ask of this id.

**Independent Test**: Start the packaged studio with OpenGL turned off and the piano roll check. It exits 0 and prints one line naming the software path, the reason "OpenGL turned off at start" and at least one frame drawn. Starting a build where the roll would not draw, or would draw accelerated, exits 1.

**Acceptance Scenarios**:

1. **Given** the package, **When** the studio starts with OpenGL turned off and the piano roll check, **Then** the roll screen shows a demo song, draws at least one frame in software, prints "piano roll: software (OpenGL turned off at start), frames <n>, contexts 0" and exits 0.
2. **Given** OpenGL turned off, **When** the person asks for accelerated drawing (the existing preference "on"), **Then** the roll still draws in software and states the same reason. No OpenGL context is made during the start.
3. **Given** the packaged-start check, **When** it runs on the package, **Then** it runs the piano roll start with the clean path and the start must exit 0.
4. **Given** MG-123 as passed (no piano roll start in the check), **When** the test runs, **Then** it fails.

### Edge Cases

- OpenGL turned off with the preference "off" (the default): software, with the reason "OpenGL turned off at start". The reason for turning off is the stronger one: it comes before every other reason (preference off, module missing, remote session, lost context, no context, old OpenGL, software renderer).
- A start without the switch: unchanged. The roll follows its preference and the probe exactly as today.
- A build without the OpenGL module: the switch is accepted and the roll draws in software, as before.
- A start with no visible window (a failed platform plugin): exit 1 with the reason. The check reports the start failed.
- Song kinds: the start draws a demo song held in memory. Nothing is saved, and no workspace or `.mgproj` file is written. Drawing is the same for both song kinds.
- Edit path: the check makes no edit. Edits in a roll that draws in software use the same path as always (the roll's gesture goes to the studio document's apply, and in a song workspace to the workspace commit).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio MUST accept a start switch (`--no-gl`, Clarifications Q1) that turns OpenGL off for the whole start. With it, the piano roll MUST draw in software whatever its preference, and MUST never try to create an OpenGL context.
- **FR-002**: The roll's render status MUST then give the reason "OpenGL turned off at start".
- **FR-003**: The studio MUST offer a piano roll start check (`--smoke-roll`) that shows the window, opens the piano roll screen on a demo song, waits up to 5 seconds for at least one drawn frame, prints one line with the path, the reason and the frame count, and exits 0 only when the roll drew in software at least once; otherwise it exits 1.
- **FR-004**: The packaged-start check MUST run that piano roll start, with OpenGL turned off, from the package with the clean path, and MUST expect exit 0. It is left out with the existing no-GUI option, like the window start.
- **FR-005**: Starts without the switch MUST behave exactly as today.
- **FR-006**: The test MUST fail on each planted fault: no piano roll start in the check, MG-123 as passed (FR-004); a switch that does not reach the roll, so another reason is given (FR-001, FR-002); a check that exits 0 without a drawn frame (FR-003); a probe that still makes a context with the switch on (FR-001); and a start without the switch whose decision changed (FR-005).

## Success Criteria *(mandatory)*

- **SC-001**: The packaged-start check lists the piano roll start with expected exit 0, and the check passes on a package whose studio prints the software line and exits 0.
- **SC-002**: With OpenGL turned off, 0 OpenGL contexts are made during the piano roll start.
- **SC-003**: Each planted fault fails the test. (Decision 494, 2026-12-31: outside money, keys, consent, privacy and lost
  work an ordinary test is enough, so the planted faults are not run.)

## Assumptions

- No provider and no network are involved. There is no spend, and no mock model counts as a real model.
- Stored songs replay unchanged: no stored format changes. A start without the switch takes the old route.
- There are no metric registry rows, and nothing the CHART reads changes.
- The GUI parts belong to the studio window slot. The package check parts are shared with the package tooling. Estimate: about 3 h.
