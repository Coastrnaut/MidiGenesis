# Paper v2 narrative plan (fixed before registered results)

Research lead, 2026-12-06 (EST), under owner-approved steering 60c2814eb (section 8).

Fixed before any Round 6 run of record. No registered result exists or was seen when this was written. This plan chooses the paper's main line and the claims it is told through. It does not choose results. After the runs, the text of each branch below is filled in only by the frozen v2 rules (`decision-rules.md`) and the entries' own "Back to the paper if ..." fields. A focus claim whose evidence comes back null, contrary, not_estimable or not_run stays in the narrative and is reported as such. No claim is promoted to or dropped from the main line because of significance.

## 1. The line of the paper

MidiGenesis is a hybrid architecture. A general-purpose LLM does not write notes. It writes an explicit, validated plan (MGL). Deterministic procedural engines realise the plan. Tools and validators return facts and enforce explicit rules. A bounded, located revision loop repairs what a sound check names. Symbolic metrics serve as diagnostics, not as quality scores. The whole offline path is pinned and recorded so others can re-execute and inspect it.

The paper asks, step by step along that pipeline, what the literature and the Round 6 evidence support. It is a computational paper: no listening, no ratings, no participants, and no claim of aesthetic superiority or creativity.

| Pipeline step | Focus claim | What the claim says (current outline wording, condensed) |
|---|---|---|
| Plan instead of direct notes | C01 | For general LLMs without music training, an explicit validated plan realised deterministically should satisfy explicit constraints better than direct note writing, mainly on structural bookkeeping. The prose-to-plan translation is lossy and must be inspectable. |
| Upper structural layer | C02 | An explicit upper layer (form, motifs, boundaries) goes with better measured structural control than flat generation. The evidence is few, unreplicated studies, and the measures are not perceptually validated. |
| Tools and validators | C05 | Tools that return facts and validators that enforce explicit rules go with fewer hallucinated facts and fewer rule-breaking edits, and their traces allow coarse failure classification. |
| Bounded located revision | C06 | Given a sound deterministic check the reviser cannot edit, a bounded loop can raise satisfaction of the checked constraints. The gain depends on the model, resampling is a strong baseline, and nothing is shown about musical quality. |
| Metrics as diagnostics | C13 | Symbolic metrics are construct-specific diagnostics, interpretable only against matched references, exploitable under optimisation, and carry seed uncertainty. |
| Re-execution and inspection | C20 | Pinned artifacts and recorded evidence make the deterministic offline path re-executable and inspectable on the same machine and build. Anything wider is claimed only where observed. |

C04 (roles, plans and checks in one agent or several) is kept as an open question about whether the agents are actually effective. Section 4 covers it.

## 2. Round 6 evidence per focus claim

These are the entries whose frozen Index rows name a reason of a focus claim. Kinds are as frozen: contrast (a registered primary), check, census, reanalysis, by_construction. The primary family is given only for the 17 confirmatory primaries.

- **C01.**
  - Primaries: E52 (C01-R4, key-estimate accuracy), E63 (C01-R3, held-out non-inferiority of the parser-only route).
  - Checks: E42, E49, E65.
  - Re-analyses of the recorded X8 plans: E56, E57, E58. They describe recorded units already examined and move no claim.
  - E05 (primary for C05-R2) and E50 (primary for C05-R3) also name C01-R2.
- **C02.**
  - Primary: E02 (C02-R1, full plan vs flat ablation on form adherence).
  - Also bearing: E17 (primary for C17-R3; it names C02-R3, boundary cadence), E29, E50, E56, E57, E59, E65.
- **C05.**
  - Primaries: E05 (C05-R2, validator false passes), E50 (C05-R3, diagnostic information and one-turn repair, mechanical repairer).
  - By construction: E34, E35, E36.
  - Check: E48. Re-analysis: E56.
- **C06.**
  - Primary: E29 (C06-R1, located repair vs resampling).
  - Also bearing: E47 (C04-R3; names C06-R1 and C06-R4), E34, E36, E48, E50, E58.
- **C13.**
  - Primaries: E10 (C13-R3, exploitation under optimisation vs random search), E43 (C13-R1, response to planted levels on the holdout), E59 (C13-R1, composite vs trivial generators).
  - Checks and censuses: E09, E39, E41, E44, E51, E64. Re-analysis: E57.
- **C20.**
  - Checks and censuses: E01, E26, E39, E41, E46, E49.
  - Other entries that name C20: E02, E52, E58.
  - No confirmatory primary. C20 is supported only by checks, censuses and design properties, and the paper says so.

## 3. Reading rules fixed now

1. **Each focus reason is graded only by `decision-rules.md`**, including the modifiers:
   - M-2: the E39 label. A primary E39 cannot cover counts as `mixed` by rule.
   - M-3: E26 rerun identity.
   - M-4: logged deviations.
   The text says which modifier applied.
2. **Outcome categories are named as they are**, and each sentence carries one of them: support, null at the stated MDE (never equivalence unless the entry registered a margin), contrary, not_estimable, not_run, check, census, reanalysis, by_construction.
3. **Reanalysis and by_construction results describe; they never support.** E56-E58 describe recorded X8 units. E34-E36 and E60 state design properties.
4. **Literature and experiments stay apart.** Each reason's paragraph gives the literature count and the Round 6 experiment links separately. A study result that the frozen grading counts as a link is still labelled as an experiment.
5. **Six-reason target.** The paper reports how many reasons Round 6 actually moved. The six-reason target is not a publication condition, and no wording is adjusted to reach it.
6. **Low power is a limitation**, stated with the effective independent n and the MDE (for example E43 at n = 12, round-level power 0.28 at d 0.8). It never justifies a different reading.

## 4. C04 as an open question

The Round 6 primary bearing on C04 is E47 (C04-R3). It measures whether the deterministic critic locates planted faults above a random locator. It does not test whether role-based LLM agents compose better than a single agent, or than the procedural path alone.

The paper therefore keeps C04 as a question:
- the literature on role prompts, plans, external checks and declared scopes;
- E47 as evidence about a deterministic, located check, not about live agents;
- E06 (scope locks) for C04-R4's spatial-conflict scope.

It states plainly that no Round 6 entry measures agent effectiveness at matched budget. That is Round 7 priority 2 (`docs/lab/agents/steering/round7-research-design.md`).

## 5. The other 14 claims

C03 and C07-C12, C14-C19 stay in the assertion outline and the appendix with their reasons, grades and evidence links. They appear in the main text only where a focus step needs them:
- C07: edit safety (E06, E60) as part of the tool and validator step.
- C17: boundary cadence (E17) under C02.

Album evidence (C18: E31, E32) is secondary and scoped to its registered computational properties. E31's primary is not_estimable by construction (arms B and C are identical) and is reported as such.

## 6. Outcomes already known by rule (stated before the runs)

- **E39.** It covers 8 of the 17 primaries (E02, E10, E17, E29, E31, E43, E47, E50). The other 9 count as `mixed` under M-2 by rule. The paper names them and says this is a coverage default, not fragility.
- **E43.** Stratum M (24 R6-004 songs) reports not_estimable (level_set_mismatch) on the evidence build, because MG-894 changed the realised velocities. The primary, stratum H, is unaffected.
- **E29.** It is likely dominated by tied pairs, because most engines do not depend on the seed. The pre-run census reports k, and the stated power is not assumed.
- **E44.** It is 480 realisations in 24 song clusters (owner decision). It reports, per engine family, the distinct realisations and the cells kept declared.
- **E31.** Its primary is not_estimable by construction.
- **E51.** It reports the two known development-set defects as a limitation if amendment (f) stays deferred.

## 7. What may change after the runs

Only the following:
- result numbers;
- the grade each reason receives under the frozen rules;
- the sentences the entries' frozen "Back to the paper" fields prescribe;
- the reproduction outcome (`reproduction-plan.md`), within the scope observed.

The choice of focus claims, the pipeline order, the C04 framing and the reading rules above do not change. Any proposal to change them after results is logged in `deviation-log.md` with its reason, and the original text stays visible.
