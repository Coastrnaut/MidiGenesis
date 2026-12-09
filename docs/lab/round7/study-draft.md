# Round 7 study draft (research lead, 2026-12-06, NOT ACTIVATED)

This is a draft for the PM and the owner after Round 6 closes. It is not a preregistration, it activates nothing, and it creates no MG or RP id. It approves no spend and gives no access to the holdout. It expands `docs/lab/agents/steering/round7-research-design.md` (owner-approved direction 1C/3B/4B/5B/8C/12B) into study sketches with sample-size and cost alternatives.

It is fixed before any Round 6 result is seen, and Round 6 results never patch Round 6 registrations. After Round 6 closes, the sketches are revised only on these inputs: the Round 6 report, its negative findings, and the measured variance and cost from development pilots and RP-031. RP-031 is an exploratory pilot; it informs variance and cost only, never the choice of primaries.

## Common rules for every study

- **Units and data.** The independent unit is the brief (song studies) or the album (album study). Seeds, retries and repairs are nested within the unit and are never independent observations. New fixtures are used: briefs written by a separate agent session from a frozen brief grammar. Development briefs are kept apart from sealed evaluation briefs. No Round 6 holdout is reused for confirmatory work.
- **Primaries.** At most one primary per study, five across the round. Holm runs over the round's primaries only, with the family registry frozen before any outcome. Secondaries are descriptive.
- **Missing data.** Intention to treat: a failed or truncated cell scores as failing. Per-protocol results are reported beside it. Parse, compile, truncation and provider failures are counted separately.
- **Budget matching.** Exactly one resource-matching policy is fixed per study (calls, tokens, repairs or USD), with the others as sensitivity analyses. Consumed resources and the provider and model version are recorded per cell. No silent model switch.
- **Outcome measurement.** Outcomes are measured on realised notes by an independent checker (Section 3), never on declarations alone.
- **Pre-run work.** Development pilots run only on development briefs, and every inclusion rule is frozen before the evaluation data are used.
- **Scope.** No human participants, listening, ratings or claims about aesthetic quality.

## 1. Study sketches (priority order of the companion design)

| # | Question | Arms (within brief) | Primary | Unit | Main baseline/control |
|---|---|---|---|---|---|
| S1 | Plan-first vs direct notes | (a) LLM writes notes directly (ABC or note JSON), (b) LLM writes MGL, which the deterministic engines realise, (c) engines only from a parsed brief (no LLM) | Paired difference (b) minus (a) in the share of independently specified constraints met on realised notes, ITT | brief | (c) as a strong non-LLM baseline; equal repair allowance (1) per arm |
| S2 | Roles vs a single agent | (a) one generalist, (b) role-based coordinated agents, (c) the same roles, independent and serial | Cross-track constraint errors per song, (b) minus (a), matched on tokens | brief | (c) separates role count from coordination; budget matched |
| S3 | Tools vs no tools | (a) no tools, (b) facts supplied in the prompt, (c) interactive read-only tools | Located fault diagnosis on planted faults, (c) minus (a) | brief x planted fault (cluster = brief) | random and simple-heuristic locators; matched information where possible |
| S4 | Plan vs seed sensitivity | the same plan with N seeds; semantically different plans with the same seeds; engine-family stratum | Variance share of note-event distance attributable to plan vs seed (precision target, no test) | brief | seed-independent engines reported as their own stratum |
| S5 | Located repair vs resampling (the E29 follow-up) | located repair; best-of-N resampling at equal budget; no revision | Anytime AUC of independently checked constraints, repair minus resample | brief, screened as seed-sensitive on development data before evaluation | inclusion rule frozen before evaluation; tie rate reported; E29 is never replaced |

S6 (evaluator sensitivity and independence) is a measurement study for the independent oracle that S1-S5 use. It comes first in time and has no inferential primary. S7 (section-aware planning), S8 (album bible), S9 (reproduction) and S10 (edit safety) follow the companion design and are scheduled after S1-S5. S8 stays secondary.

## 2. Sample size alternatives (independent units = briefs)

Paired continuous outcome, one-sided test, power 0.80. The normal approximation plus the usual small-sample correction gives:

| Effect d | alpha 0.05 (study level) | alpha 0.01 (about the Holm first step for 5 primaries) |
|---|---|---|
| 0.8 | 11 briefs | 18 briefs |
| 0.5 | 26 briefs | 43 briefs |
| 0.3 | 70 briefs | 114 briefs |

Paired binary outcome (McNemar). Sample size depends on the discordant proportions p10 (only the treatment satisfies) and p01:

| p10 / p01 | alpha 0.05 | alpha 0.01 |
|---|---|---|
| 0.25 / 0.05 | 44 | 73 |
| 0.30 / 0.10 | 60 | 98 |
| 0.20 / 0.10 | 183 | 298 |

How to read the tables:
- These are planning numbers, not commitments. The final n per study is set from development-pilot variance after Round 6 closes, simulated with ties, brief clustering and the expected attrition.
- A study whose affordable n cannot reach its stated minimum meaningful effect becomes precision-only (an exploratory interval with a stated half-width), or it is deferred. It is never reported as confirmatory.
- If tie rates are high (Round 6 E29 suggests they are for seed-based contrasts), the McNemar rows apply, and the third row shows how fast n grows.

## 3. Independent evaluation (S6, before S1-S5)

- **Oracle.** A note-only constraint checker written from a frozen constraint specification, separate from the product's analysis code. It reads a standard MIDI event stream through its own parser. Reusing the Round 6 reference theory checker (R6-178) is allowed only where its scope covers the constraint, with the shared-spec limitation disclosed.
- **Validation.** The oracle is checked on constructed labels, planted perturbations and null cases before any study uses it. It reports precision, recall, false-flag rate and disagreement with the product checker.
- **No gaming.** Tested agents never see or call the oracle for held-out endpoints.

## 4. Cost alternatives

Costs are set per study as number of cells x calls per cell x measured cost per call. The measured cost per call comes from RP-031 (newest Opus) after it runs. Until then only the structure is fixed:

| Option | Scope | Briefs per study | LLM studies | Purpose |
|---|---|---|---|---|
| R7-min | S6 + S1 + S5 | 26 (d 0.5 at alpha 0.05) | S1, S5 | answer the two core architecture questions with one primary each |
| R7-core | S6 + S1-S5 | 43 (d 0.5 at alpha 0.01) | S1, S2, S3, S5 | the full priority set at the round-level alpha |
| R7-precision | S6 + S1-S5, exploratory | 15-20 | the same | intervals only, no confirmatory claims, lowest spend |

- Local Qwen arms run at no provider cost wherever the study allows; they are reported as a separate stratum and never pooled with Claude.
- Each option's USD figure is filled in once RP-031 has a measured cost per cell.
- Any spend needs a new owner cap. Round 6 caps do not carry over.

## 5. Engineering items this would need (proposals only, no ids)

- A direct-notes arm with its own validator (S1).
- Matched-budget accounting per agent and role (S2).
- A fault-planting harness with the oracle outside the agent's reach (S3, S6).
- Plan-variant generation with a recorded causal scope (S4).
- Best-of-N resampling at equal budget (S5).
- Linux support for the reproduction track: now before the freeze (owner direction 2026-12-06 late evening EST, "execute all of round 7 before running the freeze and experiments"; see `docs/lab/paper/v2/reproduction-plan.md`). The studies S1-S10 stay after the freeze.

## 6. Acceptance tests for activation (for the PM and the owner)

1. Each study has a frozen protocol giving: estimand, unit, primary, minimum meaningful effect, null, contrary and not_estimable branches, missing-data rule and budget-matching policy, all committed before any evaluation data are used.
2. The fixture generator and the brief grammar are frozen and hashed. The sealed evaluation briefs are written by a separate session and stored under custody.
3. The oracle (S6) passes its validation before any study scores outcomes with it.
4. Every cell records its model id, date, tokens, calls and cost. The cap stop and key rollover pass a mock dry run.
5. Power or precision is computed from development-pilot variance, not assumed.

## 7. Update 2026-12-08 (research lead, still NOT ACTIVATED)

This section adds inputs that arrived after the draft. It changes no sketch, creates no id and approves no spend.

- **Overlap with the registered paid supplement.** The supplement (`docs/lab/paper/v2/paid-supplement-draft.md`, row
  e4019d2be) already contrasts plan-first (C) with one-shot MGL (A), tool-grounded MGL (B) and matched-budget best-of-k
  (D), on the 30 development tuning prompts. It does not contrast direct notes, so S1 keeps its direct-notes arm.
  S5 keeps located repair, which the supplement does not test. S1, S2 and S5 are revised only after the supplement
  reports. The supplement's briefs are development briefs, so its results set variance and cost, never Round 7
  primaries or evaluation data.
- **Mechanism first.** Each study names the mechanism it isolates and the one arm pair that differs only in it:
  - S1: representation (notes vs plan);
  - S2: coordination, at a fixed role count;
  - S3: information access;
  - S4: the source of variation;
  - S5: the revision policy.
  Any second difference between the arms of that pair (prompt length, call count, repair allowance) is matched or
  disclosed as a confound in the frozen protocol.
- **Cost planning.** The X38 dry runs show that the key ring's worst-case reservation can be far above actual spend.
  The MG-286 tools arm reserved about 12.8 USD per prompt at effort low (deviations.md item 25). Section 4 therefore
  budgets two figures per study: worst-case reservation (which the guard checks) and expected spend (from measured
  cost per cell). A study must fit under its cap at the worst case, or it runs in blocks that each fit.
- **Data.** The regenerated corpus (deviations.md items 23-25) and the X8 records are development data. The Round 6
  sealed holdout is never reused. Evaluation briefs for Round 7 are new, written and sealed by a separate session.
- **Dependence on Round 6 outcomes.** The order of S1-S5 is fixed now. Only their sample sizes, and the choice
  between confirmatory and precision-only, are revised from the Round 6 report and the supplement. A null or
  not_estimable Round 6 result is an input to sizing, not a reason to drop or rescue a study.
