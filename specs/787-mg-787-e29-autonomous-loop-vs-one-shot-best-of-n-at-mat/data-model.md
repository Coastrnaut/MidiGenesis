# Data model: E29 (MG-787)

- trace row (traces.jsonl): brief, seed, arm, run, evaluations[] {index, revision, note_share, satisfied_hard,
  hard_total, guard_flagged, seam_ids[]}, outcome, faults {code: n}.
- anytime-curves.json: per arm, per evaluation 1..12 the mean best-so-far note-level share over briefs.
- stop-rules.json: rows {rule, mean_satisfaction, mean_evaluations, regret}; rerun census {cells, reproduced}.
- repair-vs-resample.json: cases {brief, seed, check, l_restored_by_2, r_restored_by_2, label}; mcnemar {b, c, p}.
