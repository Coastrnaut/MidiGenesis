# P1: MIDI production lane (draft protocol; not frozen until the owner approves the cap)

- **Purpose:** complete songs as .mid for the owner's Ableton use, which was the original MIDI-for-Ableton goal. This is
  not evidence and makes no claims.
- **Build:** the frozen 3190b5597 bin-root copy, or the optimised v2 65bcd68d7. The owner picks one; the build sha is
  recorded on every song.
- **Command:** `aisong --provider claude --model claude-opus-5-5 --share <share> --cap C --effort high` with the
  defaults that F used ([L] exact flags), one song per brief, seed 1.
- **Briefs:** up to 175 new original briefs (about 0.68 USD per song at M6b rates). They are written by an isolated brief-writer session, or by the owner, from
  the brief grammar. They name no artist, include no copied lyric, title or melody, and go through the imitation check.
  None comes from the tuning, holdout, RC1 or 400 USD pools. The briefs are hashed and their order is fixed before the
  first send.
- **Cap:** 120.00 USD in total. Per song, C = S + min(W, 120.00 - spent). The 6.00 USD per-song tail alarm pauses the
  lane.
- **Kept:** each song as .mid under out/midi-production/<run>/songs, with index.csv and sha256. Only the paths and hashes
  are committed.
- **Order:** after the §83 queue and any quiet window, on keys 3 and 4 (then key 5 under §84). Run lock one at a time.
- **Reported:** song count, USD per song, wall time per song, and stops. No quality scores.
