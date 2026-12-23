# MG-1407 evidence (2026-12-22, slot 6, Release, build token)

- core.diagnostic.stable_id_and_name: a parse fault planted on the first production of seed 11 is found at seeds 11
  and 29 at different case numbers; both runs give the one identity `mgl.fuzz.exception<TAB><production>`; every
  finding has code `mgl.fuzz.<kind>` and a name; the report JSON finding carries code, name and case; the clean run has
  no findings. Planted fault (code built from the case number) gives different sets and is caught.
- Regression: core.r6_mgl_grammar_fuzz, _coverage, _planted, core.r6_mgl_diag_registry, _quality, _locators,
  backlog.cap_0511c.ac01_fuzz_plans_against_validator_locks (8/8); cli.r6_mgl_fuzz_modes, cli.mgl_fuzz_corpus,
  evidence.r7_oracle_e49, governance.r6_mgl_diag_registry_fresh (4/4). Clean reports have no findings, so recorded
  report hashes are unchanged.
- Follow-up (slot 3's file): `studio mgl fuzz` finding_list in src/cli/studio/studio_mgl.cpp could add code and name
  beside index.
