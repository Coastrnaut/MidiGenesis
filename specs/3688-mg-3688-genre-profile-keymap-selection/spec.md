# Feature Specification: Weight profile and kit keymap chosen by song genre (MG-3688)

**Feature Branch**: `feat/mg-3683-3688`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Owner decision 221 and the ledger acceptance for MG-3688: "accept.py and the factory judge select the weight
profile and kit keymap from the song genre (funk, industrial) with versions named in every verdict; a song whose genre
has no keymap is refused, never scored with another genre keymap; C++/oracle parity on planted funk and industrial
cases". Predecessors: MG-3683 (profile versions), MG-3685 (pinned industrial keymap), MG-3678 (factory keymap).

## Background

Today the person running acceptance or the factory post names the weight profile (in the contract) and the kit keymap
(`--keymap FILE` or `--keymap-profile industrial`) by hand. Nothing stops a funk song from being checked with the
industrial kit, or an industrial song from being scored with funk weights, and verdicts do not say which versions were
used. Only one kit keymap is pinned: industrial (kit full5, the album-1 render kit). Funk has none.

## Clarifications

### Session 2026-12-18

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Where does the genre-to-profile-and-keymap table live? → A: one pinned resource read by both the product and the
  acceptance script (the same file, checked against the resource manifest), so the two can never disagree.
- Q: Which weight profile does industrial select? → A: `industrial` (v1). The calibrated v2 (MG-3683) is provisional until
  research signs its freeze; switching is a new table version, never an in-place change.
- Q: What happens when the genre is funk, which has no pinned keymap? → A: genre selection refuses the song ("genre funk
  has no pinned kit keymap") instead of running without one or borrowing another genre's map. A person can still run the
  old explicit path (`--keymap FILE`) without genre selection.
- Q: What if the caller gives genre selection and an explicit keymap or keymap profile? → A: refused as a usage error;
  one source of truth per run.
- Q: What if the contract's weights differ from the genre's? → A: an error verdict naming both; the genre never silently
  overrides the contract.
- Q: How is C++/oracle parity shown? → A: both sides produce the selection record for funk and industrial, and both
  must equal one committed expected file field by field.
- Q: Does genre selection also apply to acceptance batches (`--batch`)? → A: yes, with the same rules: the batch's
  dialect and weights must equal the genre's, and the batch result carries the selection block once.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accept an industrial song by genre (Priority: P1)

A reviewer runs acceptance with `--genre industrial`. The run uses the industrial weights and the pinned full5 kit
keymap, and the verdict names the genre, the weight profile and version, and the keymap id and sha256.

**Independent Test**: on a planted industrial contract, `--genre industrial` gives the same verdict as
`--keymap-profile industrial` plus the selection block.

**Acceptance Scenarios**:

1. **Given** an industrial contract with weights `industrial`, **When** accepted with `--genre industrial`, **Then** the
   verdict carries selection {genre industrial, weights industrial, weights_version industrial-v1, keymap
   kit.keymap.industrial-full5, keymap_sha256}.
2. **Given** a contract whose weights are `funk`, **When** accepted with `--genre industrial`, **Then** the verdict is an
   error naming both profiles.

### User Story 2 - Refuse a genre without a keymap (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a funk contract, **When** accepted with `--genre funk`, **Then** the verdict is an error "genre funk has no
   pinned kit keymap" and nothing is scored.
2. **Given** `--genre industrial` and `--keymap FILE`, **When** run, **Then** it is a usage error.
3. **Given** an unknown genre, **When** run, **Then** it is a usage error listing the known genres.

### User Story 3 - The factory post selects by genre (Priority: P1)

The factory post with genre selection takes the keymap of its dialect's genre and records the selection in the attempt
record; funk is refused the same way.

**Independent Test**: posting a planted industrial reply with genre selection records the selection and the full5
keymap sha256; a funk reply is refused with factory.genre_no_keymap.

### User Story 4 - Parity (Priority: P2)

The product and the acceptance script produce the same selection record for funk and industrial, equal to one committed
expected file.

### Edge Cases

- The table names a keymap id the build does not carry: selection fails with a named error, never a fallback.
- The table file differs from its manifest sha256: the acceptance script refuses it (stale table); the build refuses it.
- The dialect of a factory post and the genre disagree: not possible (the genre is the dialect's name); a contract whose
  dialect differs from the genre is an error verdict.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One pinned genre table MUST map each genre (funk, industrial) to its dialect, weight profile, weight
  profile version, judge profile, and kit keymap id or none, and carry its own version.
- **FR-002**: The acceptance script MUST take `--genre G`: the contract's weights and dialect must equal the genre's
  (else an error verdict naming both); the keymap is the genre's pinned keymap.
- **FR-003**: A genre with no pinned keymap MUST be refused under genre selection (error verdict in acceptance;
  `factory.genre_no_keymap` in the factory post), never scored with another genre's keymap or without one.
- **FR-004**: Genre selection together with `--keymap` or `--keymap-profile` MUST be a usage error.
- **FR-005**: Every verdict and factory attempt record made with genre selection MUST carry selection {genre,
  table_version, weights, weights_version, judge_profile, keymap, keymap_sha256}.
- **FR-006**: The factory post MUST take genre selection (`--genre-keymap`): the keymap comes from the table for the
  post's dialect; with `--keymap` it is a usage error.
- **FR-007**: The product and the acceptance script MUST produce identical selection records for funk and industrial,
  equal to one committed expected file.
- **FR-002a**: Acceptance batches (`--batch`) MUST follow FR-002..FR-005 with the selection block on the batch result.
- **FR-008**: Without genre selection every existing path (explicit weights, `--keymap`, `--keymap-profile`) MUST be
  unchanged.

### Key Entities

- **Genre table** (`mg.genre_selection/1`): version, genres {name: {dialect, weights, weights_version, judge_profile,
  keymap}}.
- **Selection record**: the fields of FR-005.

## Success Criteria *(mandatory)*

- **SC-001**: On planted industrial and funk cases, the product and the script give the same selection record (100% of
  fields equal).
- **SC-002**: 0 runs under genre selection use a keymap of another genre or none (funk is always refused).
- **SC-003**: Every verdict or record made with genre selection names the profile version and keymap sha256.
- **SC-004**: Existing acceptance and factory tests pass unchanged.

## Assumptions

- Genre equals dialect name for the two genres in scope.
- The industrial weights stay v1 until research signs the v2 freeze (a new table version then).
