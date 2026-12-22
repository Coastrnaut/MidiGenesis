# E64 cause check: do lost track roles explain the metrics that moved?

Written on 2026-12-22, before the run. New entry for RP-315. E64 and its marking of 39 metrics do not change.

**Question.** In E64, 39 metrics moved when a plan was first exported to MIDI, in 10 of 24 songs. Does keeping the track
roles in the file (`--song-marks`) stop that?

**Input.** The 24 songs in `tests/fixtures/r6/main/songs`, seed 20261203. Program: `midigenesis_ws` built from d68d11025a,
sha256 33bab5a161840a323804ceea76719aad73cb709b2dfa1a226562e965a08c5327. This is a later build than E64's, so arms are
compared inside this run only.

**Steps.** For each song: analyse the plan, export it without and with `--song-marks`, analyse both files. 48 exports and 72
analyses. A metric *moved* when it is known on both sides and differs by more than 1e-9. A metric known on one side only is
counted apart as lost or gained.

**Pass rule.** With marks, no metric moves in the 22 songs other than main-13 and main-15. In those two E64 also saw changed
note lengths, so moves there are reported but do not decide.

**If it fails.** Report which metrics still move and in which songs. No claim that roles are the cause.

**Known limit.** The reading that suggested this cause used the same 24 songs, so a pass confirms the cause for these songs
only.

## Result (run 2026-12-22, 12:42 EST)

**The pass rule failed as written, and the suggested cause holds for the 39 metrics.** Both statements are needed.

| Exported file | Metrics that moved, 22 songs | Of them in E64's 39 |
|---|---|---|
| without marks | 29 | 23 |
| with `--song-marks` | 2 | 0 |

- **Why the rule failed.** `expression.dynamic_arc_fit` and `longform.energy_arc_fit` moved in 22 and 20 of the 22 songs. The file
  does not carry the planned section energy, so both fall back to 0.5 instead of "unknown". E64 had already counted them as
  format loss, not among the 39. The rule should have named them; it is not changed afterwards.
- **Match with E64.** Without marks this later build repeats 201 of E64's 206 moves. With marks 28 remain, all in main-13
  (15) and main-15 (13).
- **main-13 and main-15 (looked at after the run).** They are the only two of the 24 songs in which a note overlaps another
  of the same pitch on the same track (PAD, 5 and 11 times). A MIDI file cannot say which of two such notes a note-off
  ends, so lengths change. This fits the remaining moves but was not tested by removing the overlaps.

**Meaning.** For these 24 songs, the 39 metrics are not unstable in themselves. They were computed on a file that had lost
the track roles, or had changed note lengths. E64's registered marking stays; a new registered entry would be needed to
lift it. Values: `rows.json` 5d43fa6f7bd34ae1, `values.json` 01c68bb63e76a4f0 (sha256, first 16), kept outside the repository.
