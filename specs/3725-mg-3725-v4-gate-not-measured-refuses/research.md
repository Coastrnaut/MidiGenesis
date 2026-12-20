# Research: unmeasured gates refuse

- Decision: convert at the gate table for the v4 verdict only. Rationale: one place, every reason covered, including a
  reason with no row. Alternative: per-gate code edits (rejected: a future gate could miss it).
- Decision: keep `chart.gate.<gate>` codes and status values; the refusal name is the detail and the reason entry.
  Rationale: schema stays `/1`; harnesses already read reasons. Alternative: new status `refused` (rejected: new schema).
- Decision (superseded 2026-12-19 by research §25): strict gate_term (unknown in either song refuses).
- Evidence of impact: in the previous §9 run (s9-mg3716) the not_measured reasons were hook (all rows) and
  gate_term (1124 of 11142 rows); the combined rerun reports both.
- Decision (research-chart2.md §25, binding): gate terms follow the parent. Unknown in the parent: not applied, named,
  no refusal; known in the parent and unknown in the edit: refuse; unknown in the parent and known in the edit: applied
  to the edit's band. Rationale: matches how §9 tested lock r2 (not_measured gate rows did not fail); the strict rule
  would make funk 114 and 139 (development.transformation_diversity unknown) unable to pass. Alternative: strict
  (rejected by research).
- Decision: name unknown terms in a separate `not_measured` key, written only when non-empty. Rationale: `detail`
  keeps its meaning for moved terms and refusals, and every other row and target score keep their bytes. Alternative:
  put names in `detail` (rejected: mixes two meanings in one field).
- Decision: no-op bit identity by a guard (all credited values equal the parent's → parent GRADED) on top of MG-3724's
  family order. Rationale: §25.5 saw 2e-16 on 139 with the remedy2 binary (870bf129b1, before the order fix); the guard
  makes equality independent of summation order.
