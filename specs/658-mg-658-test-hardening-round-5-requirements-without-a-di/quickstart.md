# Quickstart: Test hardening (MG-658)

```bash
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 8
ctest --preset windows-msvc-release -N -R "^(core\.lead_rule_idempotent|governance\.round5_journey_record_hygiene|core\.judge_mock_label_everywhere|core\.theme_recurrence_known_answers|unit\.mcp_mgl_registers_bounds|core\.r6_metric_expressive_known_answers|core\.r6_metric_groove_known_answers)"
# expected: Total Tests: 7
ctest --preset windows-msvc-release -R "<same regex>" --output-on-failure
python -I tests/r6/hardening/derive_known_answers.py --check tests/fixtures/r6/hardening/expressive_known_answers.json
python -I tests/r6/hardening/derive_known_answers.py --check tests/fixtures/r6/hardening/groove_known_answers.json
```

Expected: 7/7 pass; the derivation check prints `known answers: OK`. Planted defects and their failing output:
`.autonomy/evidence/MG-658/planted-defects.md` (contracts: [named-tests.md](contracts/named-tests.md)).
