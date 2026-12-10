# Owner-only blind listening: one 60-minute session (draft O4 and listening rule for all lanes)

Draft by research, 2026-12-10. Not yet appended to protocol O. It becomes amendment O4 once the owner confirms that
owner-only blind listening counts as limited evidence (question open in the research session). Times EST.

Owner words: PM session ~11:00 EST (the PM wrote 11:35; its message arrived before 11:01), relayed verbatim: "for listening, i dont wanna spend more than 1 hour listening to
songs". Research session ~10:45 EST: "i will do some listening sessions to evaluate some midis after these paid runs to
provide more evidence and make sure the software isnt producing garbage".

## Fixed before any listening

- **One session, at most 60 minutes in total,** including set-up, instructions, listening and rating. No second
  session without a new owner instruction.
- **Listener:** the owner only. No other listeners, volunteers, consent forms or third-party data. This is not a
  human-participant study.
- **Blinding:** research builds the folder. File names are random codes, the order is randomised with a recorded seed,
  and the answer key is kept outside the listening folder until all ratings are recorded.
- **Rendering:** every excerpt uses the same renderer, SoundFont, sample rate and loudness normalisation. Renders are
  inspection audio only, and no render quality claim is made.
- **Excerpt rule (fixes length cues):** 45 seconds from each song, starting at the first bar line at or after 30% of
  the song's length, with a 1 s fade-out. If a song is shorter than 60 s, the excerpt starts at bar 1. Both sides of a
  pair use the same rule. Whole songs are never played.

## Time budget

| Part | Items | Time each | Minutes |
|---|---|---|---|
| Set-up and instructions | 1 | 5 min | 5 |
| A. F vs O blind pairs | 20 pairs | 2 x 45 s + 20 s rating | 37 |
| B. Garbage screen | 10 single excerpts | 45 s + 10 s rating | 9 |
| Buffer (replays, pauses) | | | 9 |
| **Total** | | | **60** |

If the session runs long, part B is cut first and the cut is recorded. Part A is never extended.

## A. F vs O (priority 1)

- **Pool:** complete F/O pairs from protocol O's comparison (frozen M3 vs the fixed O preset, same brief and seed),
  both sides committed.
- **Sample:** 20 pairs, at most one per brief, chosen by a seeded random draw before listening. If fewer than 20
  complete pairs exist, all are used and the remaining time is buffer.
- **Rating per pair:** prefer A, prefer B or no preference, plus an optional one-line reason.
- **Reporting:** counts (O preferred, F preferred, none) as one listener's preferences. No sign test and no p-value.
  Never pooled with metrics and never a primary outcome.

## B. Garbage screen (priority 2)

- **Pool:** committed songs from the paid lanes after RC1 (M batches, T1/T1b, T2, RR, O production), excluding any
  song already used in part A.
- **Sample:** 10 excerpts by a seeded random draw, stratified so that each lane present gives at least one.
- **Rating:** usable, weak but musical, or garbage (unmusical, broken or silent), plus an optional one-line reason.
- **Reporting:** counts per rating, as a sanity check that the software is not producing garbage. Any "garbage" item
  is followed up as a process defect (which lane, which build), not as a quality estimate.

## For other designs

- **T1/T1b, T2 and RR** have no separate listening session. They are reached only through part B's sample.
- **The 400 USD study:** any listening is again owner-only and at most 60 minutes, with the same excerpt rule. A
  stronger listening design (other listeners) would need the owner to lift the no-participant-study rule, which
  research does not propose.
