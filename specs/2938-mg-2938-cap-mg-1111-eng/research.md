# Research: MG-2938

## R1 Reuse of the MG-2832 run settings
- Decision: clean-4 brief, `--provider offline`, `--stop {"max_iterations":2}`, `--clock 2026-01-01T00:00:00Z`, seeds 1 and 2.
- Rationale: known to finish offline in the MG-2832 test; deterministic.

## R2 Main head source
- Decision: `midigenesis_ws info <project> --json`, the main branch's head revision; recorded after import.
- Alternatives: comparing the whole info output (changes legitimately: new draft branches appear).

## R3 Expected pair list
- Decision: built in the test from the duplicates `order` restricted to tracks with a song version: for i < j, "a|b".
- Rationale: independent of the report's own pair list.
