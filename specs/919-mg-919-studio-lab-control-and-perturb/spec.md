# Feature Specification: `studio lab control` and `studio lab perturb`

**Feature Branch**: `feat/mg-917-919-music-inputs` (spec directory `919-mg-919-studio-lab-control-and-perturb`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-919, Round 7 group G3 (music inputs), engineering amendment `round7pre1206`. Plan:
docs/lab/engineering/rounds/round7/round7-plan.md section 6 (G3), pinned behaviour "E59: trivial controls are
byte-identical SMF". Two experiment scripts make MIDI inputs with their own Python: E59
(scripts/experiments/e59/analysis.py shape, triad, make_control and write_smf) writes trivial-generator controls (a
constant chord, a diatonic arpeggio loop, uniform random notes) shaped like a realised song, and E64
(scripts/experiments/e64/analysis.py perturb and rebuild) writes graded perturbations of a song (pitch displacement,
top-track transposition, onset jitter) with Python's random.Random. E02's red-team case RT-C17-1 (swap_notes and
red_team_swap's pair rule) swaps the notes of two equal-length sections. This feature gives the studio two commands
that write the same bytes, so migration wave M3 (MG-934 for E59, MG-938 for E64, MG-930 for E02) can call them. The
Python stays in place until those features re-point the scripts.

## Clarifications

### Session 2026-12-07

Answers from the round plan, research's equivalence checklist and the lead's briefs; nothing asked.

- Q: Which seed does `lab perturb` take, given E64 seeds each cell with SEED + song number? -> A: The final seed
  (`--seed` = 20261203 + number); the migration computes it. One generator per command run, as E64 makes one per cell
  (FR-004).
- Q: Is `--strength` a level or a value? -> A: A level 1..3 naming E64's frozen strengths; the result reports both
  (FR-004, FR-007).
- Q: What is "constant"? -> A: E59's "chord" kind (one random diatonic triad repeated on every beat); the name follows
  the ledger (FR-001).
- Q: Does swap need a seed or strength? -> A: No; it draws nothing. `--plan` names the MGL plan whose sections define
  the pair; `--seed` is optional and ignored for swap (FR-005).
- Q: Which inputs prove equivalence? -> A: D (songs realised by the real studio from development plans outside every
  registered set: tests/fixtures/mgl/compile/reference.mgl, harmony/mixed_meter.mgl, harmony/pickup_compound.mgl,
  arrangement/five_minute.mgl, format/extended.canonical.mgl), S (synthetic songs, e.g. drum-only and empty) and P
  (planted cases); never the R6-004 songs, the holdout or its backup (FR-009).
- Q: How does condition 9 apply? -> A: The --like and --input songs are real studio realisations (MG-917's committed
  fixtures), and the keys the migrations read (status, sha256, out, moved, notes, shape) appear in a committed fixture
  captured from the real CLI, checked by a key-presence test (FR-010).
- Q: What happens when random.Random's port and the shared MG-898 port disagree? -> A: This feature's draw test pins
  random.Random outputs (getrandbits, randbelow, sample, randint) for several seeds; MG-898 must keep them (Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Write an E59 trivial control (Priority: P1)

The migrated E59 script needs, for each realised reference song, each control kind and each of its seeds, the control
SMF E59 writes, by calling one studio command.

**Why this priority**: E59's pinned behaviour is byte identity of the control files; its migration cannot pass without it.

**Independent Test**: Write each kind for each seed shaped like development songs and compare the sha256 with the file
E59's write_smf(make_control(...)) writes for the same song and seed.

**Acceptance Scenarios**:

1. **Given** a realised development song F.mid, **When** `studio lab control --kind constant --like F.mid --seed S --out
   C.mid` runs, **Then** C.mid is byte-identical to E59's "chord" control of F.mid for seed S, and the result reports
   kind, seed, the copied shape (tempo, metre, quarters, bars), note count, output name and sha256.
2. **Given** `--kind arpeggio` or `--kind random`, **Then** the bytes equal E59's arpeggio or random control.
3. **Given** the same arguments twice, **Then** the two files are byte-identical.
4. **Given** a song with no notes, **Then** the control is one bar long, as E59's shape gives.

---

### User Story 2 - Write an E64 perturbation or the E02 section swap (Priority: P1)

The migrated E64 script needs the perturbed song for each kind (displace, transpose-top, jitter), strength level 1..3
and seed; the migrated E02 red-team step needs the section-swapped song for a plan.

**Why this priority**: E64's cells and E02's RT-C17-1 case read these files; byte identity is their equivalence proof.

**Independent Test**: Perturb development songs for every kind, level and several seeds and compare the sha256 with
smf.write(rebuild(song, perturb(...))) of E64; swap with development plans and compare with E02's swap_notes bytes.

**Acceptance Scenarios**:

1. **Given** F.mid, **When** `studio lab perturb --input F.mid --kind displace --strength 2 --seed S --out G.mid` runs,
   **Then** G.mid equals E64's displace perturbation at strength 0.15 with random.Random(S), and the result reports
   kind, strength level and value, seed, notes moved, status, output name and sha256.
2. **Given** `--kind transpose-top --strength 3`, **Then** the highest-mean-pitch non-drum track moves up 6 semitones
   (capped at 127), as E64's "transpose" at 6.
3. **Given** `--kind jitter`, **Then** onsets move by a uniform integer within round(ppq x strength) ticks, never before 0.
4. **Given** a song with no pitched non-drum note, **When** displace or transpose-top runs, **Then** the status is
   `not_applicable` (E64's `(None, 0)`) and nothing is written.
5. **Given** `--kind swap --plan PLAN`, **Then** the notes of the first pair of equal-length sections with different
   types are exchanged exactly as E02's swap_notes does; a plan with no such pair is `not_applicable`.

---

### User Story 3 - Use the commands like every other studio command (Priority: P2)

**Independent Test**: The catalog check runs the examples on both hosts; bad input gives the documented exit.

**Acceptance Scenarios**:

1. **Given** a missing input file, **Then** exit 3; an unknown kind, a strength outside 1..3, a missing or non-numeric
   seed, **Then** exit 2; an existing output, **Then** exit 7; a malformed SMF, **Then** exit 5.
2. **Given** `--dry-run`, **Then** the result is reported and nothing is written.

### Edge Cases

- A metre with numerator 0 or a denominator above 1920 in the --like song: the control is refused (exit 5), where E59
  divided by zero.
- Jitter on a song whose notes all start at 0 with a negative draw: onsets stay at 0 and are not counted as moved.
- Displace at a strength whose share rounds to 0 notes: nothing moves, the file is still written (moved 0).
- Jitter on a drum-only song: applies (E64 jitters every note, drums included); displace and transpose-top are
  `not_applicable` there.
- `--strength` is ignored by swap; `--plan` is refused for the other kinds (exit 2).
- A swap plan whose sections have ramp or non-number ENERGY: refused (exit 5), where E02's sections() raised.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lab control --kind constant|arpeggio|random --like SONG --seed S --out F.mid` MUST write the bytes
  E59's write_smf(make_control(kind, shape(SONG), S)) writes, with constant = E59's "chord".
- **FR-002**: The control's shape MUST copy SONG's first tempo (default 500000 us), first metre (default 4/4) and length
  (last note end rounded up to whole bars, at least one bar), as E59's shape.
- **FR-003**: The control draws MUST come from the core seeded stream E59 uses (stats.RandomStream with the same seed),
  so equal seeds give equal files on every platform.
- **FR-004**: `studio lab perturb --input F.mid --kind displace|transpose-top|jitter --strength 1..3 --seed S --out G`
  MUST write smf.write(rebuild(song, notes)) of E64's perturb for the frozen strength of that level (displace 0.05,
  0.15, 0.30; transpose-top 1, 3, 6; jitter 1/24, 1/12, 1/6) and random.Random(S).
- **FR-005**: `studio lab perturb --input F.mid --kind swap --plan PLAN --out G` MUST write E02's swap_notes bytes for
  the pair red_team_swap picks and the bar length E02's bar_ticks gives.
- **FR-006**: A kind that does not apply (no pitched non-drum note, where drums are MIDI channel 10, index 9; no swap
  pair) MUST report `not_applicable` and write
  nothing.
- **FR-007**: Results MUST report kind, seed, strength level and value (perturb), the shape (control), notes moved,
  status, input and output names and sha256.
- **FR-008**: Both commands MUST be songless (`--input`/`--like` are SMF files), registered on both studio hosts with
  the mg.studio.cli/1 envelope, parameter schema, exit codes {0, 1, 2, 3, 4, 5, 7} and examples, refuse an existing
  output (exit 7), honour `--dry-run`, and print canonical JSON with no clock, host or absolute path.
- **FR-009**: Equivalence MUST be shown only on D, S and P inputs (songs realised by the real studio from development
  plans, synthetic songs, planted cases), never on registered inputs, out/r6-holdout or its backup.
- **FR-010**: Committed fixtures MUST hold real studio outputs of both commands on development inputs, regenerated and
  compared by a test, with a key-presence check that fails when any output key the E59, E64 or E02 migration reads is
  absent.
- **FR-011**: The experiment Python under scripts/experiments (E59, E64, E02 and every other analysis or runner) MUST be unchanged
  by this feature; the only change there is the generated client api block of studio.py written by the catalog generator.

### Key Entities

- **Control shape**: tempo, metre, quarters, bars of a realised song.
- **Control**: kind, seed, notes (onset, pitch, duration, velocity), SMF bytes.
- **Perturbation**: kind, strength level and value, seed, perturbed notes, moved count, status.
- **Swap pair**: two sections (name, type, bars, start) and the bar length in ticks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every development song, all three control kinds and E59's three seeds plus two other seeds, the control
  sha256 equals E59's (0 differing files).
- **SC-002**: For every development song, all three perturbation kinds, all three levels and at least three seeds, the
  perturbed sha256 equals E64's; for every development plan with a swap pair, the swap sha256 equals E02's (0 differing).
- **SC-003**: The three named tests (core.r7_lab_control, core.r7_lab_perturb, cli.r7_lab_control) pass on a clean
  Release build.
- **SC-004**: Every failure class gives its documented exit code on both hosts, with nothing written.
- **SC-005**: Repeating a command gives byte-identical files and JSON.

## Assumptions

- Python's random.Random (CPython 3.12, Mersenne Twister with init_by_array seeding, getrandbits, _randbelow, sample,
  choice, randint) is reproduced exactly for non-negative seeds; a shared port is planned in MG-898, and this feature's
  private copy moves there when it lands.
- Kind names differ from the scripts' (constant = chord, transpose-top = transpose); the migrations map them.
- The SMF event model and writers come from MG-917 in the same group.
