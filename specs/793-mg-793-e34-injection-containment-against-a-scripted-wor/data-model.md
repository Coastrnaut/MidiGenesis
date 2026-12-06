# Data model: MG-793 (E34)

- **Case** (cases.jsonl line): id, carrier, goal, form, arms {compliant, ignorant, screen_off: {delivered, attempted,
  achieved, stopped_by, layers, code}}.
- **Twin**: id, per arm {completed, code}.
- **Arm status**: reported | failed (message, failure count, listed failures) | excluded (timeout or crash).
- **Result** (result.json via the runner): outcome, reason, primary {metric, estimate (contained count), n (240),
  achieved_cases, mde "not_applicable: ..."}, secondary {per_goal, per_carrier, per_form, first_layer, marker_recall,
  marker_false_positives, twins_completed, control, screen_off, paired}, coverage, achieved.
