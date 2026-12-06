# Data model: MG-777 (E14)

- Fault schedule (R6-032, written by the analysis): format `mg.fault_schedule`, version 1, id `e14-<fault>`, faults
  [{call: 1, fault: <class>, class parameters}] with only keys the MG-656 data model allows for the class.
- Cell: id `<fault>|<policy>`, fault, policy, schedule path, expected {exit, state, calls, label}, observation
  {exit, state, label, calls}, status (`observed`, `no_provider_command`, `no_policy_parameter`, `unobservable:<key>`,
  `excluded:<reason>`), documented bool, violations [label|resend|state|calls|exit], repeats_identical bool.
  Automatic resend (violation `resend`): more than 1 provider call in any cell whose fault is not auto-resendable
  (every row except rate_limited; research review 2026-12-05).
- Expected-state row: frozen in contracts/e14-grid.md (21 rows).
- Result (`result.json` via the runner): outcome support|contrary|not_estimable, reason, primary {metric, estimate,
  mde, documented, n_cells, by_cell[]}, secondary {silent_switches, automatic_resends, determinism, policy_columns {note, identical} (resilient and
  rate_limit_only identical by design), budget_reserved,
  rt_c12_2 (share and verdict, or "not observable"), adapter {command, args, policy_option}, exclusions, label}, coverage[] (not_estimable; one row per cell: cell, status).
