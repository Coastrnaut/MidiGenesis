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
