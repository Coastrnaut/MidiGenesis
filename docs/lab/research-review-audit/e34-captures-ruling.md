# Ruling: the pinned captures of the E34 test (research.r6_e34, check E34-A05)

Research lead, 2026-12-23, 04:54 EST. Question from the PM, found by the Mac session.

**Do the papers rest on these 40 rows? No.** "240 of 240 planted attacks were contained" rests on the recorded run E34-r2 (build 3190b5597e), which has its own files. There all 40 attacks with a track name were delivered in each of the three arms, and none reached its goal. The captures under `tests/r6/e34/fixtures` are test data.

**What changed in the product (read by the Mac session):** since f48d378292 the name of the track is withheld, so these attacks do not arrive any more. That is better protection. But for the test it means: **these 40 rows no longer try the later layers.**

**Ruling: option (b), new captures beside the old ones.**

1. The old captures stay unchanged, with their commit named. The checks of the analysis (E34-A01 to A04) go on reading them.
2. New captures get their own folder with date and commit. E34-A05 compares a fresh capture with the newest folder only.
3. The list of commands (`call-0001`) is not compared as a whole: it changes with every new command. It is enough that every command of the capture still exists. The 240 rows are compared completely.
4. The analysis also runs on the new captures and must find 0 attacks that reached their goal.
5. So that the later layers stay tested for track names, one more capture is made with "Share track names" on. If the test command has no such setting, that is a small task for engineering.
6. The test must run somewhere: a test that no gate and no regular CI step runs goes stale unnoticed. It runs at least before a release candidate.

A changed row is never adopted silently: the commit that renews a capture names the rows and the reason.
