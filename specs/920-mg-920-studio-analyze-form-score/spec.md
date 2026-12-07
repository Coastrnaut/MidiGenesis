# Feature Specification: `studio analyze form-score` (notes-only segmentation and the form score)

**Feature Branch**: `feat/mg-920-923-analysis-outputs` (spec directory `920-mg-920-studio-analyze-form-score`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-920, Round 7 group G4 (analysis outputs), engineering amendment `round7pre1206` (owner direction
2026-12-06 late evening EST: "change of plans, i want to execute all of round 7 before running the freeze and
experiments"; CLAUDE.md amended "Yes, amend both", e912ef9cf). New `studio analyze form-score --input F.mid --target
AABA`: bar vectors, checkerboard novelty, recurrence labels, count and order checks and the score, in the Qt-free core,
replacing E02's `bar_vectors`, `segment` and `form_score` in scripts/experiments/e02/analysis.py (the frozen entry
names the older path scripts/r6/e02/segment_notes.py). Acceptance (round7-plan.md G4): boundaries, labels and score
equal e02 on the dev songs, including the flat-arm floor of 0; `core.r7_form_score` and `cli.r7_form_score` pass.

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md: never stop to ask); each answer is the documented default, a reversible lead decision.

- Q: Does the command normalise the brief's section names (lowercase, trailing digits stripped) before the order check? -> A: No; tokens are compared exactly as given. Turning a brief's section names into tokens stays with the caller (the E02 step list, MG-930), so the score never depends on a hidden normalisation (FR-004).
- Q: Does the command realise an MGL plan itself, or score a realised file? -> A: Only a realised SMF (`--input F.mid`): e02 scores the file `studio snapshot` wrote, and realisation stays one studio call (FR-001, User Story 3).
- Q: May the registered segmentation constants be changed by an option? -> A: No; they are fixed and reported under `parameters` (research plan-v3 review B1, Assumptions).
- Q: How large an input is accepted? -> A: Up to 16 MiB; a larger file is refused with exit 3 (`studio.io.input`) (Edge Cases).
- Q: Which float-summation rule is the reference? -> A: CPython 3.12 built-in `sum` (compensated) for every `sum(...)` of e02, plain left-to-right addition for e02's `+=` loops (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Score one realised song against a brief's section order (Priority: P1)

The E02 step list (after migration MG-930) or a researcher passes one realised Standard MIDI File and the brief's
section order to `studio analyze form-score` and reads the segment starts, the recurrence labels, the two checks and
the score, instead of running the segmentation in Python.

**Why this priority**: E02's primary (brief-level form adherence, full minus flat) is computed from this score; nothing
in the E02 migration can move without it.

**Independent Test**: Realise a development fixture, run the command and the e02 functions on the same file, compare
every field.

**Acceptance Scenarios**:

1. **Given** a realised development song (SMF) and a target order, **When** the command runs, **Then** `boundaries`,
   `labels`, `count_ok`, `order_ok` and `score` equal what scripts/experiments/e02/analysis.py `segment(bar_vectors(
   smf.read(bytes)))` and `form_score(labels, target)` return on the same bytes.
2. **Given** the flat ablation (e02 `flat` rewrite) of a multi-section development plan realised as SMF, and as target
   the original plan's section order (one token per SECTION type), **When** the command runs, **Then** the score
   equals e02's, which is 0 when both the count and the order check fail (the flat-arm floor).
3. **Given** the same input twice, through either studio host, **When** the command runs, **Then** the result bytes
   are identical.

---

### User Story 2 - Segmentation without a target (Priority: P2)

A researcher reads only the notes-only segmentation of a song (no brief order), for example a recorded-plan unit that
e02 does not score.

**Why this priority**: E02 builds no score for units without a target; the segmentation alone is still useful and must
not invent a score.

**Independent Test**: Run without `--target`; the checks and score are null, the segmentation is reported.

**Acceptance Scenarios**:

1. **Given** a realised song and no `--target`, **When** the command runs, **Then** `target`, `count_ok`, `order_ok` and
   `score` are null and `boundaries`, `labels` are reported.
2. **Given** `--target -` (an empty order, as a brief without sections gives), **When** the command runs, **Then** the
   target is the empty list and the checks are computed as e02 does for an empty order.

---

### User Story 3 - Refusals (Priority: P2)

A wrong input is refused with the studio exit-code table, never scored.

**Acceptance Scenarios**:

1. **Given** no `--input`, **Then** exit 2 (`studio.usage.input`).
2. **Given** an input that is not .mid/.midi, **Then** exit 2 (`studio.usage.input_format`).
3. **Given** a .mid file that is not a Standard MIDI File or is truncated, **Then** exit 5 (`studio.validation.smf.*`).
4. **Given** an empty token in a comma-separated `--target`, **Then** exit 2 (`studio.usage.target`).

### Edge Cases

- A song with no note, or a bar length of 0: no bar vectors, empty boundaries and labels (e02 returns ([], [])).
- Fewer than 4 bars (2 x the minimum segment length): one segment `[0]` labelled `[0]`.
- Notes that never get a note-off are dropped (e02's reader pairs on and off first in, first out).
- Several metre events: the bar length comes from the first metre of the sorted metre map (e02 rule), 4/4 when none.
- An input larger than 16 MiB is refused with exit 3 (`studio.io.input`).
- Channels: the bar vector has 16 entries, one per MIDI channel, whatever the track layout.
- Equal novelty peaks: the earlier bar wins (e02 sorts by (-novelty, bar)); equal cosine to two earlier segments: the
  earlier segment's label (Python `max` keeps the first maximum).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The command `studio analyze form-score` MUST read one SMF given by `--input` and report `bars` (number of
  bar vectors), `boundaries` (segment start bars, 0 first), `labels` (recurrence label per segment) and `labels_text`
  (labels as letters, for reading only).
- **FR-002**: The bar vectors, novelty, peak picking, segment means and recurrence labels MUST compute the same values as
  e02 `bar_vectors` and `segment`, with the same fixed parameters (half kernel 2 bars, threshold mean + 0 sd, minimum
  segment 2 bars, same label at cosine >= 0.95), including the order of floating-point additions (CPython 3.12 compensated `sum` where e02 calls `sum`, plain addition where it uses `+=`), so the results are
  identical on the same bytes.
- **FR-003**: The SMF MUST be read with the experiment pipeline's reader semantics (scripts/experiments/smf.py
  `read`, `notes`, `metre_map`): skipped non-track chunks, running status, note on with velocity 0 as off, first-in
  first-out pairing per channel and pitch, notes sorted as (track, onset, pitch, duration, velocity, channel); never
  the product SMF importer.
- **FR-004**: With `--target`, the command MUST report `target` (canonical first-occurrence order of the tokens),
  `count_ok` (segment count equals the target length), `order_ok` (canonical label order equals the target) and `score`
  ((count_ok + order_ok) / 2), equal to e02 `form_score`. Tokens: one per character (`AABA`), comma-separated
  (`verse,chorus,verse`) or `-` for the empty order; tokens are compared exactly, with no normalisation.
- **FR-005**: Without `--target`, `target`, `count_ok`, `order_ok` and `score` MUST be null.
- **FR-006**: The command MUST be registered for both studio hosts (`midigenesis_ws` and `midigenesis_studio_core`)
  with the mg.studio.cli/1 envelope, the exit-code table (0, 1, 2, 3, 5), a closed parameter schema, an output schema,
  side effect `read`, base revision `none` and at least one catalog example; the command catalog document
  (docs/lab/reference/cli/command-catalog.md), the studio action audit and the generated studio client wrapper
  (scripts/experiments/studio.py api block) MUST be regenerated by their generators, never edited by hand.
- **FR-007**: The result MUST be canonical JSON (sorted keys, LF, shortest round-trip floats) and MUST contain no clock,
  host name or directory: the input appears only as its last path component and sha256.
- **FR-008**: The command MUST be read-only and offline: it writes no file and makes no connection.
- **FR-009**: The logic MUST live in the Qt-free core (src/analysis/structure_adherence.cpp and a core SMF view);
  the studio command file only reads the file, parses options and maps errors.
- **FR-010**: The tests MUST use hand-built SMF fixtures and development MGL fixtures realised by the real studio
  (tests/fixtures/mgl/genres and synthetic files written by the test), never an R6-004 song or brief, a registered
  evaluation input, out/r6-holdout or its backup.
- **FR-011**: Equivalence with e02 MUST be shown on development (D) and synthetic (S) inputs only, with a mechanical
  per-field comparison recorded in the feature's equivalence log, and the path-map row for the move of E02's
  segmentation (old path scripts/r6/e02/segment_notes.py, now scripts/experiments/e02/analysis.py `bar_vectors`,
  `segment`, `form_score`, new command `studio analyze form-score`) MUST be proposed in that log for research to
  commit (research review: pinned E02 path).
- **FR-012**: Real-shaped inputs (equivalence-checklist.md condition 9): the command reads no studio output envelope;
  every SMF field it reads (header format and division, MTrk chunks, note on/off, time signature) MUST appear in at
  least one SMF captured from the real studio (`studio snapshot` of a development fixture) in the tests, besides the
  hand-built files.
- **FR-013**: scripts/experiments/e02/analysis.py MUST stay unchanged in this feature (the migration MG-930 re-points
  it later).

### Key Entities

- **Bar vector**: 16 numbers per bar (one per MIDI channel): log1p of the note onsets in the bar, L2-normalised.
- **Segmentation**: segment start bars and a recurrence label per segment.
- **Form score**: the count check, the order check and their mean, against the brief's canonical section order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every development song of the equivalence set (all tests/fixtures/mgl/genres fixtures realised at a
  fixed seed, their flat ablations and at least 5 synthetic files), 100% of the fields `bars`, `boundaries`, `labels`,
  `count_ok`, `order_ok` and `score` equal e02 (identical, no tolerance).
- **SC-002**: Every flat ablation case scores what e02 scores, and at least one flat case of the set scores 0 (the floor).
- **SC-003**: Two runs and both hosts give byte-identical results for the same input.
- **SC-004**: Each refusal of User Story 3 gives its documented exit code and error code.
- **SC-005**: `ctest -R "^(core\.r7_form_score|cli\.r7_form_score)$"` passes on the Release build.

## Assumptions

- "Dev songs" means the development fixtures tests/fixtures/mgl/genres/*.mgl (on which the segmentation parameters were
  fixed, research R1) realised by `studio snapshot` at seed 1, their flat ablations (the e02 `flat` rewrite) and
  synthetic SMF files; no R6-004 song is used.
- The registered constants (half kernel, threshold, minimum bars, same-label cosine) are not command options (research
  plan-v3 review B1: a registered constant must not be changeable from the command line); the command reports them
  under `parameters` as their single source.
- Python 3.12's built-in `sum` of floats (compensated summation) is the reference for float additions.
- Predecessor MG-752 (the studio client) is passed; the client wrapper comes from the catalog generator.
