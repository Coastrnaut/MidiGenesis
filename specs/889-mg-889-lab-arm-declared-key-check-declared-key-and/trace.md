# Trace: P001 declared key versus the realised notes (MG-889 T008)

Run 2026-12-06 on the slot-2 Release build (branch feat/mg-887-893-amend1206b), offline:
`midigenesis_ws studio lab arm --arm <A0|A1|A2> --prompt "<P001 text>" --prompt-id P001 --genre-hint ambient --tempo-hint 66 --seed 2026 --key-report --json`
(P001 text and hints from docs/lab/engineering/protocol/prompts/tuning.json). Each run twice: byte-identical (also
pinned by cli.r6_lab_arm_key_report). Arms (src/evolution/comparative_benchmark.cpp `generateArmImpl`): A0 composes
directly from the plan's request; A2 realises the plan through MGL (`viaMgl`); A1 is A2 plus refinement.

| arm | declared | stored | notes-only estimate | runner-up | margin | mode / tonic agree | pitch-class shares (>= 0.5%) | SMF sha256 |
|---|---|---|---|---|---|---|---|---|
| A0 | D minor | D minor | D major (score 0.8248) | D minor (0.7589) | 0.0658 | False / True | C 0.5%, D 48.4%, E 2.1%, F 2.3%, G 2.1%, A 41.6%, A# 2.8% | 74893eac3ccfa382 |
| A1 | D minor | D minor | D major (score 0.8452) | D minor (0.7659) | 0.0793 | False / True | C 1.7%, D 43.6%, E 1.6%, F 5.9%, F# 7.4%, G 2.2%, A 36.0%, A# 1.6% | 9c057080e620b2f1 |
| A2 | D minor | D minor | D major (score 0.8471) | D minor (0.7641) | 0.0830 | False / True | C 1.7%, D 43.3%, E 1.6%, F 5.9%, F# 7.9%, G 2.2%, A 35.8%, A# 1.6% | 6346285fddd1f41f |

## Verdict

Both causes occur, on different arms; neither is refinement.

1. **A1 and A2: realisation through MGL changes the mode (cause "other": the plan-to-MGL path, not refinement).** A2
   (no refinement) already sounds F# (about 7.9%) above F (5.9%); A1 (A2 plus refinement) has almost the same
   histogram (F# 7.4%, F 5.9%). The constraint set and the stored key both say D minor, so the major third enters
   while the plan is realised through MGL (`viaMgl`). Refinement (possible cause (a)) adds no F#: A1 and A2 differ by
   under 0.5 percentage points on F#.
2. **A0: the notes-only estimator picks D major on minor-consistent notes (cause (b)).** A0 has no F# at all (0%) and
   F at 2.3%, so its notes are D minor (or modally neutral), but about 90% of the duration is D and A (tonic and
   fifth). The MG-736 notes-only estimate (Krumhansl-Kessler, Pearson, duration input) ranks D major first with a margin
   of 0.066 over D minor: with the third almost absent the estimate is decided by the weak degrees, not by the mode.
   So the E57 "mode miss" count for A0-like material overstates realisation misses.

## Routing (proposed follow-up ids, for the lead)

- **Product (realisation):** "MGL realisation of a minor-key plan keeps the declared mode" - trace where `viaMgl`
  introduces the raised third for P001 seed 2026 and fix it; acceptance: A1/A2 histograms for P001 show F# below 1%
  (or the raised degree only where the plan asks for it), with this trace as the before.
- **MG-736 estimator follow-up:** "notes-only estimate on third-poor material" - report `tied`/`undecided` (or prefer
  the declared mode) when the third degrees carry less than a stated share; acceptance: A0 P001 is no longer counted as
  a mode miss, and MG-736's fixtures keep their verdicts.

No id is created here (ids are assigned by the lead in the amendment window).
