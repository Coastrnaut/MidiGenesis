# Contract: amendment A2 and reference version 3 (MG-887)

- File: docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-2.md. Sections: A2.1 reading
  (quotes TD 9 step 4 and V8 item 3), A2.2 relabelled passages (2 rows), A2.3 research recheck (commit, file), A2.4 not
  decided (held degree 5).
- Reference `check NOTES.json --definitions 2`: at a change of function, for a leading tone n (V5, V8 item 2) in a voice
  neither highest nor lowest, when the new span is I (i) and the step-3 r has r.pitch = n.pitch - 4: no finding.
  Otherwise unchanged. Version 1 unchanged.
- `python -I scripts/experiments/validity.py theory write-v2` regenerates the fixtures; `theory check-v2` (the check
  behind governance.r6_theory_definitions_v2) reports a missing or changed A2 sha256.
