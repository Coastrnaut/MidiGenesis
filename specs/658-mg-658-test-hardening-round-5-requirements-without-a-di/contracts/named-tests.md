# Contract: named tests (MG-658)

| CTest name | Area list | Command | Pass line (regex) | Guards |
|---|---|---|---|---|
| core.lead_rule_idempotent | tests/core | `mg_core_tests r6_lead_rule_idempotent_check <fixtures>/r6/hardening/lead_rule.mgl` | `r6_lead_rule_idempotent_check: OK` | MG-621 FR-020 |
| governance.round5_journey_record_hygiene | tests/governance | `python -I tests/r6/hardening/check_journey_record_hygiene.py --core-tests <mg_core_tests> [--ws <midigenesis_ws>]` | `round5 journey record hygiene: OK` | MG-641 FR-006, SC-005 |
| core.judge_mock_label_everywhere | tests/core | `mg_core_tests r6_judge_mock_label_check <fixtures>/judge` | `r6_judge_mock_label_check: OK` | MG-631 FR-012 |
| core.theme_recurrence_known_answers | tests/core | `mg_core_tests r6_theme_recurrence_ka_check <fixtures>/r6/hardening/theme_recurrence.json` | `r6_theme_recurrence_ka_check: OK` | MG-615 FR-005, FR-006 |
| unit.mcp_mgl_registers_bounds | tests/mcp | `mg_core_tests r6_mcp_registers_bounds_check <fixtures>` | `r6_mcp_registers_bounds_check: OK` | MG-638 FR-009 |
| core.r6_metric_expressive_known_answers | tests/core | `mg_core_tests r6_metric_expressive_ka_check <fixtures>/r6/hardening/expressive_known_answers.json` | `r6_metric_expressive_ka_check: OK` | metric_expressive (MG-268 formulas) |
| core.r6_metric_groove_known_answers | tests/core | `mg_core_tests r6_metric_groove_ka_check <fixtures>/r6/hardening/groove_known_answers.json` | `r6_metric_groove_ka_check: OK` | metric_groove (MG-264 formulas) |

Failure output: every C++ program prints `<program>: FAIL <check or case/metric> (line N)` and exits 1; usage errors
exit 2. The Python checker prints `HYGIENE <file>: <pattern>` or `REGEN <file>: <reason>` lines and exits 1.
No new product diagnostic or exit code. Timeouts: 120 s (C++), 600 s (hygiene).
