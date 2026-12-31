# Feature Specification: Shipped examples and guides are true

**Feature Branch**: `feat/mg-4837-4839-true-texts`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4837 with ruling 286; section 3 of research's sweep Y (which sentences are wrong, and the right words)

## Background (found at 5403759da5 by compiling every example of the public pages with build c3c9a59fe9)

- `docs/mgl/grammar.md`, header example: the song is in F# Dorian, but its last section has no harmony. The program then plays a chord nobody wrote.
- The same page, harmony example: the piano's REGISTER is too narrow for both cadences. Compile says "declared but not realised" for each; the page doesn't.
- The page holds two copies of the language. The older one says that VOICING "is recorded" and does nothing. VOICING has changed chords since MG-1518.
- The grammar files say that GENRE "changes no note". It fills a missing engine and a missing instrument.
- The grammar files and an error hint promise repeats up to x999999. More than 64 is refused.
- `mgl validate --lint` doesn't mention a cadence that isn't realised. Only `mgl compile` does.
- The reference that AI models and MCP clients read has two examples with the same faults: `roman_harmony` (cadence) and `meter_and_tempo` (the last chord never sounds).

**Words used.** *Realised*: at the cadence, every track that has a note there reaches the target the cadence names. *Example*: a complete plan in a fenced block of
README.md or of a page under `docs/`, except the research notes in `docs/lab/`.

## Clarifications

### Session 2026-12-25

No person was asked: this was an unattended run. Each answer is the recommended default and can be changed.

- Q: Is an unrealised cadence an error in the lint? → A: No, a warning. The song is playable, and the exit code stays.
- Q: Does every lint name it? → A: Only the one that already compiles the plan (`mgl validate --lint` and the MCP tool `mgl.lint`). The quick check of the text alone stays as it is.
- Q: What if a cadence is realised with one seed and not with another? → A: The lint uses seed 1 and says so in the finding.
- Q: Does the reference for AI models change here? → A: No. The corrected text is a new version in MG-4867, used after the owner's yes.
- Q: Is the older copy of the language in grammar.md removed? → A: No. Its false sentences are corrected. Removing it is a decision of its own.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An example does what it shows (Priority: P1)

A person copies an example and hears what the page describes.

**Why this priority**: examples are what people copy first.

**Independent Test**: compile every example of the public pages.

**Acceptance Scenarios**:

1. **Given** any example with a CADENCE, **When** it is compiled, **Then** no message says that the cadence isn't realised.
2. **Given** any example with a HARMONY, **Then** at least one section is long enough for its last bar, and no section is left without chords.

### User Story 2 - Lint names a cadence that isn't realised (Priority: P1)

**Why this priority**: a person who checks a plan before building it gets no hint today.

**Independent Test**: check a plan whose pad has a register too narrow for the cadence.

**Acceptance Scenarios**:

1. **Given** such a plan, **When** it is checked with `--lint`, **Then** one warning `lint.harmony.cadence_not_realised` names the cadence, its bar, the reason and a hint. The exit
   code stays 0.
2. **Given** the same plan with a wider register, **Then** the warning is gone.

### User Story 3 - The sentences are right (Priority: P2)

**Why this priority**: a false "does nothing" keeps people from using VOICING and GENRE.

**Independent Test**: read the sentences on VOICING, GENRE and repeats.

**Acceptance Scenarios**:

1. **Given** the grammar page, **Then** both copies describe VOICING the same way and give the repeat limit x1 to x64.
2. **Given** the grammar files, **Then** they say what GENRE fills and give the same limit.
3. **Given** a plan with `x0`, **When** it is read, **Then** the hint says x1 to x64.

### Edge Cases

- A harmony whose cadence bar no section reaches is already named by `lint.directive.no_effect`. It isn't named twice.
- A plan too large for the lint's compile gets no cadence finding, as it gets no engine finding today.
- More cadences than the lint's limit for findings: the limit counts them like all others.
- `x65` is still read and then refused by the check that follows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every example MUST compile without a message that a cadence isn't realised.
- **FR-002**: In every example with chords, each harmony's last bar MUST sound in at least one section, and every section MUST have a harmony.
- **FR-003**: `mgl validate --lint` and MCP `mgl.lint` MUST give one warning for each cadence that isn't realised, with the cadence, its bar, the reason and a hint. Other
  uses of the lint MUST stay unchanged.
- **FR-004**: The pages and grammar files MUST say what VOICING and GENRE change, and the real repeat limit. The error hint MUST give the same limit.
- **FR-005**: The new finding MUST be in the program's list of messages.
- **FR-006**: No song MAY change: compile's own message and every note stay as they are.
- **FR-007**: The reference for AI models MUST keep its bytes, and a test MUST name exactly its two untrue examples. Their corrected text is MG-4867's: a new version that
  stays unused until the owner says yes.

### Acceptance points and planted faults

Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.

| Point | Requirement | Test | Planted fault |
|---|---|---|---|
| AC-1 | FR-001 | `mgl.mg4837_true_guides.guides` | the narrow register is back |
| AC-2 | FR-002 | `mgl.mg4837_true_guides.guides` | the last section loses its harmony |
| AC-3 | FR-003 | `mgl.mg4837_true_guides.lint` | the lint stays silent; every lint compiles |
| AC-4 | FR-004 | `mgl.mg4837_true_guides.texts` | the old limit; the old GENRE sentence |
| AC-5 | FR-005 | the checks of the message list | the finding isn't in the list |
| AC-6 | FR-007 | `mgl.mg4837_true_guides.guides`, `mgl.served_guide_examples_lint_clean` | a changed byte in the old reference |

## Success Criteria *(mandatory)*

- **SC-001**: Of all examples in the public pages, none has an unrealised cadence, a last chord that never sounds or a section without chords.
- **SC-002**: A plan with one unrealised cadence gives exactly one warning in the lint; the repaired plan gives none.
- **SC-003**: No page or grammar file says that VOICING or GENRE changes nothing or that more than 64 repeats are possible.

## Assumptions

- **Depends on MG-4694 and MG-4714** (branch `feat/mg-4694-every-chord-played`): two chords in one bar. Until those engines are repaired, the bar `F G` of the harmony example
  plays only its first chord on some engines. This feature doesn't promise it.
- **Depends on MG-4569**: `examples/morning_canon.mgl` stays untouched. Its HARMONY has 8 bars for sections of 4, so its second half never sounds. The test doesn't read it.
- The correction of the texts for AI models is shared with MG-4839 and MG-4867, so that the owner is asked once.
- The generated files (grammar files, list of messages, quality report) are written by the built program, in a separate last commit.
