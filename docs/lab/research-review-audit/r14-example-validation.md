# R14 worked example: MGL validation and claim check

Status: research check, 2026-12-09, research/paper worktree. Subject: the worked example in
[r14-brief-authoring.md](r14-brief-authoring.md) section 1.4 (soul, E minor, 24 bars, bass region edit). No binary was
run. Tools: the MidiGenesis MCP tools `mgl_validate` and `mgl_format` (typed, offline, no file access). No build, test,
run output, out/ folder or holdout was opened.

## 1. Validation

| Step | Input | Result |
|---|---|---|
| `mgl_validate` | A9 as written (16 lines, indentation removed) | `ok: true`, 0 diagnostics |
| `mgl_format` (text) | same | `ok: true`, 0 diagnostics, 0 comments dropped |

The canonical form differs from the authored text only in the order of properties inside each `TRACK` block (canonical
order: `ENGINE`, `ROLE`, `REGISTER`, `THEME`, `SECTIONS`, `CHANNEL`, `PROGRAM`). Every other line is unchanged. B9
hashes the canonical form, so the authored order does not matter. The validator checks names, references, engines,
keys, chords and ranges, so the engine names `comp_block`, `bass_octave`, `pad_voice_led` and `drums_rock`, the chord
symbols and the `REGISTER` bounds are accepted by this release's validator. Nothing was compiled: note content, scope
note counts and base verdicts remain unknown until R04 (C1-C7).

**The MGL needed no change.**

## 2. Claims checked by reasoning from the MGL

| Claim | Check | Result |
|---|---|---|
| Bar count | INTRO 4 + VERSE 8 + CHORUS 8 + OUTRO 4 = 24 = A6; 4 sections, each 2-16 bars | holds |
| Tracks | 5 tracks (3-6), names unique; one DRUMS on channel 10; channels 1, 2, 3, 4, 10 unique; 4 pitched tracks | holds |
| Programs (GM, 0-based) | KEYS 4 Electric Piano 1; BASS 33 Electric Bass (finger); PAD 89 Pad 2 (warm); LEAD 73 Flute; DRUMS 0. Match A1 ("warm electric piano", "round bass") | holds |
| Register bounds | KEYS C3..C5 = 48..72 (24); BASS E1..E2 = 28..40 (12); PAD G3..G4 = 55..67 (12); LEAD E4..E5 = 64..76 (12). All at least 12 semitones | holds |
| THEME inside LEAD register | HOOK pitches E5 D5 B4 G4 A4 B4 = 76 74 71 67 69 71, all in 64..76; 7 motif tokens and 7 durations; durations sum to 2 whole notes (2 bars of 4/4) | holds |
| A8 and A9 agree | Same names, roles, programs, channels, registers and sources | holds |
| A9 statement rules | One KEY, TEMPO, METER; the A7 sections; two HARMONY blocks; one TRACK per A8 entry with ROLE, PROGRAM, CHANNEL, REGISTER (pitched) and ENGINE or THEME; no COMPOSITION, PPQ, PICKUP, MODULATE, LOCK, PATCH or comments | holds |
| Scope | region, `[BASS]`, bars 13-20 = the CHORUS section exactly (INTRO 1-4, VERSE 5-12, CHORUS 13-20, OUTRO 21-24); 8 bars (region allows 2-8); [12, 20) and ticks [23040, 38400) at 1920 ticks per bar | holds |
| Lock set = complement | KEYS, PAD, LEAD, DRUMS all ticks; BASS [0, 23040) and [38400, end) (not the last bar, so the after-range runs to `end` per 1.6) | holds after the fix in section 3 |
| Continuity window | BASS plays in bars 11-12 (VERSE) and 21-22 (OUTRO): both sides | holds |
| Fails on base by construction | RANGE BASS 45..57 (A2..A3, width 12, within 7..24, low >= 21) is disjoint from BASS REGISTER 28..40. Any base bass note in the window is <= 40 < 45, so it fails; an empty window fails too. Rests on D11 (engines keep to REGISTER), which engineering has yet to confirm | holds (subject to D11) |
| DENSITY rule | 6.0..8.0: min >= 0.5, max - min = 2.0, max <= 16; b = 8, pass if 48 <= count <= 64. No BARS check in the brief | holds |
| A10 names every check target | "chorus", "bass", "between A2 and A3", "six to eight notes per bar" | holds |
| KEY not relative | The main example has no KEY check. The `section` sketch targets A minor (0 accidentals) against E minor (1 sharp). E minor's relative is G major, A minor's is C major, so A minor is not the relative key, and the signatures differ by one accidental (the minimum; two or more are recommended) | holds |
| `track` sketch | PROGRAM PAD 48 (String Ensemble 1) differs from base 89: fails by construction. RANGE PAD 48..72 (width 24, the maximum) contains the base register 55..67, so it does not fail on the base; that is allowed | holds |

## 3. Change made

| Where | Before | After | Why |
|---|---|---|---|
| Section 1.2, B5 example | `{PIANO, 0, end}` | `{KEYS, 0, end}` | The piano track is named `KEYS` (its role is PIANO). Tracks are matched by name (S11-19), so a lock on `PIANO` would name no track and leave KEYS unlocked |
| Section 1.4, note under the example | "This plan has not been validated or compiled. R04 validates it ..." | States the MCP validation result, links this log, and says R04 compiles it | Records the result |

No MGL line, music content or other part of the file changed.

## 4. Observations left open (no change made)

1. **A1 against the engines.** A1 says the bass "walks" and the drums are "soft brushed"; the engines are
   `bass_octave` and `drums_rock`. A1 must not contradict A8. This is a wording tension rather than a hard
   contradiction. Options: reword A1 ("a round bass under them", "soft drums") or pick other engines from the release
   list. Left to the template owner.
2. **`section` sketch and checklist item 16.** A `section` scope takes every track, and LEAD has `SECTIONS VERSE,
   CHORUS`, so LEAD does not play in the OUTRO (bars 21-24). On this base song the sketch breaks item 16 ("the scope
   tracks play in every scope bar"). The sketch is for orientation only, but a real brief of that shape would need
   LEAD to play in the OUTRO, or the item 16 rule should exempt tracks that the base plan leaves silent in the section.
3. **KEY window under a lengthening scope.** In the `section` sketch, BARS 8 lengthens a 4-bar scope, while 2.1 says
   the check window is the A13 bars [20, 24), not the output. So KEY reads only the first 4 output bars of the new
   8-bar outro. If D3's open end should also apply to check windows, section 2.1 should say so. (DENSITY with BARS is
   already forbidden for this reason.)
4. **Originality of HOOK.** The six-note figure is short and generic (stepwise descent, then a rise through the
   minor triad). It was written for the file. No check against outside melodies was run; the custodian's overlap
   audit (section 3) covers this for real briefs.
