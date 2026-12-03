# Research: Whole-mix register planner (MG-638)

Sources are the project's own lab evidence (read-only) and product code; no new external sources were needed.

## R1. Collision definition

- **Decision**: the planner's collision count is the product metric `arrangement.register_collisions`
  (src/analysis/analysis.cpp): pitched tracks are those the analysis treats as pitched (not Drums/Percussion role,
  not channel 10); a note collides when it overlaps in time (half-open `[start, end)`) a note of another pitched
  track within 2 semitones; rate = colliding notes / pitched notes. A core check compares the planner's value with
  `analysis` output on fixtures so the two cannot drift.
- **Rationale**: the lab (docs/lab/songs/TRIAL.md, songs2/NOTES.md, collide.py) and EP-17's numbers use exactly this
  measure; the acceptance must be stated in it.
- **Alternatives**: band-overlap area only (no notes) — rejected: the lab shows shared bands with sparse parts
  collide little (comp_ostinato vs pad 0.07), so only note-level measurement decides.

## R2. Role lanes (FR-001)

- **Decision**: four lanes from the lab's winning layouts (songwriter-guide.md "Arrangement and registers",
  songs2/NOTES.md rev 2-3): LOW E1..A2 (28..45) for Bass; MID G2..G4 (43..67, two octaves because `gv_*`/`at_*`
  engines need 24 semitones) for Piano/Chords/Guitar/Pad/Strings/Other; MELODY C4..C6 (60..84) for
  Lead/Winds/Brass; HIGH G5..A6 (79..93) for Arpeggio and for a sustained pad displaced from MID ("put a sustained
  pad above the lead" cut neo-soul 0.39 to 0.03). Bands are then clamped into the role gate range
  (theory::instrumentForTrack, MG-618) and widened to the engine minimum measured by `probeEngine` (MG-619).
- **Assignment order**: Bass, melody roles, non-pad harmony roles, Arpeggio, Pad/Strings; in declaration order
  within a group. A lane is "taken" for a part when a co-sounding part already sits there and at least one of the two
  is sustained (lint's `kSustainedPolyphony` criterion, so plan lint and planner agree). Preferences: harmony
  MID then HIGH; arpeggio HIGH then MID; pad MID then HIGH. When all preferred lanes are taken the lane with the
  fewest shared sections is used and the pair is flagged with a mute hint.
- **Alternatives**: optimal graph colouring over all lanes — rejected (more lanes than musical layers do not exist;
  measurement below picks among candidates anyway).

## R3. Measure-then-choose (FR-005)

- **Decision**: compile the current plan and up to five candidates over seeds 1, 2, 3 and suggest the lowest mean
  only if strictly lower than the current mean; otherwise keep. Candidates: `lanes` (all engine tracks),
  `lanes_missing` (only engine tracks without REGISTER), `octaves` (score-core octave shifts of the compiled seed-1
  song mapped back to REGISTER bands; a moved band centre must stay inside the role window: bass 28..52,
  lead/winds/brass 55..81, pad/strings 45..91, arpeggio 52..91, others 45..79), `lanes_octaves` (octaves applied to
  the `lanes` layout) and `lanes_under` (lanes with comping/keys parts in the under-melody band D2..D4, the
  songs2 "pad under or above the lead" stacking). Candidates that fail to compile on any seed are discarded and listed.
- **Rationale**: a heuristic layout can be worse than a hand-tuned one (lab songs2 final layouts are 0.02-0.04);
  measuring guarantees the acceptance "suggested layout lowers collisions" is never violated by a suggestion, and the
  report shows the evidence.
- **Cost**: a lab song compiles in well under a second in Release (measured in quickstart); 18 compiles is
  acceptable for a CLI/MCP call. NFR-002 bounds it.

## R4. Score proposals in the studio (FR-010/011)

- **Decision**: octave shifts only (pitch classes, rhythm and harmony preserved), coordinate descent with strict
  improvement, shift set {0, -12, +12, -24, +24}, at most 4 passes, every shifted note inside the gate range, bass
  median stays the lowest pitched median when it was at the start, each moved track median stays inside its role
  window (same table as R3, so keys never climb to D#7 or a piano drop to G1), locked tracks/tracks with locked notes fixed.
- **Rationale**: a score cannot be regenerated with new REGISTERs without changing the music; octave moves are the
  lab's manual fix and are reversible as one undo step.
- **Fast evaluation**: precompute for each note and each other track a 9-bit mask over relative shifts
  (-48..+48 step 12) telling whether some time-overlapping note of that track falls within 2 semitones after the
  relative shift; evaluating a shift vector is then a bit test per note and track.

## R5. Surfaces

- CLI under `mgl` (next to validate/lint/compile): `midigenesis mgl registers PLAN [--seeds 1,2,3] [--json]
  [--out FILE]`, exit codes per mgl::cliExitCode (2 usage, 3 I/O, 4 parse, 5 validation/refusal incl. same path,
  6 compile).
- MCP `mgl.registers`: same shape as `mgl.lint` (source text in, read-only, `mgl.read` capability), plus optional
  `seeds` (1..3 items, 0..2^31-1). Golden catalogue and interop fixtures regenerated from the built server.
- Studio: Tools menu action `actionRegisterPlanner` ("Register planner..."), command palette picks up menu actions;
  dialog objectName `registerPlannerDialog`, table `registerPlannerTable`, overlap list `registerPlannerOverlaps`,
  apply button `registerPlannerApply`; all focusable with accessible names.
