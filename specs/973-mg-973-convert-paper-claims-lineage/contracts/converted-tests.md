# Contract: converted and re-pointed CTests (MG-973)

| CTest | Program / driver | Subject | Old file | Sites | T3 |
|---|---|---|---|---:|---|
| governance.r6_claim_table_rules | r6_claim_table_rules | claims holm/table | claims/test_claim_table_rules.py | 17 | yes |
| governance.r6_family_holm_once | r6_family_holm_once (+ residual_family_holm_once.py) | claims holm | claims/test_family_holm_once.py | 17 | yes |
| governance.r6_claim_table_weights | r6_claim_table_weights | claims table | claims/test_claim_table_weights.py | 11 | yes |
| governance.r6_claim_table_no_instrument_backing | r6_claim_table_no_instrument_backing | claims table | claims/test_claim_table_no_instrument_backing.py | 10 | yes |
| governance.r6_lineage_chain | r6_lineage_chain | lineage write/query | lineage/test_lineage_chain.py (+ lineage_common.py 3) | 18+3 | no |
| governance.r6_lineage_check | r6_lineage_check | lineage check | lineage/test_lineage_check.py | 12 | no |
| governance.r6_lineage_prov_schema | r6_lineage_prov_schema | lineage write | lineage/test_lineage_prov_schema.py | 6 | no |
| governance.r6_tables_{render,deterministic,all_outcomes} | r6_tables <mode> | tables render | tables/test_tables.py | 37 | no |
| governance.r6_drift_{clean,planted,unmarked} | r6_drift <mode> | tables drift | drift/test_drift.py | 28 | no |
| governance.r6_results_registry | tests/r6/paper/verdicts/results_registry.cmake | results check | (evidence.py results test) | - | no |
| docs.r6_validity_summary | tests/r6/paper/verdicts/validity_summary.cmake | cards check (summary) | (evidence.py validity summary-check) | - | no |
| governance.r6_validity_cards_cite_results | tests/r6/paper/verdicts/validity_cards.cmake | cards check | (evidence.py validity test) | - | no |

Converted: LABELS governance, TIMEOUT 300, PASS `r6_<name>: OK`. Re-pointed: names, labels (governance / docs),
timeouts (300, 300, 600), guards (Python3_FOUND; Python3_FOUND AND TARGET midigenesis_ws) and pass patterns unchanged;
adds FAIL_REGULAR_EXPRESSION; the command changes (excluded from the T2 comparison by MG-966 FR-008).
