# Quickstart: MG-4139

Build at the combined build; then `ctest -R "mg4139|gate_reasons|r6_studio_analyze_seeds"` through the test pool.

1. A plan with `TRACK B { ROLE BASS; PROGRAM 42; THEME M }` and a motif down to E1: `midigenesis mgl compile` prints
   `gate: fail (1 reason, range check 2)` and a reason naming `cello range C2..E5 (36..76, from PROGRAM 42)`.
2. With `PROGRAM 38`: no gate line.
3. `midigenesis analyze <song.mid> --gate-ranges`: `hardGateRangeCheck.version` is 2 and every pitched track is listed with its source.
