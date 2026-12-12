# Research: RP-239

## R1 How the product runs roles (read-only reading of the code)

- Decision: treat the product's "role agents" as mostly offline engines with optional, budgeted provider steps.
- Evidence: 20 role contracts at src/orchestration/role.cpp:105-245; 17 may consult a provider, the reviewer and the
  coordinator never do (role.cpp:231-245). Most provider use is a short commentary prompt with the role title filled in
  (src/orchestration/prompt_kit.cpp:244-248); only the lead composer plan (prompt_kit.cpp:23-30) and melody hooks
  (prompt_kit.cpp:71-76) ask the model for musical content. Proposal authorship records whether content came from the
  provider or an offline engine (include/midigenesis/orchestration/coordinator.h:102-107).
- Consequence: a budget-matched single agent following the same role split differs from the role pipeline only in the
  provider steps; the matched comparison must be scored on provider-authored content and the plan, not on offline
  engine output that both arms share.

## R2 Budgets between roles

- Decision: the product does not use fixed static shares. Each provider-using role gets the minimum of a per-role call
  cap (default 1, coordinator.h:57), what is left in the session (default 4 calls, 8192 output tokens,
  coordinator.h:58-59) and a fair share of the remaining calls over the remaining provider roles
  (src/orchestration/coordinator.cpp:462 and 480-492). Unused calls flow to later roles. Tool loops get at least two
  turns when left (coordinator.cpp:503-511).
- Consequence: the literature concern that static shares strand budget applies only to the per-role cap; an adaptive
  allocator comparison needs a paid run and is a design facet of the owner question, not a defect.

## R3 Gatekeeping

- Decision: the reviewer role cannot gatekeep by judgement. It uses no provider and decides only by footprints and order
  (role.cpp:231-236); decisions are kept, conflict, invalid or over_budget (coordinator.h:97), each logged with a reason
  (coordinator.cpp:743-746). Proposals over the per-role cap (default 4) or session cap are dropped and logged
  (coordinator.cpp:581-592).
- Remaining part: a model-backed role could still under-submit. That is visible in any run log (proposal counts per role
  and author) and is measured inside the owner run; no recorded run exists. A search of the recorded results folder for
  the proposal-budget drop text found no file.

## R4 Contrary literature

- Decision: the contrary sources are already recorded with findings in docs/lab/paper/evidence/literature/C04.json
  (arXiv 2604.02460 at lines 280-285, matched thinking budgets: single agent matched or beat multi-agent; arXiv
  2512.08296 at lines 286-300: mean multi-agent change about zero, gains only on decomposable tasks; arXiv 2609.04217 at
  lines 629-645, supplementary only because of a date caveat). The C04 claim already states parity or loss at matched
  budgets (docs/lab/paper/argument-nodes/C04.md:2) and that role prompts only partition a task one agent can follow (C04.md:3). The persona
  null result (Zheng et al. 2024) is in docs/lab/paper/sources.json:25854-25862.
- Consequence: no wording reopens; the related-work draft line saying the register lists the contrary sources without
  findings (docs/lab/paper/v2/rc1-related-work-draft.md:48-50) can cite C04.json instead; that is a research wording
  note, not an MG ask.

## R5 Recorded results

- Decision: no recorded run compares role agents with a single agent. The preregistration lists RQ04 as a blocked arm
  (docs/lab/paper/preregistration.json:61), the technical report keeps it blocked (technical-report.md:1559) and the
  narrative plan keeps C04 as an open question (docs/lab/paper/v2/narrative-plan.md:64-70). Nothing in rc1, rc1-supp
  or runs is a roles arm.

## R6 Matched-budget design (for the owner question)

Arms on the same briefs, model, seed list, tools and session budget (calls, output tokens, tool turns):
A role pipeline as shipped; B one agent given the same role split in one call loop with the union of the role tools;
C uncoordinated roles (plan dropped, roles run on independent briefs), 0 USD when offline. Primary measures: brief
adherence, validator pass rate, cross-part measures with a shuffled-pairing baseline (owned by RP-257), provider
proposals kept per arm. Prediction from the literature: benefit at most on decomposable steps (per-track drafting), none
on coupled ones (melody-harmony fit). Arm B and C need product options (the two proposed asks); the paid run is owner
question Q1, a local Qwen copy is Q2.

## R7 Child map (rp-split 2026-12-12)

From the `findings` lists of RP-331 and RP-332 in main's ledger.json, by findings-table row number:
- RP-331 (34 rows): 1-6, 9, 11-17, 20-29, 31, 33, 35-42 except the RP-332 rows (2 and 23 are the resource-vector group,
  4 personas, 25/26/38/39 decomposable split, 37/41 single arranger, 42 equal turns, 36/40 Codex product-ask rows).
- RP-332 (7 rows): 7, 18, 30 (gatekeeping); 8, 19, 32, 34 (per-role budgets).
- Dropped (1 row): 10, R-IDEA-31215 (related-work wording, information only).
The note of each outcome line starts with this child id.
