# Feature Specification: A missing Claude Code program gives the right reason

**Feature Branch**: `feat/mg-5149-missing-cli-program-reason`
**Created**: 2026-12-26
**Status**: Draft
**Input**: Lead, 2026-12-26: "The product finding is MG-5149 (a missing Claude Code program gives the wrong reason)." Found while repairing the flaky `test_real_validation_cli` test (branch `fix/real-validation-gapless-swap`, 4f544f6e9a): when the chosen Claude Code program file is not at its path, for example in the moment an update has renamed it away, nothing starts, but the reason given is wrong. With `MG_NO_LIVE_CALLS=1` set, the live-call guard answers `provider.live_refused` ("MG_NO_LIVE_CALLS=1 is set: no live model call outside a consented run; nothing was started"). Without it, the person reads `cli.binary_unreadable` ("the Claude Code program file could not be read; nothing was started"). Neither says that the program was not found.

## Clarifications

### Session 2026-12-26

- Q: Which sentence and code does this branch use for a missing program while the new sentence waits for the owner? → A: The existing true sentence and code, `cli.binary_unreadable` "the Claude Code program file could not be read; nothing was started"; the new `cli.program_not_found` code and sentence go on a branch of their own for the owner (lead 2026-12-26).
- Q: Which start paths get the missing-file check first? → A: Both places that check the program today: the studio route's program confirmation (used by studio, batch and factory sends) and the CLI run itself (used by experiment lanes and real_validation).
- Q: Does the missing-file check replace the unreadable check? → A: No. It runs first and stops before the live-call guard; the unreadable check stays where it is for a present file that cannot be read.

### Session 2026-12-31

- Q: The new sentence was meant for a branch of its own. Where is it now? → A: In a commit of its own on the same branch, which the owner's no takes out alone (lead brief 2026-12-31: new texts in commits of their own). The code stays `cli.binary_unreadable`, because a batch already pauses at it. The sentence names no path: it goes into run records, and a path holds the person's name.
- Q: What do the later cells of a run say after the first refusal? → A: `real.halted`, as after any other refusal that stops a run; the first refused cell and the run's own reason name the missing program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person learns that the program is not there (Priority: P1)

A person has chosen Claude Code as the backend. Between two songs, Claude Code updates itself and for a moment there is no file at the chosen path, or the person has uninstalled or moved it. The person starts the next song. Nothing starts, and the reason says the Claude Code program was not found at its path, names the path, and says it may be in the middle of an update, so trying again shortly or choosing the program again is the next step.

**Why this priority**: Today the person is told the file "could not be read", which points to permissions or a damaged file, so they look in the wrong place. This is the whole finding.

**Independent Test**: In a temporary folder, choose a planted stand-in program, start one cell (it starts), remove the file, start the next cell: nothing starts and the reason is the missing-program reason of FR-002 (on the owner branch: the not-found code, naming the path).

**Acceptance Scenarios**:

1. **Given** a chosen Claude Code program whose file is not at its path, **When** the person starts a song or a cell, **Then** nothing starts, no outbound content is sent, and the reason is the missing-program reason (FR-002).
2. **Given** the same missing program **and** `MG_NO_LIVE_CALLS=1` set, **When** a start is attempted, **Then** the reason is still the missing-program reason, not `provider.live_refused`.
3. **Given** a program file that is present but cannot be read (for example locked or without read permission), **When** a start is attempted, **Then** the reason stays `cli.binary_unreadable` with its current text.
4. **Given** the program is back at its path after the update, **When** the person starts again, **Then** the start goes through the usual checks (the changed-program check of MG-4116 included) with no special handling left over from the missing moment.

---

### User Story 2 - The live-call guard keeps refusing every present real program (Priority: P1)

A test or a CI run sets `MG_NO_LIVE_CALLS=1`. Every program file that is present and is not a planted stand-in is still refused by the guard with `provider.live_refused`, exactly as today. The not-found reason only applies when there is no file at all, so it never lets a real program run.

**Why this priority**: The guard is a safety rule (no live model call outside a consented run). Changing the order of checks must not weaken it.

**Independent Test**: With `MG_NO_LIVE_CALLS=1`, start with a present file that is not a planted stand-in: `provider.live_refused`, nothing started. Start with a planted stand-in: it runs. Start with no file: the missing-program reason, nothing started.

**Acceptance Scenarios**:

1. **Given** `MG_NO_LIVE_CALLS=1` and a present program file without the planted marker, **When** a start is attempted, **Then** the reason is `provider.live_refused` and nothing starts (unchanged).
2. **Given** `MG_NO_LIVE_CALLS=1` and a present planted stand-in, **When** a start is attempted, **Then** it runs (unchanged).
3. **Given** `MG_NO_LIVE_CALLS=1` and the path names a folder rather than a file, **When** a start is attempted, **Then** nothing starts and the reason is `provider.live_refused` (a folder is present, so it is not treated as missing).

---

### User Story 3 - The gap test becomes a plain check (Priority: P2)

The test `test_real_validation_cli` slot `missingProgramStartsNothing` today marks its "the reason says not found" check as a known failure. With this feature that mark is removed and the check is a plain pass.

**Why this priority**: It keeps the finding from coming back; it depends on Stories 1 and 2.

**Independent Test**: Run `^test_real_validation_cli$` through CTest: the slot passes with no expected-failure mark, and a plant that restores the old check order turns it red.

**Acceptance Scenarios**:

1. **Given** the feature is in place, **When** `^test_real_validation_cli$` runs through CTest, **Then** `missingProgramStartsNothing` passes with no expected-failure mark and the reason it reads is the missing-program reason (FR-002), not `provider.live_refused`.
2. **Given** a plant that puts the live-call check (or the unreadable check) before the not-found check, **When** the same test runs, **Then** it fails on the reason check.

### Edge Cases

- The file disappears after the not-found check but before the start: the later checks (unreadable, then the start itself) still stop it; nothing is sent twice and no resend happens automatically.
- The path is empty or was never chosen: the existing "no program chosen" handling is unchanged.
- The path is a broken shortcut or link whose target is missing: treated as not found.
- The path names a folder: present, so not "not found"; the existing checks decide.
- A batch or factory run: one missing-program refusal stops that cell with the not-found reason; the cell is kept as not run, the approved plan's bytes are unchanged and nothing is resent automatically.
- The program path contains characters outside ASCII: the reason names it as the person chose it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before any other program check, every Claude Code start path (the studio route, the batch and factory path, and the experiment-lane run) MUST check whether a file exists at the chosen program path. If none exists, it MUST start nothing, send nothing and refuse with the missing-program reason of FR-002, before the live-call guard is asked.
- **FR-002**: The missing-program reason MUST have the code `cli.binary_unreadable` and the sentence "the Claude Code program wasn't found; it may be updating. Nothing was started. Try again in a moment, or choose the program again" (new words, for the owner's yes; without it the earlier sentence "the Claude Code program file could not be read; nothing was started" stays).
- **FR-003**: When the file exists, the existing checks MUST run in their current order with their current codes and texts. That covers the live-call guard (`provider.live_refused`), the unreadable file (`cli.binary_unreadable`), the changed-program check and the flags check.
- **FR-004**: With `MG_NO_LIVE_CALLS=1`, every present program file that is not a planted stand-in MUST still be refused with `provider.live_refused`; the not-found answer applies only when no file is there.
- **FR-005**: A not-found refusal MUST NOT record a program hash, help report or version for that path, and MUST NOT resend or retry by itself; the next start by the person checks again from the beginning.
- **FR-006**: The refusal MUST be shown and logged the same way as the other program refusals (shown to the person, written to the cell or run log). Its log text must be free of secrets.
- **FR-007**: `test_real_validation_cli` `missingProgramStartsNothing` MUST check the not-found reason as a plain check (its expected-failure mark removed). Further tests MUST cover FR-001 to FR-004, including the folder case and the guard with a present non-stand-in file.

### Key Entities

- **Chosen program path**: the Claude Code program the person selected; may briefly have no file during an update.
- **Program refusal**: a code and a text shown to the person and logged; this feature puts the missing-program reason before `cli.binary_unreadable` and `provider.live_refused`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of starts with no file at the chosen path, with or without `MG_NO_LIVE_CALLS=1`, nothing starts and the reason is the missing-program reason of FR-002 (never `provider.live_refused`).
- **SC-002**: In 100% of starts with a present non-stand-in file under `MG_NO_LIVE_CALLS=1`, the reason is still the live-call refusal: the guard refuses as often as before.
- **SC-003**: `missingProgramStartsNothing` passes with no expected-failure mark in 20 of 20 repeated CTest runs, and each plant that restores the old order turns it red.
- **SC-004**: A person who meets the refusal can tell from the text alone what to do next: wait for the update or choose the program again.

## Assumptions

- The new sentence is a draft until the owner's yes.
- "Exists" means a file (or a link resolving to a file) is at the path at the moment of the check. A folder counts as present.
- No new setting, retry or waiting is added; the person decides when to try again (no automatic resend, CLAUDE.md offline and CLI rules).
- The core stays Qt-free; the change sits in the Qt CLI layer that already holds these checks.
- Depends on the swap fix (`fix/real-validation-gapless-swap`, 4f544f6e9a), which adds `missingProgramStartsNothing`. This feature starts from 9afc6dc16a and takes that branch in before implement.
- The lead binds MG-5149 in the ledger; this build agent does not write the ledger.
