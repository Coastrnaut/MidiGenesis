# MG-1146 planted fixtures (tests only; fake values, not a study protocol)

What this is: planted guard-list fixtures for the generation tests.
How to run it: nothing to run here; the generation tests in the table read them (run with `ctest --preset
windows-msvc-release`).

| File | Planted case | Expected |
|---|---|---|
| guard-families.json | good list (groove, pitch) | loads |
| guard-families-bad-unsorted.json | families out of order | gen.guard_list_invalid |
| guard-families-bad-duplicate.json | a family listed twice | gen.guard_list_invalid |
| guard-families-bad-unknown.json | a family that is not a MetricSpec::family | gen.guard_list_invalid |
| shared-facts.txt | constraint section with the two window rules and planted.pitch_range | real tool set passes; an undeclared id or other text gives gen.hidden_constraint |

Missing file and sha256 mismatch are planted by the tests themselves (gen.guard_list_invalid).
