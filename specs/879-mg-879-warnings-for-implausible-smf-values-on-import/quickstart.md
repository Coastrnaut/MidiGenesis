# Quickstart: MG-879

```
ctest --preset agent-ninja-release -R "^(core\.r6_smf_plausibility|cli\.r6_smf_plausibility_warnings)$"
midigenesis validate tests/fixtures/r6/smf_plausibility/tempo_1us.mid
```
Expected: 2 tests pass; the validate run prints one line
`warning import.tempo_out_of_range at track 1 tick 0: value 1 us/quarter (60000000 BPM); ...`.
