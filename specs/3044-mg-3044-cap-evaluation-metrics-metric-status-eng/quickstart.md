# Quickstart: MG-3044

1. Build `mg_core_tests` and the studio hosts through the build token.
2. Run the CTest regex of [tasks.md](tasks.md); all pass.
3. `studio metrics batch --list list.tsv --all --lead-lane-from map.tsv --out t.tsv --json` shows `lead_states` ([contract](contracts/lead-states.md)).
