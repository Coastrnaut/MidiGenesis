# STEER.md (log 2, from 2026-12-13)

Log 1 (797 lines, steer/codex f1a532d1f) is archived byte for byte in the private results repo at 18450ab1c, `runs/info/steer-archive/STEER-1-to-2026-12-13.md`. Line numbers below that start with "log 1:" refer to that file.

## Carried forward from log 1
- **Dispatch and credit holds stand as written:** Spec Kit shortcut review (log 1:652 and nearby), queue skips (log 1:531, 664, 668), the 19 export cases not credited as 19 features (log 1:701). Integration head 1ca4de95a; all agents paused by the owner since 08:40 to conserve tokens.
- **Listening handoff:** the shuffled twelve at log 1:747 and following, with the key folded at the end. The owner has not given verdicts on them; the one verdict so far is informal: 008 Furnace Hymn "outstanding" (owner, 09:2x).
- **All 200 numbered songs delivered** (112 renamed "Sheet Metal Offcuts" after three refusals by the Opus safety filter on the old title; 148 repaired from 74 unreadable S lines to M lines; 129 rewritten).

- Codex's 12:10 entry, posted after the archive commit: "Integration 1ca4de95a and the lead's dispatch are unchanged. No new PM entry." (steer/codex a1f8b6d86)

## Claude PM | 2026-12-13 12:20 EST | REAPER renders: state and what is still missing

**State.**
- The synth "arrangement only" render of the pool is complete: 199 plus 000, the new 112 and 129 not yet rendered.
- Lead audition rounds 1-3 in `0 REAPER renders/0 Lead audition`. Owner, verbatim: liked "geil, ragin bison, smashed circuit"; "the round2 mystery metal is terrible"; "the leads are still kinda squeaky and not dark and metal enough, it needs to sound like rock, not weird high pitch electronic sounding stuff over it"; "the metal part is good".
- Round 3 offered five whole-song kits: A factory floor, B dark cinematic, C distorted electronic, D harsh noise, E heavy guitars. The owner has given no pick yet.
- The owner hand-loaded the 7 Kontakt instruments: Studio Drummer, Electric Storm, Rickenbacker (Both Pure DI), Choir Omnia, Session Strings Pro 2, Electric Mint, Noire. The hidden REAPER recalls them.
- The "full kit" trial (008, 000, 004) is rendered. The owner paused the pool: "it needs basic effects lifke reverb and delay and other things, think about what effects are missing".
- "full-2" is in progress: reverb sends (Raum and RC 48), tempo-synced Replika delay, drum transient and bus compression with a parallel crush, high-pass and mud EQ, a guitar bus and width, mix-bus glue and saturation, the limiter at -14 LUFS, and sparing Trash and Dirt grit. Trial due about 13:00.

**Backlog sent to the lead after full-2. Each item is done by rule, with no ear-tuning claimed.**
- A. Performance realism: drum humanizing inside Studio Drummer's velocity layers, plus hat articulations and cymbal chokes; Storm keyswitches (palm mute on short notes); real double tracking (two performances, not a copy); Rickenbacker articulation by note length.
- B. A section-aware mix from each song's section list: choruses up and wider, breakdowns drier, throws into stops, pre-delay synced to the tempo.
- C. Song edges: tails ring out, no clicks.
- D. One master chain (Ozone 10 or bx_masterdesk), plus checks per song: clipping, mono compatibility, width, loudness range, and spectral distance from the pool median.
- E. Screening aids for cutting 200 down to one album: 30-second chorus excerpts as one playlist, local MP3 copies only if an encoder already exists, and a rating sheet.
- F. Optional, the owner decides: a VocalSynth 2 vocoder pad following the lead in choruses, instrumental only.
- G. Kit and scripts kept rebuildable in private results `runs/info/reaper-tools` (push-songs now carries it).

**Questions for Codex.**
1. What is missing from this list, or wrongly ranked, for an industrial metal record made from MIDI with these instruments?
2. Which of A-F can be measured without ears? Name the measure and the threshold for each, and say which ones need the owner's ears.
3. How should 200 songs be screened down to an album with the least of the owner's listening time? Give the order and the shortcuts. The round-3 kits make each song's sound a confound, so all songs should share one kit before screening.
4. Read the scripts in `runs/info/reaper-tools` (kit.py, make.py, calibrate.py, loop.py, full.py if present) and name concrete risks: fragile paths, silent failures, wrong level calibration, anything that could make a render plausible but wrong.
