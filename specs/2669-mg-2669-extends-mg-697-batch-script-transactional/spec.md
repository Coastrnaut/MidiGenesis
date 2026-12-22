# Feature Specification: MG-2669 Replay on the pinned build (extends MG-697)

**Feature Branch**: `feat/r7-g095-studio-cli`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Rule-8 addition to the passed MG-697 (batch and script mode with transactional execution and transcript). Ledger AC-1 (residual after MG-697): "Failed batch leaves head and version count unchanged; successful batch commits once and replay compares per-line output on pinned build."

## Clarifications

### Session 2026-12-22

- Q: When does the build check run relative to the pin (seed/clock) and start-content checks? → A: Right after the transcript is read and parsed, before both (recommended: the build is the first thing a pinned replay depends on).
- Q: Is the whole build object compared, or only some fields? → A: The whole object, as MG-697 already compares it for `build_match` (recommended: one rule).
- Q: Does a matching build with the flag add anything to the result? → A: No; the result equals the unflagged one (recommended: byte identity is easier to prove).

## Scope of this feature

| Part of AC-1 | Status | Proof |
|---|---|---|
| A failed atomic batch leaves the head and the version count unchanged | Built by MG-697 | `core.r6_studio_script_atomic` (A2, A3), re-proved by the new test |
| A successful atomic batch commits exactly one version | Built by MG-697 | `core.r6_studio_script_atomic` (A1), re-proved by the new test |
| Replay compares per-line output (exit, result hash, content hash) | Built by MG-697 | `core.r6_studio_script_atomic` replay checks |
| Replay compares on the pinned build | **Built here** | `backlog.mg2669.ac01_pinned_build_replay` |

MG-697's replay on another build only warns ("recorded by another build") and can still report `identical`. A person who
needs the comparison to hold on the build that recorded the transcript has no way to insist on it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Insist on the recording build (Priority: P1)

A person replays a transcript to confirm a batch is reproducible and asks that the replay runs only on the build that
recorded it.

**Why this priority**: it is the missing part of AC-1.

**Independent Test**: record a transcript, alter its header's build identity, and replay with `--require-build`.

**Acceptance Scenarios**:

1. **Given** a transcript recorded by this build, **When** the person runs `studio replay --transcript T --require-build`
   with the recorded pins, **Then** the replay runs as before and reports `build_match: true`.
2. **Given** a transcript whose header build differs from the running build, **When** the person replays it with
   `--require-build`, **Then** it is refused with `studio.replay.build` (exit 7, refused) before any line runs: no
   version on the target, no new draft branch, no line executed.
3. **Given** the same altered transcript, **When** the person replays it without the flag, **Then** the result is the
   MG-697 one (a warning, `build_match: false`).

---

### User Story 2 - The transaction rule stays proved (Priority: P1)

**Why this priority**: AC-1 names it; the new test proves it again beside the build pin.

**Independent Test**: one passing and one failing atomic script on a fresh project.

**Acceptance Scenarios**:

1. **Given** a passing atomic script, **When** it runs, **Then** the target gains exactly one version and its head moves.
2. **Given** a script whose third line fails, **When** it runs atomically, **Then** the target head and version count are
   unchanged.

### Edge Cases

- A header with no build object counts as a different build (refused with the flag).
- The build check runs right after the transcript is read and parsed, before the seed/clock and start-content checks;
  a transcript that does not parse still gives its parse error first.
- `--require-build` with `--dry-run` refuses the same way (the check needs no project write).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio replay` MUST accept an optional boolean `--require-build` (request parameter `require_build`).
- **FR-002**: With it, when the transcript header's `build` differs from the running build identity (or is absent),
  replay MUST refuse with `studio.replay.build`, exit 7, message naming both builds' compiler fields, and run no line.
- **FR-003**: With it and a matching build, the output MUST equal the output without it.
- **FR-004**: Without it, the output MUST be byte-identical to MG-697 (the existing replay checks pass unchanged).
- **FR-005**: The refusal MUST leave the project unchanged: version count and head of every branch, no draft created.
- **FR-006**: The studio catalog (params, example) and docs/cli/README.md MUST list the flag and the code; the code
  MUST map to the refused exit class.

### Key Entities

- **Build identity**: the `build` object of the transcript header, compared whole with the running build's.

## Success Criteria *(mandatory)*

- **SC-001**: An altered-build transcript replayed with the flag is refused in 100% of runs with zero lines executed.
- **SC-002**: A same-build replay with and without the flag gives identical results.
- **SC-003**: Every existing script and replay check passes unchanged.

## Assumptions

- "Pinned build" means the build identity MG-697 already writes into the transcript header.
- Exit 7 (refused) matches `studio.replay.start`, the other "nothing was replayed" refusal.
- Planted fault for the new test: the flag ignored (MG-697 behaviour), which leaves the altered replay accepted.
