# Contract: the usage headroom refusal (MG-4573)

- Command: `midigenesis_ws factory run|rerun|interleave ... --auto-usage` (or typed figures). Exit code 4 (paused) for the five-hour code, as every factory pause
  (docs/cli/README.md:784, :1018). No weekly headroom code (2026-12-25, ruling 327): the weekly stop at 100% of today (exit 5) is unchanged.
- Printed line and `factory status` text: "five-hour usage F% + at most E points for one song (the largest use of one song so far) would reach or pass the limit L%; cell N was not started; nothing was sent"
  (with the arm's figure: "about E points for one song (the planned use of one song)"). An estimate that alone reaches the limit: "... one song needs more than the
  whole limit ...", paused at once also with `--wait-for-reset`. A song that fits alone but not beside the run's going songs is not refused: the run waits for one
  of its own songs and checks again (event `usage_wait_own`).
  Without an estimate: today's text, plus "no estimate yet" in the status.
- Event `usage_headroom` (see data-model.md). No new file.
- Arm field `usage_points_per_song` (optional). An unknown value is refused by the arm parser with `factory.arm` as other fields.
- 2026-12-25 (ruling 356): texts are "five-hour usage F% + about E points for one song (the largest share of one song so far; other programs on this login may be
  in it) would reach or pass the limit L%; cell N was not started; this song was not sent"; whole limit: "five-hour usage F%: one song may need the whole limit L%
  (about E points were used while one song ran, perhaps partly by other programs); a reset does not help; make a new plan in a new folder to go on; cell N was not
  started; this song was not sent" (exit 4 at once, also with `--wait-for-reset`); wait, printed once: "five-hour usage F% + about E points for one song fits alone
  but not beside N song(s) still going; cell N waits for one of them to end"; no five-hour figure: `factory.usage_unknown`, "no five-hour usage figure could be
  read before cell N; this song was not sent". "about" is not an upper limit: when songs differ, one song may use more than E.
