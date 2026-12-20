# Feature Specification: Best-of-N plan attempts in `studio song create` (MG-1406)

**Feature Branch**: `feat/g010-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-1406 (CAP-0110, musician: persist). AC-1: When a one-shot plan request asks for several attempts, the studio keeps the attempt with the best composite score, breaks ties by the lowest seed, and lists every failed attempt with its reason. Test `cli.studio_song.best_of_n_plan` [fail: the last attempt is kept, or failed attempts are dropped from the report].

## Starting point (2026-12-19)

`studio song create` (MG-696) makes one song from the reviewed plan at one seed. `studio auto --arm best-of-n` (another command) ranks seeds by its loop order, not by the composite score, and does not list failures by reason. A musician who asks the one-shot song flow for several attempts has no way to get the best one kept and the rest reported.

## Clarifications

### Session 2026-12-19

Autonomous run: each question was answered with the recommended option and recorded as a reversible lead decision.

- Q: Which composite profile scores the attempts when the song names no preset? → A: The profile `studio analyze --composite` would choose (the song's preset, else the announced default); the result's `attempts.profile` names it and `attempts.profile_note` carries the announcement when the default was used.
- Q: When are two scores "equal" for the tie rule? → A: When the reported scores are exactly equal (the scoring is deterministic); no tolerance band, so a strictly higher score always wins and only exact ties go to the lowest seed.
- Q: Does coverage (the share of the profile that could be scored) take part in the choice? → A: No; the choice uses the score only, and an attempt with coverage 0 counts as failed ("no scorable metric").

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep the best of several attempts (Priority: P1)

A musician runs `studio song create --brief brief.json --attempts 4 --until generate`. The studio makes the song from the reviewed plan four times, at the seeds seed, seed+1, seed+2 and seed+3, scores each with the composite score (the one `studio analyze --composite` reports), keeps the attempt with the highest score and saves only that one on the draft. The result lists every attempt: its seed, its outcome (kept, scored or failed), its score and coverage, and for a failed attempt the reason.

**Independent Test**: Run the command in process on an in-memory song; recompute every attempt's composite independently; check that the kept seed has the highest score (lowest seed on a tie), that the draft head is the kept attempt's song, and that every attempt appears in the report.

**Acceptance Scenarios**:

1. **Given** a brief and `--attempts 4`, **When** the flow reaches generate, **Then** `attempts.list` has 4 entries for seeds seed..seed+3 in order, exactly one is `kept`, and its score is the highest of the scored attempts.
2. **Given** two attempts with the same highest score, **When** the best is chosen, **Then** the one with the lower seed is kept.
3. **Given** an attempt that cannot be made or scored, **When** the result is read, **Then** that attempt is listed as `failed` with a non-empty reason, and the best of the others is kept.
4. **Given** every attempt fails, **When** the command runs, **Then** it exits with `studio.song.attempts_failed`, nothing is saved on the draft, and the error result lists every attempt with its reason.

### User Story 2 - The choice is kept with the song (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a finished best-of-N run, **When** `song status` is read or the flow is resumed (`--resume --until approve --approve`), **Then** the same attempt list and kept seed are reported from the flow record, and nothing is made again.

### Edge Cases

- `--attempts 1` or no `--attempts`: unchanged behaviour, no `attempts` block.
- `--attempts` outside 1..8 exits 2 (`studio.usage.attempts`) before anything is saved.
- `--attempts` with `--until` before generate exits 2 (`studio.usage.attempts`); the attempts are made at generate.
- The composite profile is chosen as `studio analyze --composite` chooses it for the song (the song's preset, else the announced default); a profile that cannot be used as a target (an ungated range profile) is never chosen, so the attempts are scored only by an allowed profile.
- `--out` and `--plan-out` (and MG-1715's `--out-dir`) write the kept attempt.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio song create` MUST accept `--attempts N` with N from 1 to 8; another value, or N above 1 with `--until` before generate, exits 2 with `studio.usage.attempts` before anything is saved.
- **FR-002**: With N above 1, the studio MUST make the song from the reviewed plan at the seeds seed..seed+N-1 and score each with the composite score of the song's profile.
- **FR-003**: The kept attempt MUST be the one with the highest composite score; on exactly equal scores the lowest seed wins. Only the kept attempt is saved on the draft.
- **FR-004**: An attempt that cannot be made (the plan does not compile at that seed), has no notes, or cannot be scored (no scorable metric) MUST be listed as `failed` with its reason and MUST NOT be kept.
- **FR-005**: The result MUST carry `attempts`: `requested`, `kept_seed`, `profile` (and `profile_note` when the default profile was announced), and `list` (one entry per attempt in seed order: `seed`, `outcome` kept | scored | failed, `score` and `coverage` when scored, `reason` when failed).
- **FR-006**: When every attempt fails, the command MUST exit with `studio.song.attempts_failed`, save nothing on the draft, and list every attempt in the error result.
- **FR-007**: The attempt list MUST be stored in the flow record and reported again by later calls of the same flow (resume, status) without making the attempts again.
- **FR-008**: The option schema and the CLI reference MUST describe `--attempts` and the `attempts` block.

### Key Entities

- **Attempt**: seed, outcome, score, coverage, reason.
- **Attempts block**: requested count, kept seed, profile, attempt list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of best-of-N runs the kept attempt's score is the maximum of the scored attempts, and on ties its seed is the lowest.
- **SC-002**: Every requested attempt appears in the report (N entries for N attempts), failed ones with a reason.
- **SC-003**: The draft holds exactly the kept attempt's song (its content equals that attempt made alone at its seed).

## Assumptions

- "Attempt" means one realisation of the reviewed plan at one seed. The plan request itself is still made once, so no provider is asked more than once and the no-resend rules are unchanged.
- The composite score is an explained estimate, not a quality judgement; the result says which profile scored the attempts.
