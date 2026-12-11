# T-crit B: the D-minor song that sounds F#

Written 2026-12-11 (EST) by a read-only research agent. Offline, no provider call, nothing committed. The only binary
run was the lead's copy `C:/GIT/MidiGenesis-tmp/c1-bin-69bdf1c16/midigenesis_ws.exe` (commit 69bdf1c16), running the
read-only command `studio lab arm` (catalog: "Side effect: read", 0 provider calls), with its SMF written to the
session scratchpad. Holdout paths were never opened.

## 1. Which song

The search covered docs/lab (every "F#" line that also names D minor, Dm, a raised third or Picardy) and the CLI runs
c1 and c2 under `out/claude-code-arm`.

- **The flagged song is E57, prompt P001 ("A slow piano reverie in D minor that rises to one hopeful climax and fades
  out", hints ambient, 66 bpm), seed 2026, arms A1 and A2** of `studio lab arm`. These are offline MG-286 arms; no
  model wrote them.
  - Flagged in the MG-889 trace: `specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/trace.md:9-13`, `:19-22`.
  - Also in amendment-queue (a) (`docs/lab/engineering/rounds/round6/amendment-queue.md:10-22`).
  - Also in findings backlog FB-028 (`docs/lab/paper/findings-backlog.md:379-388`).
- **None of the CLI songs is it.** c1 cell 3 (B03), c1 cell 4 and c2 cells 4-6 (P001) all declare `KEY D_MINOR`. Their
  SMFs hold no F# at all (pitch-class count from the files in `out/claude-code-arm/c*/songs/`).
  - Their only notes outside D natural minor are C# and, in one song, Eb. They are listed in §4.

## 2. Pinned facts

| Field | Value | Source |
|---|---|---|
| Plan: key, scale | D minor declared and stored; scale D natural minor (D E F G A Bb C). The constraint set comes from parsing the prompt: key "D minor", genre ambient, tempo 66, instrument piano, meter defaulted. | trace.md:9-13; re-run JSON `constraint_set` |
| Plan: chord map | **None.** P001's plan has no section harmony, so the MGL has no HARMONY and the compiled score has no chords. | MG-1108 spec.md:19-23 (41f5ab2e8) |
| Producer and its expected scale | Not a model role. The plan is the offline A2 plan, realised through MGL (`viaMgl`); A1 is A2 plus refinement. The F# is written by the **PAD track's engine `ambient_texture`** (`generateAmbience`, src/generators/math_engines.cpp). Expected: D natural minor. | MG-1108 spec.md:16-24; before.md per-track table |
| Mechanism | Each 4-bar swell is built from the chord root, or the key tonic when no chord sounds, as fixed intervals 0, 7 and 16 semitones. That is always a major tenth, whatever the mode. In D minor with no chords this gives D, A and F#. | MG-1108 spec.md:21-23 |
| Realised pitch | F#4 (MIDI 66) over D3 (50) and A3 (57) in the PAD. These are all of the F# in the song: before the fix, PAD F# is 16.4% of PAD time; PIANO, LEAD and BASS have none. Whole song: F# 7.4% (A1) or 7.9% (A2) of duration, F 5.9%. | trace.md:12-13; before.md (A1/A2 per track) |
| Bar and beat | 15 swell notes, one per swell, each on beat 1 and 16 beats (4 bars) long, velocity 43-60. They fall in bars 5, 9, 13, 17, 25, 29, 33, 45, 49, 57, 61, 73, 77, 81 and 85, in an 88-bar song at 480 ppq. The bar-85 swell holds to the end of the song. | re-run SMF on 69bdf1c16 (see note) |
| What sounds against it | At each swell onset the PIANO plays D-F-A and the LEAD often plays F5 (bars 5 and 13), so F# sounds against F natural at the same moment: a cross-relation, not a chord tone. | re-run SMF, notes at the same tick |
| Overrides or ornaments | None. There is no chord, no MGL override, no ornament and no refinement source. A2 has no refinement and already sounds it; A1 differs from A2 by under 0.5 points on F#. | trace.md:19-22 |
| Build sha | Flagged on the slot-2 Release build of branch `feat/mg-887-893-amend1206b`, 2026-12-06 (the trace names no commit). The before state was reproduced at round8/mg-1054-1058-findings `264ae3a52` (slot-3 build), with SMF A1 `6d9d2774…` and A2 `f425aa80…`. Fixed by MG-1108 `9c14817f0` ("P001 seed 2026 A1/A2 now F# 0.000"). That fix is an ancestor of `69bdf1c16`. | trace.md:3; MG-1108 before.md; `git merge-base --is-ancestor` |

**Note on bar and beat.** No pre-fix SMF is archived; the trace records only hashes. The positions above come from the
fixed build, where the same 15 swell notes sound F4 (65) instead of F#4. They make up 0.1644 of PAD time after the fix,
matching the 0.164 PAD F# share before it. The PAD's one other F, an F5 of 2 beats at bar 85 beat 4, is 0.0014 of PAD
time; that matches the 0.001 PAD F share before the fix, so it was F natural on both builds. Two facts support reading them back.
First, MG-1108's fix changes only the swell's third: PAD F# 0.164 before, PAD F 0.166 after, with every other track
and pitch class unchanged (before.md). Second, the 69bdf1c16 re-run reproduces MG-1108's after hashes exactly: A1
`bca4e2f1940bf905…`, A2 `b97c225d00cd9d36…`. A0 reproduces the trace's `74893eac3ccfa382…`, and its notes-only key
now reads D minor. So the F# notes sat on these 15 onsets, one per swell.

## 3. Verdict: not intentional

It is not a borrowed or ornamental F#.

- The plan has no chords, so there is no A dominant or D major chord for an F# to belong to. The usual minor-key
  chromatic note would anyway be C#, the major third of A, not F#.
- It is not a Picardy third. The last swell (bars 85-88) does end the song on D-A-F# in the pad. But the same voicing
  sounds in all 15 swells from bar 5, not only at the close. In those final bars the piano keeps arpeggiating D-F-A
  under it, so the song ends with F and F# together, not on a D major chord.
- It sounds at the same moment as F natural in the piano (and often the lead).
- It comes from a fixed interval in one engine, `ambient_texture`. That engine ignores chord quality and mode, and
  MG-1108 classed it as a defect and fixed it. Major-key output stays byte-identical.

The song is a realisation bug. It is **not** evidence about model or CLI pitch choice: no model produced it.

## 4. The CLI D-minor songs (for comparison)

Notes outside D natural minor, by the chord of their bar. The chord comes from each song's own `mgl.plan` (sections
and HARMONY maps); the pitches come from its SMF.

| Song | Notes (pitched) | Outside D natural minor | Where |
|---|---|---|---|
| c1 cell 4 (P001) | 642 | 6 C# | all in A or A7 bars (ACCOMP) |
| c2 cell 4 (P001) | 494 | 9 C# | all in A or A7 bars (LH) |
| c2 cell 5 (P001) | 764 | 13 C#, 8 Eb | C# in A or A7 bars; Eb in the planned `Eb` bar of the verse (bII) |
| c2 cell 6 (P001) | 629 | 18 C# | 17 in A or A7 bars; 1 MELODY C#5, bar 44 beat 3.5, eighth note, resolving to D5 on beat 4 over the final Dm (leading tone) |
| c1 cell 3 (B03) | 772 | 13 C# | all in A or A7 bars |

All are planned chord tones (harmonic-minor dominant, Neapolitan bII), except one leading-tone neighbour. A
pitch-in-scale metric that counts against D natural minor would mark all of them as off-scale.

## 5. Consequence for metrics

- `harmony.scale_alignment`, `harmony.chromaticism` and `song.melody_in_scale_time` use the declared key's scale.
  So do the key reports (`key_report.mode_agrees`, the E57 mode-miss count) and `tension.key_distance`.
  - Each of these scores the E57 case and the CLI's planned C#/Eb the same way, as off-scale.
  - They cannot tell an engine defect from an intended chromatic chord tone.
- The notes-only key estimate has a second, separate weakness: it picks D major on third-poor D-minor material (A0,
  FB-029).
- Use in the paired comparison:
  - Treat off-scale counts as descriptive only, never as error rates.
  - Read them against the chord map: off-scale notes that are chord tones of a planned chord should be split out.
  - Compare songs only from builds on the same side of MG-1108 (`9c14817f0`) when `ambient_texture` sounds in a minor key.
