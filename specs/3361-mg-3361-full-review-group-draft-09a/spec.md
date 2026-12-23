# Feature Specification: Each take of a song says whether it is a fresh draw, a selection, a replay or a re-render (MG-3361)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3361, full-review group DRAFT-09a (owner decision 297, group R7-G099): "Take lineage kind:
replay, re-render, fresh draw, selection" (CX005-0009, CX007-0193, CX007-0227, CX015-0388, CX015-0358, CX015-0551,
CX008-0038; drafts-002.md).

## Background: what exists on main

- `studio song create` runs one flow per brief on a draft branch. Its generate step compiles the reviewed plan at a
  seed into the song, once: a later call of the same flow does not generate again. With `--attempts N` it makes N plan
  attempts at N seeds and keeps the best (MG-1406).
- There is no list of takes, so a person cannot tell whether two songs from one brief came from one plan at one seed
  (a replay), one plan at another seed (a re-render), a new plan (a fresh draw), or a best-of-N pick (a selection);
  and there is no way to render the stored plan again at another seed without asking for a new plan.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recorded default (reversible lead-level choice, spec ahead).

- Q: What identifies "the same build"? → A: the product version and the sha256 of the running executable, as the
  studio already records for replays (MG-1140).
- Q: Is a replay compared with the newest take or with any earlier take? → A: with any earlier take: a take with the
  same plan hash, seed and build as an earlier take is `replay` with `replay_of` naming the newest such take;
  otherwise it is `re_render` against the newest take.
- Q: Does a regenerate keep an earlier approval? → A: no; approval names the take it approved (`approved_take`), and a
  new take is not approved until `--approve` again.
- Q: Does a regenerate write the output files? → A: yes, with the same `--out`, `--out-dir` and `--plan-out` rules as
  generate.
- Q: How does a flow made before this feature start its takes? → A: the first regenerate first records take 1 from
  the stored revision (`fresh_draw`, its seed `null` when the record has none, `note` "recorded before takes"),
  then adds take 2.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX005-0009, CX015-0388 | Same plan, seed and build: identical MIDI, labelled replay. | US1 |
| AC-2 | CX007-0193, CX008-0038 | Another seed: labelled re-render with the seed change. | US1 |
| AC-3 | CX007-0227, CX015-0358 | One prompt under two trial labels: two fresh draws. | split (see Assumptions) |
| AC-4 | CX015-0551 (11.7.69 case 09) | Captured plan replayed, then re-rendered: plan hash kept, re-render, 0 sends. | US2 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every take carries its lineage kind (Priority: P1)

**Independent Test**: one offline flow to generate at seed 1 (take 1: `fresh_draw`); `--resume --regenerate --seed 1`
(take 2: `replay`, MIDI byte-identical to take 1); `--resume --regenerate --seed 2` (take 3: `re_render`, seed
change 1 to 2, the same plan hash). A run with `--attempts 3` gives take 1 `selection` with the kept seed.
`studio song status --brief B` lists the takes in order; `--lineage re_render` lists only take 3. Planted faults: a
replay labelled `fresh_draw` and a seed change labelled `replay` each fail the test.

**Acceptance Scenarios**:

1. **Given** the first generate of a flow without attempts, **When** it ends, **Then** take 1 is `fresh_draw` with
   the plan hash, seed, build and MIDI hash.
2. **Given** the first generate with `--attempts N` (N > 1), **When** it ends, **Then** take 1 is `selection` with the
   kept seed and the number of attempts.
3. **Given** a regenerate at the same seed on the same build, **When** it ends, **Then** the take is `replay` and its
   MIDI hash equals the earlier take's.
4. **Given** a regenerate at another seed, **When** it ends, **Then** the take is `re_render` with `seed_from` and
   `seed_to`.

---

### User Story 2 - A captured plan is rendered again without a send (Priority: P1)

**Independent Test**: a flow whose plan came from a local-model mock (one call); then `--regenerate --seed 1` and
`--regenerate --seed 2`. Both takes keep plan hash P; the mock counts no further call (0 sends after the first);
takes are `replay` and `re_render`. Planted faults: a seed-2 take labelled `fresh_draw`, or any call counted, fails.

**Acceptance Scenarios**:

1. **Given** a flow at generate, **When** it is regenerated, **Then** no provider is contacted (calls 0 for that run)
   and the stored reviewed plan is used as it is.

### Edge Cases

- `--regenerate` before the flow reached generate: refused (`studio.usage.regenerate`, exit 2), nothing saved.
- `--regenerate` with `--attempts`, `--provider` or `--accept-plan-value`, or without `--resume`: refused with
  `studio.usage.regenerate` (exit 2), nothing saved.
- A regenerate at the same seed on another build: `re_render` with `build_from` and `build_to` (not `replay`).
- A regenerate is a new revision on the draft branch; earlier takes' revisions stay.
- Approve applies to the newest take and records `approved_take`; approving does not add a take; a regenerate clears
  the approval (Clarifications Q3).
- A flow record without `takes` (made before this feature): status shows `takes_note` "recorded before takes"; the
  first regenerate records take 1 from the stored revision, then take 2 (Clarifications Q5).

- A head edited by hand since the newest take, or a replay whose notes differ from the saved take: MG-3372 refuses
  the regenerate unless the person accepts the new notes (drift); this feature does not overwrite them silently.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each generate MUST append a take to the flow record: `n`, `lineage`, `plan_sha256`, `seed`, `build`
  {version, executable sha256}, `midi_sha256`, `revision`, and for `selection` the attempt count.
- **FR-002**: `lineage` MUST be `selection` for a best-of-N first take, `fresh_draw` for any other first take,
  `replay` (with `replay_of`) for a regenerate with the same plan hash, seed and build as an earlier take, and
  `re_render` otherwise, with `seed_from`/`seed_to` against the newest take and, when the build changed,
  `build_from`/`build_to`.
- **FR-003**: `studio song create --resume --regenerate [--seed N]` MUST compile the stored reviewed plan again at
  seed N (default: the newest take's seed) and commit it on the draft branch, contacting no provider (the run's
  `calls` is 0).
- **FR-004**: `studio song status` MUST show `takes` in order and accept `--lineage KIND` (fresh_draw, selection,
  replay or re_render) to show only that kind; another value is refused with `studio.usage.lineage` (exit 2).
- **FR-005**: Without `--regenerate`, the output and the exported MIDI of every existing flow MUST stay as today
  apart from the added `takes`.
- **FR-006**: The output schemas of `studio song create` and `studio song status` change; the command catalog golden
  is regenerated in the same change.

### Key Entities

- **Take**: n, lineage, plan hash, seed, build, MIDI hash, revision, seed/build change.

## Success Criteria *(mandatory)*

- **SC-001**: The US1 fixture gives takes `fresh_draw`, `replay` (identical MIDI) and `re_render` (seed 1 to 2); both
  planted faults fail.
- **SC-002**: The US2 fixture gives 0 sends after the plan call and plan hash P on both takes.
- **SC-003**: Existing studio song tests pass; MIDI bytes of existing flows are unchanged.
- **SC-004**: A regenerate at the same seed after a build change is `re_render` with the build change.

## Assumptions

- AC-3 (trial labels) is split off as a proposed new id: one brief maps to one flow and one draft branch today, so
  two trials of an identical prompt need a trial label on the flow (a new option and branch naming) first.
- Drift between a replay and its saved version is MG-3372 (DRAFT-09b) and out of scope.
- The studio window's view of takes is a later split (studio window slot).
