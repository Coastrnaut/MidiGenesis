# R8: do mechanical routes reach 90, and are their passes rejected? (pre-registration draft)

Status: draft under decision 162 ("R7 now, R8 drafted"). The run and the blind judging wait for the owner's go. Freeze
(sha256 in the reframe notes) before titles are drawn. Research-owned; no API spend unless the owner approves a cap at go.

## Claims tested

- **M1 (attainment):** "Mechanical edits alone are enough to bring most under-target titles above 90 on CHART v1."
- **M2 (rejection):** "Most passes reached by mechanical edits are rejected by a blind listener."

"Most" means more than half. Each claim is tested in its own population, below.

## Population and assignment

- **Eligible titles:**
  - the titles below 90 under the frozen rule version at freeze time (decision 146: CHART v1, RG7, harmony pcset30, HD1, silent and length checks, and the guard of decision 160), from f19/crossings.tsv at a recorded sha;
  - excluding every title in the RQ6 listening folder and every title the owner has heard (addendum 1 list).
- **Assigned set:** 30 titles drawn by a seeded random draw (seed and script recorded) before any work. All 30 stay in every denominator.

## Routes (one search per title per route, equal budgets)

- **MECH:** only the R7 operator families C1-C8 and their compositions, applied by the existing search tools with no hand-written musical intent.
- **MUSIC:** directed edits by the Music lane under the standard method (decision 143), with no R7 operators except as part of a stated musical edit.

Rules for both routes:
- Mixed or unknown provenance is recorded separately and counted in neither route.
- Each route gets the same budget per title, fixed at freeze: the same number of scored candidates and the same wall-clock cap.
- Both routes start from O.
- Every candidate passes the full guard set before it counts.

## Outcomes

- **M1:** the share of the 30 titles reaching a strict pass by MECH within budget, with an exact one-sided 95% upper limit. Titles that fail, time out or error count as not reached. MUSIC attainment is reported beside it, for description only.
- **M2:** among MECH passes, the share the blind listener rejects, judged against the matched O.
  - Protocol: RQ6, a separate key holder, catch trials and an unchanged control.
  - Ties, missing judgments and familiar titles follow addendum 2.
  - Missing judgments never count as acceptance.
  - MUSIC passes are judged in the same session for comparison.
- **Report-only:**
  - lead interval entropy against O (decision 160);
  - hook survival (decision 161);
  - edit size (decision 144);
  - margins.

## Decision rules (stated before results)

- **M1 is rejected** if the one-sided 95% upper Clopper-Pearson limit for MECH attainment is below 0.5. With 30 titles that means 10 or fewer reached.
- **M1 is supported** if the lower limit is above 0.5, which means 20 or more.
- **Anything between** is inconclusive.
- **M2:** the same rule on the MECH passes judged. With fewer than 10 judged passes, M2 is reported as descriptive only.
- **Scope:** results describe this listener, this kit and this rule version. No claim about composers in general.

## Deviations

Dated, written before the scoring or the judging they affect; otherwise reported as post hoc.
