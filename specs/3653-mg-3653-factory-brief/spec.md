# Feature Specification: Song factory brief builder and brief pool (MG-3653)

**Feature Branch**: `feat/mg-3653-factory-core`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 195 (2026-12-17): "make create fully implement the song factory", factory item 1. It extends MG-3589 Create and the MG-3602 brief. A typed request becomes a full factory brief; a seeded pool of briefs is written and checked.

## Background

The 400 songs of 2026-12-13 to 12-16 came from an external harness. A generator wrote one row per song with these fields: number, title, tempo, metre, feel, scale, groove family, front lanes, riff grid, hook, form with density, surprise and ending. A separate checker looked at:

- the field count;
- the ranges;
- the metre against the grid length;
- the hook notes against the scale;
- duplicate titles;
- near-duplicate pockets.

The product now does this itself, with no harness and no copied content. Later factory features build on it: the prompt sheet (MG-3654), the per-song record (MG-3659) and the batch runner (MG-3656).

## Clarifications

### Session 2026-12-17

The answers below are reversible lead decisions, taken during an autonomous run.

- Q: What range does a seed have, and how does a pool brief get its own seed? → A: A seed is an unsigned 64-bit decimal number. Pool brief n uses seed = mix(pool seed, n), with the generator's documented mixing step, and records it in its `seed` field, so `factory brief --seed <that>` rebuilds the same content.
- Q: Where does the output of `factory brief` go without `--out`, and does `factory pool` need `--out`? → A: `factory brief` prints the canonical JSON and a newline to standard output. `factory pool` requires `--out` (usage error, exit 2, without it).
- Q: Which lanes may be front lanes or the hook's lead lane? → A: A front lane is any lane code of the profile's dialect, drums included. The hook's lead lane must be a pitched lane of the profile (a lane with a note range), never a drum lane.
- Q: Does a given (explicit) value count against pool uniqueness? → A: Explicit values exist only in `factory brief`; pools are fully derived. The checker applies the same rules to every brief, whatever its derived list says.
- Q: How are the octave and pitch of a hook note named? → A: In scientific pitch notation with C4 = MIDI 60 (for example A3 C#4). The note letter with its accidental must be one of the scale's spelled notes or the same pitch class.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A typed request becomes a full brief (Priority: P1)

A person, or a later factory step, asks for a brief for one song. The request names a profile and may give some fields (for example tempo 102 and scale A mixolydian) and a seed. The answer is one complete factory brief:

- Every field is filled.
- The fields the request gave are kept as given.
- The others are filled by a seeded rule and listed as derived.

**Why this priority**: every later factory step (prompt, call, record) starts from a full brief.

**Independent Test**: ask for a funk brief with tempo 102 and seed 7. Every field is present; tempo is 102 and is not in the derived list; every other field is in the derived list.

**Acceptance Scenarios**:

1. **Given** profile funk@1, tempo 102, scale "A mixolydian" and seed 7, **When** the brief is built, **Then**:
   - all thirteen content fields are present and non-empty;
   - tempo is 102 and the scale is A mixolydian;
   - the derived list names exactly the other fields.
2. **Given** metre 7/8 and no grid, **When** the brief is built, **Then** the derived riff grid has 14 steps per bar.
3. **Given** a scale and no hook, **When** the brief is built, **Then** every hook note is in that scale.
4. **Given** a given value outside its range (tempo 300, a mode the profile does not accept, an unknown lane), **When** the brief is built, **Then** it is refused, the field is named, and nothing is written.

---

### User Story 2 - A pool of briefs, and a check that refuses bad pools (Priority: P1)

A person writes a pool of N briefs from one seed and checks it before any song is made. The check refuses a pool with any of these problems:

- a missing or empty field;
- a value out of range;
- two briefs that are duplicates;
- a stored hash that does not match the brief.

**Why this priority**: the batch runner reads pools, and a bad pool would waste paid calls.

**Independent Test**: write a 50-brief pool, check it (passes), plant one fault of each kind into a copy, and check each copy (each refused with its code and the brief number).

**Acceptance Scenarios**:

1. **Given** count 50 and seed 2701, **When** the pool is written, **Then**:
   - it holds 50 briefs numbered 1..50;
   - the titles are different;
   - no two pockets are near-duplicates;
   - every brief carries its hash;
   - the check passes.
2. **Given** a pool with a brief whose title is removed, **When** it is checked, **Then** it is refused with `factory.pool_missing`, naming the brief and the field.
3. **Given** a pool with tempo 20 in one brief, **When** it is checked, **Then** it is refused with `factory.pool_range`.
4. **Given** a pool where brief 2 has brief 1's title or riff grid, **When** it is checked, **Then** it is refused with `factory.pool_duplicate`.
5. **Given** a pool where one brief's stored hash no longer matches the brief, **When** it is checked, **Then** it is refused with `factory.pool_hash`.
6. **Given** an output file that already exists, **When** a pool is written to it, **Then** the write is refused and the file is unchanged.

---

### User Story 3 - Same request and seed, same bytes (Priority: P2)

Running the same request (or the same pool command) with the same seed again gives byte-identical output, on every platform.

**Why this priority**: research arms and reruns must reproduce the same briefs.

**Independent Test**: build the same brief twice and the same pool twice, and compare the bytes.

**Acceptance Scenarios**:

1. **Given** the same request and seed, **When** the brief is built twice, **Then** the two outputs are byte-identical.
2. **Given** the same count, profile and seed, **When** the pool is written twice to two files, **Then** the files are byte-identical.
3. **Given** two different seeds, **When** pools are written, **Then** they differ.

### Edge Cases

- Metre 6/8 or 12/8: swing is always 50 (derived or given); a given swing other than 50 is refused.
- A request that gives both a riff grid and a metre whose step count does not match: the grid is refused.
- A hook note given outside the scale: refused.
- A given scale whose notes need a double sharp or double flat (for example Ab phrygian): refused (`factory.brief_range`, scale). A derived scale always picks a tonic that spells with single accidentals.
- Count 0 or above 1000: refused (usage, exit 2).
- Pool generation cannot find a unique title or a pocket that is not a near-duplicate within the bounded re-draws: it is refused with `factory.pool_exhausted` and nothing is written.
- A pool file over 16 MiB, unreadable, or not JSON: refused with exit 3 (I/O) or exit 4 (parse).
- A pool with the wrong schema, or a count that differs from the number of briefs: `factory.pool_schema`.
- An unknown profile: refused (`factory.profile`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A factory brief (`mg.factory.brief/1`) MUST hold:
  - profile (id@version), number (from 1) and seed;
  - title, tempo (felt beats per minute), metre, swing, scale (tonic and mode) and groove family;
  - front lanes, riff grid and hook (lead lane, notes with octave, lengths in sixteenth steps, top note);
  - form (density and named sections with bars), surprise and ending;
  - derived (the names of the fields filled by rule);
  - sha256.
- **FR-002**: The ranges, per profile:
  - Tempo: funk 76-130, industrial_metal 80-180.
  - Metre: one of 4/4, 3/4, 5/4, 6/8, 7/8, 12/8.
  - Swing: 50 or 54-62. It is 50 for 6/8 and 12/8.
  - Mode: one the profile accepts (the MG-3602 profile's mode list). The tonic is a note name A-G with an optional # or b.
  - Groove family: one of the profile's families.
  - Front lanes: 2-4 distinct lane codes of the profile's dialect.
  - Riff grid: 1 or 2 bars. Each bar has exactly num x 16 / den steps, written only with X x O o g h - and . (spaces between beats are allowed). Bars are separated by `|`.
  - Hook: a lead lane of the profile; 3-5 notes, each a scale note with octave 1-7 and a length of 1-16 steps; a top note in the scale.
  - Form: density sparse, medium or large; 3-12 sections, each with a name and 1-32 bars.
  - Title, surprise and ending: non-empty, at most 200 characters each.
- **FR-003**: `midigenesis factory brief --profile ID --seed S [field options] [--out FILE]` MUST build one brief:
  - Given fields are validated against FR-002 and kept as given.
  - Every other field is derived by the seeded rule and listed in `derived`.
  - The brief is printed as canonical JSON, or written atomically to FILE.
  - A field outside its range is refused with `factory.brief_range` naming the field (exit 5), and nothing is written.
- **FR-004**: Derivation MUST be deterministic and portable. It uses one documented seeded generator and no platform-dependent random distributions. Fields are filled in a fixed order (metre, swing, tempo, scale, family, front lanes, riff grid, hook, form, title, surprise, ending), so a derived field may depend on fields before it: the grid on the metre, the hook on the scale, swing on the metre.
- **FR-005**: The surprise and ending sentences, titles and family names MUST come from word lists and templates written for the product. Nothing is copied from the earlier harness's pools or prompts, and no artist, band or song names appear.
- **FR-006**: Each brief's sha256 MUST be the hash of its canonical JSON (keys sorted, no spaces) without the sha256 field.
- **FR-007**: `midigenesis factory pool --profile ID --count N --seed S --out POOL.json` MUST write `mg.factory.pool/1`:
  - It holds schema, profile, seed, count, the briefs numbered 1..N and the pool's sha256 (over the canonical pool without that field).
  - Titles are unique (case-insensitive), and no two pockets are near-duplicates (FR-009).
  - It uses at most 64 re-draws per brief. If they run out, it is refused with `factory.pool_exhausted`.
  - N runs from 1 to 1000.
  - An existing output file is never overwritten: refused with `factory.exists`, exit 5.
  - The write is atomic.
- **FR-008**: `midigenesis factory check-pool POOL.json` MUST report every problem as `brief <n>: <code>: <detail>` and exit 5 when there is any. Otherwise it prints `check-pool: <N> briefs, 0 problems` and exits 0. The codes:
  - `factory.pool_schema`;
  - `factory.pool_missing` (absent or empty field);
  - `factory.pool_range` (FR-002);
  - `factory.pool_duplicate` (FR-009);
  - `factory.pool_hash` (a stored brief or pool sha256 that does not match).
- **FR-009**: Near-duplicate pockets are refused both inside a pool (check) and at generation (re-draw). Two briefs are duplicates when any of these holds:
  - their titles are equal ignoring case;
  - their sha256 values are equal;
  - their riff grids, taken as the set of hit steps (X x O o) over the whole grid, have the same length, and one rotation of one is within one hit of the other, when the first has at least 3 hits.
- **FR-010**: Exit codes: 0 ok, 2 usage, 3 I/O, 4 parse, 5 validation. Input files are at most 16 MiB. Nothing calls a model, uses the network or runs Python.
- **FR-012**: The profile is named as `id@version` or as a bare `id`; a bare id means the profile's current version. An unknown profile is refused with `factory.profile` (exit 5). `factory brief --out FILE` refuses an existing FILE with `factory.exists`, like `pool`. A problem with the pool as a whole (its schema, count or pool hash) is reported as `brief 0`.
- **FR-013**: Every given field has a command-line form (contract `contracts/cli.md`):
  - `--hook "LANE:NOTE/STEPS,NOTE/STEPS,...^TOP"`;
  - `--form "DENSITY:NAME=BARS,NAME=BARS,..."`;
  - `--front L,L`;
  - `--scale "TONIC MODE"`;
  - `--grid "..."`;
  - one plain option for every other field.
- **FR-011**: The brief logic MUST live in the Qt-free core, so the studio, the batch runner and the command line share it.

- **FR-014** (lead, owner decision 200, parity): `midigenesis factory import POOL.tsv --profile ID --out POOL.json` reads a 13-column tab-separated pool and writes `mg.factory.pool/1`. The columns are number, title, tempo, metre, tuning, scale, family, front_lanes, riff_grid, hook, form, surprise and ending, under the header line of those names.
  - Each row becomes a brief with `origin: imported`, in file order and numbered 1..N.
  - Swing is read from the `SWING NN` in the tuning column (50 when there is none).
  - Front lanes are read from their two-digit numbers, which give the lane's position in the profile dialect's lane list (01 = the first lane). The profile list is used when it has that many lanes; the dialect's track order otherwise.
  - The hook and the form are kept as their text (`hook.text`, `form.text`). The density is taken from the first word of the form text, and the lead lane is left empty.
  - The family may be any non-empty text.
  - An imported brief follows FR-002 except for these rules:
    - its hook must contain at least one note with octave, and every note it names must be in the scale;
    - its family is free text;
    - its form needs only a density and a text.
  - Import refuses a wrong header or a row with the wrong number of columns (`factory.import`, naming the line) and writes nothing.
  - The input file is read only.
- **FR-015** (lead, owner decision 200, parity): a versioned guard list of artist, band and record names (`names@1`, product data) refuses any brief whose title, family, hook text, form text, surprise or ending names one, case-insensitive as a whole word or phrase:
  - `factory.brief_range` when building;
  - `factory.pool_names_artist` when checking.

  check-pool prints the guard list version in its summary line.

### Key Entities

- **Factory brief** (`mg.factory.brief/1`): the full musical brief of one song, with the fields of FR-001, its derived list and its hash.
- **Brief pool** (`mg.factory.pool/1`): N briefs from one profile and seed, with its hash.
- **Pool problem**: brief number, code and detail.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of briefs built from a request have every FR-001 field. Exactly the fields the request did not give are listed as derived.
- **SC-002**: The same request and seed give byte-identical briefs, and the same pool command gives byte-identical pools, in 100% of repeated runs.
- **SC-003**: The check passes a freshly written pool of 1000 briefs. It refuses 100% of the planted faults (one per code: missing, range, duplicate title, duplicate pocket, hash, schema), naming the brief and code.
- **SC-004**: A pool of 1000 briefs is written and checked in under 10 seconds on the development machine.

## Assumptions

- The profiles are the MG-3602 profiles funk@1 and industrial_metal@1. Their lanes and modes come from there. Tempo ranges, metres, families and templates are new per-profile data in this feature.
- The pool is JSON, not the harness's tab-separated format. An importer for old TSV pools is out of scope.
- The brief is not yet sent anywhere. Prompt assembly is MG-3654.
- The 64-re-draw bound and the 1000-brief cap are reversible lead defaults.
