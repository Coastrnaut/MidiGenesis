# RP-213 deviation note 002 (2026-12-10, before any case ran)

Protocol: `rp213-metamorphic-residue.md`, fixed at b1e5f72cf. Earlier note: `rp213-deviation-001.md` (commit eefb4ae8b,
blob sha256 f7998bb1c47b8bc3c5ce5ff594ba5c042076b7b69051688c886425eb57320e6d). Check answered:
`check-rp213-217-deviations.md` (non-writer check, commit 90689f6ae, blob sha256
43029dc2a43135ff0aae9e927a5197ef0473527d79548c72f21d90f8bbfe1ad0): F-2, F-3, O-1, O-2 and the 213-5 citation request.

Written 2026-12-10 (EST) by a research writer agent who wrote neither the protocol, note 001 nor the check. Outcome
blind: no run folder, cells file, MidiGenesis-out content, lane log, rulings file or holdout path was read, and no case
of RP-213 has run. Nothing was built, run or sent. 0 USD. The protocol and note 001 are not edited. Where this note
differs from note 001 or the protocol, this note governs; every rule below holds from the first case on.

Read for this note (product source, read only): `src/analysis/metric_interval.cpp` (melody tracks = Lead role),
`src/analysis/metric_expressive.cpp` (`expressive.velocity_contour_correlation` = Pearson(pitch, velocity) over the
melody line), `src/analysis/analysis.cpp` (`cv()`), `src/cli/studio_music_inputs.cpp` (`smf dump`, `smf write`,
`smf diff`), `src/cli/studio_album_export.cpp` (the `studio analyze` catalog examples), `src/cli/studio_validity.cpp`
(`validity metamorphic` makes its own cases and takes no song, so it is not the transform tool here).

## E1. Class perturbations reach every track the components read (F-2)

Note 001's "target track" (first non-drum track in file order with at least 8 notes) is BASS in all four fixtures, while
the `melody.*`, `song.melody_*` and several `seam.*` components read the Lead track (or, with no Lead, the pitched track
with the highest mean pitch). Their class controls could not be flagged. The class perturbations of note 001 D2 now
apply as follows:

| Class | Applied to |
|---|---|
| pitch, interval, harmony, song, analyzers | **every non-drum track**: every second note of each track in onset order (ties: lower pitch first) +1 semitone (127 stays 127 and is counted) |
| rhythm | every non-drum track: every second note of each track, onset + one sixteenth |
| dynamics | every non-drum track: every second note of each track, velocity v becomes v + 32 when v <= 95, else v - 32 |
| seam | every non-drum track: every note in the last bar before each section boundary +1 semitone |
| arrangement | unchanged: every note of the target track inside the second section deleted |
| structure, engines, export / SMF reader | unchanged (note 001 D2) |

- Why every non-drum track rather than the check's second option (the first Lead track plus the first non-lead track):
  it reaches every reader whatever its track rule (role, highest mean pitch, all pitched tracks), it needs no role
  detection, and it adds no case.
- Why arrangement keeps one track: deleting every pitched note of a section leaves drums only, and several arrangement
  components then return `unknown` instead of a value; arrangement components read every pitched track, so BASS is read.
- A component whose value changes from known to `unknown` under its class control counts as flagged, and is listed as
  "flagged (became unknown)". (Writer's choice, flagged for the non-writer check.)

## E2. R05 expectations by what the component reads (F-3)

Note 001 D4's R05 rule ("INV only when the MG-712 transpose cell is `relpitch` or `pchist`") is withdrawn: transposition
invariance does not imply inversion invariance. Under R05 (p -> 2t - p) a component is **INV only when** its value
depends on pitch through one of these alone, or reads no pitch at all:

1. interval magnitudes (unsigned interval sizes, pitch range);
2. pitch-class counts without their labels (for example the entropy of the pitch-class histogram, the number of
   distinct pitch classes).

Every component that reads pitch direction, signed intervals, contour, a pitch-velocity or pitch-time correlation,
absolute register (pitch centroid, octave band, highest or lowest note, a "top note per onset" melody line) or labelled
pitch classes (key profiles, scale or chord-tone membership) is **NA** under R05. Example:
`expressive.velocity_contour_correlation` (Pearson(pitch, velocity), whose sign flips under inversion) is NA.

- This rule overrides the class table and the MG-712 table for R05 only.
- The enumeration commit lists, before the first case, every R05 INV component with a one-line reason naming what it
  reads (rule 1 or 2, or "reads no pitch"), and every R05 NA component by name. A component whose reading cannot be
  settled from its registry text and source is NA.

## E3. Transform tool and scoring command (O-1)

The enumeration commit, before the first case, names for each relation and for the class controls: the transform path
(commands with flags, and any research transform step with its file path and sha256) and the scoring command. A
relation with no named path is `not_run (no transform path)` for all its pairs, counted; no other transform is
substituted. The writer's proposed defaults, to be confirmed against the run binary's catalog in that commit:

| Relation or step | Proposed path |
|---|---|
| R01, R02, R03, R05, R06, R07, R11, class perturbations, NC1 | `studio smf dump --input <song> --json` (events), then a short transform step in the experiments pipeline, then `studio smf write --from <file> --layout events --out <t.mid> --json` |
| R04 | named in the enumeration commit only if a released command writes SMF format 0; otherwise `not_run (no transform path)` |
| R08 | export, `snapshot` re-import, export again, as in E07's registered sequence |
| R09, R10, R12 | the product's own region regeneration, compile at a seed, and `mgl format`, named with flags |
| Scoring | `studio analyze --all --input <song> --json` (a catalog example) for metrics and analyzers; engine and SMF-reader components by the command named beside each in the list |

**Identity control (added):** before the first case, each dump-and-write path is run once per fixture with no change.
The result must be `smf diff --what events` `identical` to its input and give every component the same value within
the tolerance of note 001 D7. A path that fails is not used, and the pairs that need it are `not_run (transform path
not identity)`. Without this check, a difference made by the writing step itself would be counted as a violation.
(Writer's addition, flagged for the non-writer check.)

## E4. R11 "map not computable" list and the SD used (O-2, 213-5)

- The enumeration commit lists, before the first case, every component that is NA for R11 because its per-bar inputs
  or counts cannot be read from its own output, each with the missing input named. The list is not made by waiting to
  see which ones fail.
- A component not on the list whose map then cannot be computed during the run is `map failed (not listed)`: counted
  beside the technical failures, never NA, never a pass.
- `rhythm.density_consistency` uses the population standard deviation: `cv()` in `src/analysis/analysis.cpp` divides by
  n, not n - 1. Note 001's worked example therefore uses 0.666667 -> 0.717157. The enumeration commit cites that line at
  the run binary's source commit.

## Deadlines

| Item | Fixed in | Deadline |
|---|---|---|
| E2 R05 INV and NA lists | the enumeration commit | before the first case |
| E3 transform paths, scoring commands, identity control results | the enumeration commit | before the first case |
| E4 "map not computable" list and the `cv()` citation | the enumeration commit | before the first case |

## Disposition table

| Check item | Disposition | Where |
|---|---|---|
| F-2 (class perturbations miss the tracks components read) | fixed: every non-drum track for pitch, interval, harmony, song, analyzers, rhythm, dynamics and seam | E1 |
| F-3 (R05 via the transpose column) | fixed: INV only for interval magnitudes or unlabelled pitch-class counts; signed or absolute pitch NA, listed | E2 |
| O-1 (transform tool and scoring command) | fixed as a rule with proposed defaults and an identity control; names due in the enumeration commit | E3 |
| O-2 (R11 map not computable) | fixed: listed in the enumeration commit; unlisted failures counted apart | E4 |
| 213-5 citation (population SD) | fixed: `cv()` divides by n; cited in the enumeration commit | E4 |

Counts: 5 items, all fixed: F-2 and the 213-5 citation are complete now; F-3, O-1 and O-2 are fixed as rules whose
lists or names are due in the enumeration commit before the first case; 0 rejected. Writer's choices flagged for a non-writer check: "became unknown counts as flagged" (E1) and
the identity control (E3).
