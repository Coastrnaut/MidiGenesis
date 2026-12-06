# Feature Specification: Unique workspace event ids for repeated runs with a pinned seed and clock

**Feature Branch**: `feat/mg-740-886-replay-cli-fixes` (group branch, slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-883 (engineering amendment followups1206; no research id). Product bug: two studio runs on the same
project with the same `--seed` and `--clock` mint identical workspace identifiers, so the store refuses the second run
with `ws.store.constraint` (exit 3). Reproduced 2026-12-06: `studio branch create --name b1|b2 --project P --seed 7
--clock 2026-01-01T00:00:00Z` twice gives `UNIQUE constraint failed: branches.id` on the second run; `studio song
create` repeated on one project fails the same way. This breaks `studio song create --resume` (MG-696) whenever a
caller pins both values. Dependencies MG-696, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Which runs does the new rule apply to? → A: Only runs on a persistent project (`--project`) that give both
  `--seed` and `--clock`; every other run mints identifiers exactly as before (autonomous default, lead rule: the
  conservative scope that changes no unpinned behaviour).
- Q: What makes a later pinned run different from the first? → A: The pinned run ordinal: the number of the project's
  stored events whose creation time equals the pinned clock to the millisecond; it is folded into the seed of the
  identifier stream only when it is not zero.
- Q: Must identifiers stay unique against a run at another clock? → A: Yes, by their timestamp part: identifiers
  carry the clock's milliseconds, so runs at different clocks cannot mint equal identifiers.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Repeat a pinned studio command on one project (Priority: P1)

An experimenter (or the operator wrapper, MG-729/MG-740) runs a studio write command on a project with a pinned
`--seed` and `--clock` so that results are reproducible, and later runs another (or the same) pinned command on the
same project.

**Why this priority**: reproducible experiments pin both values; today the second write on a project always fails.

**Independent Test**: `cli.r6_studio_pinned_rerun`.

**Acceptance Scenarios**:

1. **Given** a project and a pinned seed and clock, **When** pinned write commands run one after another on it (branch
   create with two names, song create with two briefs), **Then** every run exits 0 and no `ws.store.constraint` is
   reported.
2. **Given** two fresh copies of the same project and the same inputs, **When** the same pinned command runs once on
   each, **Then** both outputs are byte-identical, workspace identifiers included.
3. **Given** two copies of a project with a different number of earlier pinned writes at the pinned clock, **When**
   the same pinned song create runs on each, **Then** the outputs differ only in minted workspace identifiers (and
   values that contain them); content hashes and the musical result are identical.

---

### User Story 2 - Resume an interrupted song flow with pinned values (Priority: P1)

**Why this priority**: `song create --resume` is the MG-696 recovery path; with pinned values it cannot run at all.

**Independent Test**: `cli.r6_song_create_resume_pinned`.

**Acceptance Scenarios**:

1. **Given** a song flow stopped after `--until plan` with a pinned seed and clock, **When** it is resumed with
   `--resume` and the same seed and clock to `--until generate`, **Then** it exits 0 and the draft's content hash
   equals that of a straight pinned run to generate on a fresh copy.

---

### User Story 3 - First runs keep their recorded results (Priority: P2)

**Why this priority**: historical goldens and the MG-740 replay compare first runs on fresh projects byte for byte.

**Independent Test**: `core.ws_event_ids_per_run` and the existing studio goldens.

**Acceptance Scenarios**:

1. **Given** a project on which no pinned run at that clock has written anything, **When** a pinned command runs,
   **Then** it mints exactly the identifiers it minted before this change (existing goldens unchanged).
2. **Given** the identifier derivation, **When** it is given the number of earlier records stamped at the pinned
   clock, **Then** zero yields the unchanged sequence and every other count yields a different, deterministic
   sequence.

### Edge Cases

- A run without `--seed` keeps minting random identifiers (unchanged).
- A run with `--seed` but without `--clock` uses the wall clock and is unchanged.
- An in-memory song (`--input FILE`) is unchanged: there is no earlier state to collide with.
- A read-only command (info, analyze) mints nothing persistent and is unaffected.
- A dry run reads the project but writes nothing; its identifiers follow the same rule.
- The same brief twice on one project is refused by design (`studio.song.exists`, exit 7; MG-696 says to add
  `--resume`); that refusal is not a collision and is unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A pinned (seed and clock) write run on a persistent project MUST mint identifiers that do not collide
  with any identifier minted by an earlier pinned run on that project at the same clock.
- **FR-002**: Identifier minting MUST stay deterministic: it depends only on the seed, the clock and the project's
  stored state (the number of earlier events stamped at the pinned clock), never on wall time or process randomness.
- **FR-003**: When no earlier event of the project is stamped at the pinned clock, the identifiers MUST be exactly
  those minted before this change (existing goldens byte-identical).
- **FR-004**: The derivation of the per-run identifier stream from the seed and that count MUST live in the Qt-free
  core and be covered by `core.ws_event_ids_per_run`.
- **FR-005**: Outputs of a repeated pinned run MUST differ from the first only in minted identifiers and fields that
  carry them; content hashes, scores and plans are identical.
- **FR-006**: `studio song create --resume` with a pinned seed and clock MUST succeed after an interrupted run and end
  with the same draft content hash as a straight pinned run.
- **FR-008**: When the project's stored events cannot be read to compute the pinned run ordinal, the run MUST fail
  with the store's error code before anything is written (no silent fallback to the unsalted stream).
- **FR-007**: The change is documented in docs/cli/README.md (determinism of `--seed`/`--clock` on a project) with a
  change note.

### Key Entities

- **Pinned run ordinal**: the number of events already stored in the project whose creation time equals the pinned
  clock; 0 for a first pinned run at that clock.
- **Identifier stream**: the deterministic sequence of random bits used to mint identifiers, derived from the seed and
  the pinned run ordinal.

## Success Criteria *(mandatory)*

- **SC-001**: 0 `ws.store.constraint` failures across 2 pinned branch creates and 2 pinned song creates (two briefs) on
  one project, and across a pinned `--until plan` then `--resume --until generate` flow.
- **SC-002**: 100% byte identity between two fresh projects given the same pinned inputs.
- **SC-003**: 0 changed bytes in existing studio goldens.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.ws_event_ids_per_run|cli\.r6_studio_pinned_rerun|cli\.r6_song_create_resume_pinned)$"`
  reports 3 tests, all passing.

## Assumptions

- "Event ids" in the MG-883 entry means every identifier minted in the run (event, revision, branch, session and
  others share one generator); all of them must be unique, so all of them may differ in a repeated run.
- Every committed write appends at least one event stamped with the run's clock, so the pinned run ordinal grows with
  each pinned write at that clock; `cli.r6_studio_pinned_rerun` (branch create, song create) and
  `cli.r6_song_create_resume_pinned` (a stopped flow resumed) check this assumption for the commands they run. A run at another clock mints identifiers with another timestamp and cannot collide.
- Offline only; no provider is contacted. Product change in the Qt-free core (derivation) and the studio host (use).
