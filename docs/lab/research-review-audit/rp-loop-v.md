# Study protocols, safeguards and design fixes: what is written, what is missing

Ledger and code read at origin/main 4ed0625108 (2026-12-22), by reading only. Run here: the paired-row checker's own
tests, and small counting scripts over number and status fields of recorded `cells.jsonl` files. No product program,
build or model call. One line per item is in `rp-loop-v.tsv`.

| Result | Items |
|---|---|
| met | RP-296, RP-451, RP-674, RP-683 |
| covered | RP-297, RP-298, RP-426 (parked by the owner with the 400 USD study), RP-312 (MG-1812, pending) |
| duplicate | RP-299 (RP-203), RP-483 (RP-511, RP-333, RP-539, RP-581), RP-572 (RP-333) |
| not-worth-it | RP-404, RP-408, RP-465 |
| owner | RP-346 |

**The shared answer.** The rules for the next paid study are written in design v7.1. Nothing is registered, sealed or
built. The owner held the study on 2026-12-11, and the experiments ended on 2026-12-12 (deviations item 66).

## Real gaps

1. **The ledger says runs were not done that were done.** Registered results of E02, E04, E11, E14, E17, E41, E47 and
   E59 are on main since 2026-12-12 (`docs/lab/engineering/rounds/round6/results/E-NN/`; the manifests say mode
   `registered`, build `3190b5597`). MG-783, MG-770, MG-782, MG-777, MG-785, MG-798, MG-803 and MG-815 are still
   pending. Their residual ids say so in words, for example MG-3411 ("E41 census of record not run") and MG-3388 for
   E04. Someone could rerun finished work. E51 (MG-808) was recorded as passed on 2026-12-22. This is a task for the lead:
   compare each result with its acceptance, then record it or correct the note. E14 gave "not estimable", which the
   acceptance allows. Whether each feature's own test passes was not checked.
2. **A promised limit of E02 is missing from the papers.** `docs/lab/paper/v2/deviation-log.md:34` says the result states
   that `FOLLOW HARMONY` is in 22 of the 24 songs and was not removed. No E02 result file, manuscript or technical report
   says it. Patches V-P2 and V-P3. The frozen result files stay as they are.
3. **If the held study starts:** the outage and pacing scripts, the safeguard fixtures (v7.1 section 21) and a
   stated-form table per brief do not exist yet. No task now.

No engineering code task and no offline run is asked for.

## Post hoc counts from recorded cells

The totals per line were known before the definitions were written. Claude Opus 5.5, 30 development briefs. The only
outcome is whether the validator accepted the plan. Intervals are 90%, from resampling the briefs.

1. **Drift (RP-346).** The same single-plan request was accepted 59, 43 and 60 times out of 300, in lines about a day
   apart in all (RP-031 D, R-5, RR-4; label shuffle inside each brief, p = 0.10). R-5 is 0.053 below RP-031 D (0.003 to
   0.103), and RR-4 is back at the start (+0.003, -0.063 to 0.063). With one repair allowed, five lines over about two
   days gave 0.43 to 0.58 (p = 0.63). So there is no steady change, but one line can move by about 0.05. This does not
   test the hours inside one block.
2. **Effort (RP-408).** With one repair allowed: low 6 of 30, medium 57 of 120, high 17 of 30. Low minus medium -0.275
   (-0.392 to -0.150); high minus medium +0.092 (-0.058 to 0.242). With the checker tool, high minus medium was -0.100
   (-0.300 to 0.100) at 6 calls and -0.033 (-0.100 to 0.000) at 12. Low and high always ran after medium, so time and
   effort are mixed.
3. **Cost (RP-297).** T1, RR-1 and P3 added together, 240 songs per arm, described only: plan-only cost 0.218 USD per
   accepted plan and tools 0.417. Refused plans took 52% of the plan-only money and 19% of the tools money. Refused
   plans cost more than accepted ones in both arms, so an arm that fails did not spend less here. The equal-cost
   comparison is in `rp-loop-t.md`, result 1b.

## Paper patches

Each old text occurs once in its file. The manuscript has no wrong sentence in this group; these are additions.

- **V-P1**, `manuscript.md`, limitation 4. Old: "and it applies to every arm comparison in Slot G (rulings §190)."
  New: the same words, then "A later look at three lines that sent the same single-plan requests over about a day found
  no steady change (59, 43 and 60 of 300 plans accepted), but one line was lower than the others by about 0.05. It was
  done after the results were known and does not test the hours inside one block."
- **V-P2**, `manuscript.md:1129`. Old: "14 of 24 do. Plans written in an agent session". New: "14 of 24 do.
  `FOLLOW HARMONY` is in 22 of the 24 plans and was never removed, so the result says nothing about it. Plans written
  in an agent session".
- **V-P3**, `technical-report.md:1505`. Old: "14 of 24 full plans score above it; fixture plans;". New: "14 of 24 full
  plans score above it; `FOLLOW HARMONY` is in 22 of 24 plans and was not removed, so nothing is shown about it; fixture
  plans;".

## For the owner

Should the held study also run local Qwen as a free, separately labelled side table (RP-346)? The bench limit of 12 also
waits for the owner, inside MG-1812.

## Not checked

- No study script, harness or product test was run, except the paired-row checker's own.
- E63: not_run, holdout_sealed.
- The two equivalence results (RP-674) were read from their logs, not run again.
- Full songs have no medium-effort arm at the old limit, so their token stops cannot be split by effort.
- **Exposure to log.** While counting, I saw request length and time figures of old plan calls. Design v7.1 section 21
  wants that profile taken after the lock by someone who did not write the design. The figures are not given here. The
  design is on hold and not locked. Many rows in RP-031 D hold about 1 ms because they were copied forward, so the
  person who builds the profile must drop them.

Search words in the engineering ledger: 400 USD, loop limit, tool iteration, elapsed or remaining time, prefix
equivalence, rate-limit header, stop reason, refusal, overlap audit, seed commitment, paired row, declared context, base
plan, interleave, multiverse, best of n, counterfactual, monophonic, anytime, and each entry id of RP-404 and RP-451.
