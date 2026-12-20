# Research: unmeasured gates refuse

- Decision: convert at the gate table for the v4 verdict only. Rationale: one place, every reason covered, including a
  reason with no row. Alternative: per-gate code edits (rejected: a future gate could miss it).
- Decision: keep `chart.gate.<gate>` codes and status values; the refusal name is the detail and the reason entry.
  Rationale: schema stays `/1`; harnesses already read reasons. Alternative: new status `refused` (rejected: new schema).
- Decision: strict gate_term (unknown in either song refuses). Rationale: P1 and §16a; counts reported in the rerun.
- Evidence of impact: in the previous §9 run (s9-mg3716) the not_measured reasons were hook (all rows) and
  gate_term (1124 of 11142 rows); the combined rerun reports both.
