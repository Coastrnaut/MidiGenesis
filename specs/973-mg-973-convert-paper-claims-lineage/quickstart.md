# Quickstart: validate MG-973

Prerequisites: MG-966, MG-970/971 HB code; MG-910, MG-911, MG-955 (and MG-912) on main; Release slot build.

1. Fixture hashes before (tests/r6/paper/{claims,drift,lineage,tables}/**).
2. `props-snapshot` of main for the sixteen names.
3. Build; `ctest --preset agent-ninja-release -R "^(governance\.r6_claim_table_rules|governance\.r6_family_holm_once|governance\.r6_claim_table_weights|governance\.r6_claim_table_no_instrument_backing|governance\.r6_lineage_.*|governance\.r6_drift.*|governance\.r6_tables.*|governance\.r6_results_registry|docs\.r6_validity_summary|governance\.r6_validity_cards_cite_results)$"` -> all pass.
4. Each verdict driver run with `-DPLANT_ONLY=1` reports every planted input failed; a planted ok input in place of a
   failing one makes the driver fail (self-check).
5. Mutation runs per area before deletion; map lint (T3 maps exact-only); `props-compare` (only FAIL pattern added on
   the three re-pointed names).
6. Allow-list, holdout-name and test-honesty checks pass; fixture hashes after equal step 1; citations untouched
   (`git diff --stat main -- tests/r6/paper/citations` empty).
