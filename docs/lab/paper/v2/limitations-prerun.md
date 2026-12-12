# Limitations known before the experiment runs of record (research lead, 2026-12-06)

Written before any experiment run of record. No registered result exists or was seen. This file lists the limitations that the frozen entries, the v2 decision rules and the MG-769 readiness review already fix, so that section 7.3 of `sections-5-7-draft.md` states them whatever the results are. It adds no rule, outcome branch or grade, and it changes no frozen file. At fill time each row becomes one sentence in 7.3, next to the existing placeholder branches there.

Sources: `decision-rules.md` (frozen by sha256 in the RP-184 status record), `narrative-plan.md` section 6, `docs/lab/agents/readiness/mg-769-readiness.md` section B, and the pre-run rows of `deviation-log.md`.

## 1. Limitations fixed by design (true for every outcome)

| # | Limitation | Where it is fixed | Sentence for 7.3 (wording at fill time may only add the run's numbers) |
|---|---|---|---|
| L1 | Model evidence comes only from recorded LLM output (recorded versions, prompts and dates). Offline engine results are mechanism results, not model results. | 7.3 draft text; entries' arm definitions | Already in 7.3. |
| L2 | No listening, ratings or participants. Metrics are diagnostics, not quality judgements. | Constitution; owner decision on participant studies | Already in 7.3. |
| L3 | One machine and one evidence build. | 7.3 draft text; `reproduction-plan.md` | Already in 7.3. Add: "The run of record is on Windows. Reproduction on a second Windows host (Track A) and on Linux at the same commit (Track B) is reported separately under `reproduction-rules.md`, in the scope observed." |
| L4 | The independent unit is the song or brief. Seeds, retries and repairs are nested within it. | Every entry's unit field | "Effective sample sizes count songs or briefs, not seeds or attempts." |
| L5 | Under the v2 rules only contrast entries with a claim family can strengthen a reason, and only C04 can rise as a claim. | `decision-rules.md` G-1, O-1..O-6; 7.1 | Already in 7.1. |

## 2. Limitations already known for named entries

| # | Entry | Limitation | Basis | How it is reported |
|---|---|---|---|---|
| L6 | E39 (M-2) | E39 covers 8 of the 17 primaries (E02, E10, E17, E29, E31, E43, E47, E50). The other 9 (E03, E04, E05, E06, E08, E32, E52, E59, E63) have no robustness label and count as `mixed` by rule. A source run made without its raw table is also `mixed`. | M-2; C13 mapping (816099b9c); amendment (h) | Name the 9 primaries and say this is a coverage default, not evidence of fragility. The 7.3 branch "[E39 shows fragile primaries]" applies only to primaries E39 actually labelled fragile. |
| L7 | E43 | Frozen n = 12 holdout songs. Power at d 0.8 is 0.67 at the family level and 0.28 at the round level. | E43 entry text; readiness row | A null is "not distinguished at the stated MDE", never equivalence. |
| L8 | E43, stratum M | MG-894 changed realised velocities, so stratum M (24 R6-004 songs) is `not_estimable: level_set_mismatch` on the evidence build. Stratum H, the primary, is unaffected. | Pre-run row 823a0e35f | Report as a registered outcome of the secondary stratum. |
| L9 | E29 | Most engines do not depend on the seed, so many pairs may tie. The pre-run seed-sensitivity census reports k. The stated power is not assumed. | Readiness row; MG-682 census (2 of the development songs seed-sensitive) | Report the tie count and the effective n beside the estimate. |
| L10 | E31 | Arms B and C are identical by construction, so the primary is `not_estimable`. | Deviation-log row (E04/E31/E32), 2026-12-06 | Report as `not_estimable` by construction, never as a null. |
| L11 | E44 | 480 realisations in 24 song clusters (owner decision). The engine families are fixed by the contract, not by results. Cells kept on the declared engine are counted. | Pre-run rows 823a0e35f, 7a59f341a | Report distinct realisations and kept-declared cells per family; correlations are clustered by song. Contrast cells that fall back at run time (for example `af_ground_bass` on sections under 5 bars) are counted, duplicate realisations are reported, and a labelled sensitivity drops them (pre-run row 2026-12-07). |
| L12 | E17 | The MG-766-off comparison is not computed (no off mode); its basis is a static plan scan. Transition variants are exploratory by owner decision. | Pre-run row 75cad296a; deviation-log row 32 | State "not computed", never "no difference". |
| L13 | E02 | FOLLOW HARMONY is not ablated. The flat arm has a floor. | E02 entry; readiness row 34 | A null is read at the stated MDE (d 0.55). |
| L14 | E51 | Two known development-set defects (MG-877 FR-018) remain if amendment (f) stays deferred. | Readiness row; PM disposition f374b0a1a | Report as a limitation of the checker's development set. |
| L15 | E52 | The `as` arm is not run (MG-876 deferred by the owner). | Deviation-log row 33 | Name the excluded arm. |
| L16 | C20 | No confirmatory primary bears on C20. It rests on checks, censuses and design properties only. | `narrative-plan.md` section 2 | Say so where C20 is discussed. |
| L17 | C04 | No experiment entry measures agent effectiveness at matched budget. E47 tests a deterministic located check. | `narrative-plan.md` section 4 | C04 stays an open question; cycle 7 priority 2. |

## 3. Limitations that depend on the run and are only placeholders now

These are not stated as facts until the run produces them. They already have branches or placeholders in sections 5-7.

- E26 rerun differences (M-3): `{{E26.result.differing_file_count}}`.
- Logged deviations other than path renames (M-4): each makes its entry's reading "holds", and 7.3 names them.
- Technical failures and truncations per entry: counted separately from outcomes (ITT where the entry registered it).
- Any run blocker still open at the run of record (MG-890/894/895/897, C13 raw tables, C14): the affected entry is reported as `not_run` with the reason, never dropped.

## 4. What this file does not do

- It does not choose results, change a grade or add an outcome branch.
- It does not edit `sections-5-7-draft.md` or any frozen file. At fill time, rows L3, L4 and L6-L17 are added to 7.3 as listed. If a row turns out not to apply (for example a run blocker was resolved differently), the change is logged in `deviation-log.md` with its reason.
