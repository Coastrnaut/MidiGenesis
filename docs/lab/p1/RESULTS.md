# Pilot P1a results: the product's AI song flow on the "Lantern Hours" briefs

Research lead, 2026-12-03. Plan: [the P1a plan](../paper/experiments.md#merged-from-docslabp1planmd-rp-223-wave-1-2026-12-10). These are research runs of the existing harness
(`real_validation aisong`, scratch copy of the binary), with no product changes. MIDI and WAV renders are in
`out/p1-2026-12-03/export/` (gitignored). They were exported with [extract.py](extract.py): head revision of `main`,
then `.mgproj`, then CLI `midi-export`.

Nobody has listened yet. All numbers below are guards, not quality judgements.

## Qwen (qwen/qwen3.8-27b, LM Studio, local, 0 USD)

| run | plan | bars / tracks | provider calls | wall (s) | output tokens (reasoning) | role proposals applied | tool calls |
|---|---|---|---|---|---|---|---|
| Q1 Ignition | **refused**: `mgl.sem.duplicate_name` ×7 (lines 9-16), after 1 repair turn | - | 2 | 530 | 35,221 (33,109) | - | - |
| Q2 Long Watch | ok | 90 bars / 4 | 10 | 656 | 42,136 (40,493) | 4 of 4 | 0 |
| Q3 Squall Line | **refused**: `mgl.arr.too_many_tracks` (no free MIDI channel), after 1 repair turn | - | 2 | 866 | 59,920 (56,566) | - | - |
| Q4 First Light | ok (no repair) | 85 bars / 5 | 9 | 303 | 19,095 (18,116) | 2 of 2 | 0 |

When the plan was refused there was no offline fallback, so nothing silent happened. The harness reports `refused`.

### Guards on the two songs (same as P0)

| guard | Q2 Long Watch | Q4 First Light | P0 band |
|---|---|---|---|
| tempo vs brief | **120** (brief 92) | **120** (brief 84) | as briefed |
| length | 90 bars = 180 s (target 180) | 85 bars = 170 s (target 170) | ±10% |
| hard gate | pass | **fail** (analyze gives no reason, see EP-21) | pass |
| register collisions | **0.39** | **0.21** | ≤ 0.20 |
| lead strong-beat chord tones (fit.py) | 0.76 (LEAD) | 1.00 (FLUTE), 1.00 (SAW) | ≥ 0.90 |
| merged-lead stepwise | **0.995** | **0.11** | 0.60-0.75 |
| merged-lead interval entropy | **0.38** | 0.80 | ≥ 0.50 |
| merged-lead range | 69..74 (5 semitones) | **36..96** (SAW), 60..96 (FLUTE) | about 1-1.5 octaves |
| motif recurrence (merged lead) | 0.98 (one 2-bar figure looped for 90 bars) | 0.06 (no hook) | hook repeats in every chorus |
| bass track | **none** | **none** | yes |

### What the plans show (MGL written by Qwen, kept in the workspace)
- **Q2:**
  - Harmony B is written `G#m | A | Bm | Bm` where the brief's VI-VII-i-i in B minor is `G | A | Bm | Bm`: a wrong chord.
  - The hook is a 2-bar THEME (4+3 notes), looped verbatim under every section, including over harmony B. This
    explains the 0.995 stepwise and the 0.98 recurrence.
  - The outro is a single 30-bar section that pads the length.
  - There is no bass. The brushed drums became `drums_rock`.
  - The held final B4 is done with a `PATCH`, which is a good idea.
- **Q4:**
  - The form follows the brief: piano verses, string and saw choruses, and the bVI-bVII-I cadence (`Eb | F | G`)
    in the outro.
  - There is no hook THEME. The leads are `contour_arch` / `contour_wave` with no REGISTER, so they take the LEAD
    role's default 36..96 range. That gives stepwise 0.04-0.14, which is the P0 lesson "always set REGISTER".
  - There is no bass.
- **Both:**
  - The section names are the product's skeleton names (VERSE2, CHORUS3 ...).
  - Every role ran (6 roles, 8 provider calls), but no role used a tool (0 calls, same as MG-607). The role
    proposals that were applied did not fix any of the problems above.

## Findings

1. **F-P1-1, the tempo in the brief is overridden (most important).**
   - The plan prompt is the prose brief plus structured lines from `planBriefText`
     (src/orchestration/plan_editing.cpp:427). With no structured tempo it writes the default `Tempo: 120 BPM`.
   - The model followed that line over the prose ("at 92 BPM"), and so did the length arithmetic.
   - The key was right in both songs.
   - In the Studio a person can set the tempo in the plan editor, but a prose brief, the CLI/harness and Claude
     Code over MCP get 120.
   - The harness `aisong` has no `--tempo` option.
2. **F-P1-2, half the Qwen plans fail deterministic checks after their single repair turn.** Duplicate names and
   channel exhaustion are both S1.5 lint classes from P0. The refused MGL text is not kept anywhere (only codes and
   line numbers), so a refused plan cannot be studied or repaired by hand.
3. **F-P1-3, Qwen spends 94% of its output on reasoning.** Planning takes 4-14 minutes per song. The plan stage
   would benefit from a reasoning budget or no-think mode, or from Qwen editing a skeleton instead of writing the
   plan from scratch.
4. **F-P1-4, the product flow does not apply the P0 craft rules.**
   - No bass track.
   - No REGISTER on leads.
   - The hook is a short loop, or there is none.
   - One 30-bar section is used as padding.
   - The critic roles neither caught nor fixed any of this, and used no tools.

   This is the baseline that the prompt kit (EP-23) and lint (EP-24) are meant to move.
5. **Length works** when the tempo is consistent: both songs hit the target seconds at the tempo they used. MG-607's
   20-30-bar problem did not appear.

## Proposals for engineering (backlog until the owner starts the next round)
- **EP-25, take the tempo and the other structured fields from the prose brief, or leave them out when unset.**
  - Parse "N BPM", the key and the meter from the prompt into the brief, as the key apparently already is.
  - Never emit a default `Tempo: 120 BPM` line that contradicts the prose.
  - Add `--tempo` to the harness `aisong`.
  - Acceptance: the four P1 briefs produce plans at 116/92/124/84 BPM with no person input.
- **EP-26, keep refused plan text.** Store the refused MGL as a local blob next to its reasons, with the same
  retention as other drafts. This allows research and a manual repair.
  - Acceptance: a refused aisong run's workspace holds the MGL text that the reason line numbers point into.
- **Supports EP-24 (plan lint before compile)** with two more cases: duplicate names and the MIDI channel budget (at
  most 15 melodic tracks without CHANNEL). The lint report should be fed into the repair turn.
- **Supports EP-23 (prompt kit)**: the plan prompt must ask for a bass track, REGISTER on every melodic track, a hook
  THEME as long as its loop, and section lengths of 8-16 bars rather than one long pad.

## Claude runs (C1, C2), 2026-12-03, after the EP-25 fix (08892d1e)
- Harness: a copy of `mg_qt_tests.exe real_validation aisong` (built 23:32:46 with the fix, sha256 `89022c13…`),
  run with `--provider claude --effort medium` and the shared `--spend-file`.
- Cap: `--cap 63.741685`, which is the spend.jsonl total of 62.241685 at run time plus the approved 1.50.
- The key was passed as a file path only.
- **Spend: 0.682152 + 0.529744 = 1.211896 USD of the 1.50 approved**, with 0 cap refusals and 0 uncertain requests.
  The skip rule (C2 only if C1 costs no more than 0.95) did not trigger.

### Runs

| run | plan | bars / tracks | requests | wall (s) | input / output tokens | role tool calls | proposals applied | USD |
|---|---|---|---|---|---|---|---|---|
| C1 Ignition | ok, first attempt, 0 repairs | 96 / 9 | 22 (21 ok) | 125 | 112,278 / 11,652 | 31 | 0 (none staged) | 0.682 |
| C2 First Light | ok, first attempt, 0 repairs | 60 / 6 | 21 (21 ok) | 73 | 98,481 / 6,791 | 36 | 1 of 1 | 0.530 |

### Guards (same as P0 and the Qwen runs above)

| guard | C1 Ignition | C2 First Light | P0 band |
|---|---|---|---|
| tempo vs brief | **116** (brief 116) | **84** (brief 84) | as briefed |
| length | 96 bars = 199 s (target 200) | 60 bars = 171 s (target 170) | ±10% |
| hard gate | pass | pass | pass |
| register collisions | 0.23 | **0.35** | ≤ 0.20 |
| lead strong-beat chord tones | HOOKLEAD 0.83, VERSELEAD 1.00 | FLUTE 1.00, SAW 1.00 | ≥ 0.90 |
| merged-lead stepwise | **0.44** | **0.23** | 0.60-0.75 |
| merged-lead interval entropy | 0.76 | 0.83 | ≥ 0.50 |
| lead range | 62..78 | FLUTE 67..86, SAW 62..79 | about 1-1.5 octaves |
| hook | 4-bar THEME (19 notes, length = 4 bars), in every chorus | none (engine leads) | hook repeats in every chorus |
| bass | yes, D1..D3 | yes, G1..G2 | yes |

### What the plans show
**C1 (Claude):**
- It follows the brief's structure closely:
  - verses on I-V-vi-IV with a four-on-the-floor written as a drum THEME;
  - choruses on I-V-bVI-bVII with `drums_rock`;
  - a bridge, and a bVI-bVII-I outro cadence.
- It sets REGISTER on every melodic track and uses a whole-mix layout:
  - bass D1..D3;
  - pad D3..A4;
  - poly A3..D5;
  - lead G4..G5;
  - arpeggio D5..D6.
- **The hook is written by the model**:
  - it is four bars long and enters only in the choruses;
  - it includes Bb4, C5 and F5, which suit the bVI and bVII chords;
  - its strong-beat fit of 0.83 is just under the 0.9 band.
- It splits verses and choruses into separate 8-bar sections (V1, V2, C1, C2 ...) instead of 16-bar sections.

**C2 (Claude):**
- It has the requested instrumentation and cadence:
  - piano throughout;
  - a flute in the verses;
  - strings and a saw lead in the choruses;
  - bass and drums;
  - an outro ending IV-bVI-bVII-I.
- There is no hook THEME. Both leads are contour engines, which gives stepwise 0.23 and range usage 1.0.
- The pad has no REGISTER (36..81), which likely drives the 0.35 collision value.

**Roles:**
- Both runs used the tools on every role (6 roles; `song_notes`, `song_metrics`, `song_sections` and others).
- C1's critics staged **no** proposals. C2 applied one.
- As with Qwen, the role stage did not fix the measured problems (low stepwise, collisions, a missing hook in C2).

### Claude vs Qwen on the same briefs (exploratory, 1 run each, Qwen runs were before the EP-25 fix)

| | Qwen Q1-Q4 | Claude C1, C2 |
|---|---|---|
| plans accepted | 2 of 4 (2 refused after a repair) | 2 of 2, first attempt |
| tempo as briefed | 0 of 2 (all 120, the EP-25 defect) | 2 of 2 (after the fix) |
| bass track | 0 of 2 | 2 of 2 |
| REGISTER on leads | no | yes |
| model-written hook | 2-bar loop (Q2), none (Q4) | 4-bar chorus hook (C1), none (C2) |
| role tool calls | 0 | 31, 36 |
| wall time per song | 5-14 min | 1-2 min |
| cost | 0 USD (local) | 0.53-0.68 USD |

This is not a controlled comparison:
- There is one run per cell, and the tempo bug confounds it.
- The Qwen runs are being repeated on the fixed build (P1a-Q2 below).
- The findings point the same way as MG-607 and MG-375: Claude plans are more complete, and Qwen spends its budget on
  reasoning and uses no tools.

### Next
- Repeat Q1-Q4 on the fixed build (0 USD, LM Studio) so that both providers face the same brief text.
- P1b, after EP-23 (prompt kit) and EP-24 (lint), would measure whether a hook THEME and REGISTER on every melodic
  track become standard. Any new Claude spend needs a new owner cap; 0.29 USD of the P1 approval remains unused.

> 2026-12-05: `out/p1-2026-12-03/` (the exported MIDI and renders of this paid pilot) was deleted by owner decision
> (disk cleanup). The committed results, hashes and run records stand; re-exporting needs the recorded workspaces, and
> no new paid run is made to replace them.
