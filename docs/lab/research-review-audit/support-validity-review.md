# Validity review of the registered entries recorded as support

Made 2026-12-12 by a research agent, **after the results were known**. It changes no frozen record, registered outcome,
Holm value or claim grade. It only says how much each recorded support can carry, and which paper sentences say more than
was measured.

Scope: the 17 entries other than E04 whose `result.json` says `support` under `MidiGenesis-out/rc1/offline`
(E39 from `E39-r3`, all others from `<entry>-r2`). Code and registered texts were read at the frozen commit 3190b5597.
Numbers marked "recomputed" were derived again from the stored cases.

Grades:

- **informative**: the outcome could have gone the other way and the paper sentence matches what was measured.
- **informative but narrow**: the same, but only for the smaller statement given.
- **true by construction**: the outcome could not have differed, or the registration itself declares it a design property.
- **could not determine**: something needed is missing.

## Summary

| Entry | Weight, reason | Grade | What the result carries, or why it is narrow |
|---|---|---|---|
| E02 | contrast, C02-R1 | informative but narrow | Full plans score above a control that can only score 0; 14 of 24 briefs do |
| E05 | contrast, C05-R2 | informative but narrow | 12 named single-edit fault classes are refused; not a general false-pass rate |
| E06 | contrast, C07-R3 | informative but narrow | One-note edits beside a region lock on one track are not refused |

## Entries

### E02: plan elements and section adherence (C02-R1)

Recorded: difference 0.5 [0.25, 0.5], p 6.10e-5, n = 24. Recomputed and matched.

- **The contrary result was not possible.** The flat plan drops its SECTION blocks, so all 120 flat realisations have
  exactly one segment, while no brief asks for fewer than three sections. The flat arm scores 0.0 for all 24 briefs. The
  test therefore asks only whether the full arm ever scores above 0.
- **The null result was possible.** With fewer than five scoring briefs the test fails. 14 of 24 score above 0 (8 at 0.5,
  6 at 1.0) and 10 stay at 0; p = 2^-14 = 6.10e-5 follows from that count alone.
- **Added check (not registered).** Scored against other briefs' targets, the full arm averages 0.084; against its own it
  averages 0.417. The full score is therefore specific to the brief and not an effect of having many segments.
- **Independence.** The segmentation reads notes only (`src/analysis/structure_adherence.cpp:277-413`) and the ablation
  edits the plan (`src/mgl/plan_rewrite.cpp:259-266`). The 24 briefs are separate units. The five seeds give the same
  segment count within a brief, so they add nothing.
- **Other elements.** Removing register gives 24 zero differences. Removing THEME gives 7 positive, 1 negative and an
  interval that includes 0.
- **Wording.** The consequence speaks of plan elements "as written by the recorded Claude version". Those recorded plans
  were absent and not estimable; the 24 plans measured were written in an agent session as fixtures.

Narrow claim: in these 24 fixture plans, section blocks produce section changes that can be found in the notes, and the
result meets the brief's section target at least partly in 14 of 24 cases.

### E05: validator false passes (C05-R2)

Recorded: 0 of 600 false passes, p 4.31e-14 against 0.05; 0 of 300 false rejects. Recomputed.

- **It could have failed.** A missing check would pass a whole class of 50 items. The 300 valid items are a working control
  in the other direction. Labels come from separate text edits, not from the validator (`tools/evidence/entries/e05.cpp:171-325`).
- **The units are not independent.** By sha256 the 600 invalid items are 471 distinct texts (p 3.2e-11 at that n). They
  fall into 12 classes that each go one way through one code path. With the class as unit, 0 of 12 gives .95^12 = 0.54.
  The p value describes the generated set and not faults in general.
- **The classes match the checks.** Each class targets an error the parser or validator has a named check for.
- **33 of the 50 `bad_meter` items were refused by an internal failure** ("Rational: zero denominator",
  `studio.internal`) and not by a validation message. The registered rule counts "not passed" (`e05.cpp:629, 749`), so they
  are correct refusals under it. If they were not counted as refusals, the rate would be 33 of 600 (5.5%) and support would
  fail. The paper should name this.

Narrow claim: the validator refuses every tested item of 12 named single-edit fault classes, one of them partly through an
internal error.

### E06: false refusals beside a lock (C07-R3)

Recorded: 0 of 300 disjoint edits refused, p 1.87e-14 against 0.10. Recomputed: 300 committed, own change present in all.

- **It could have failed, and the design shows it.** 230 of the 300 edits touch the lock boundary exactly and 63 more lie
  within a beat, so an off-by-one or closed-interval lock test would have refused most of them. The opposite control is
  present: 60 of 60 overlapping edits were refused with `ws.service.locked`.
- **Independence.** The expected decision is fixed in `cases.json` before the run; the product's check is separate code
  (`src/core/region_locks.cpp:211-250`). 298 of 300 cases are distinct, spread over 24 songs.
- **Scope.** Every edit changes exactly one note. No section, whole-track or chord lock, no insertion or deletion and no
  multi-note edit was tested. The code is deterministic, so p describes this case set.

Narrow claim: one-note changes next to a region lock are committed, and overlapping ones refused, in the tested cases.
