# Quickstart: MG-909

Prerequisites: MG-899 and MG-900 on main; slot Release build (midigenesis_studio_core, midigenesis_ws, mg_evidence).

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R r7_helpers --timeout 900 & call exit %^errorlevel%"
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R r7_recording_step --timeout 900 & call exit %^errorlevel%"
```

Expected: `r7_helpers: OK` and `r7_recording_step: OK`. See [contracts/helpers.md](contracts/helpers.md) and
[data-model.md](data-model.md).

## Evidence notes

- Slot-6 Release build on 5cf381ec4 plus the MG-909 commits (MG-899/MG-900 on main as 3b357b5b3).
- `research.r7_helpers`: OK, 44 comparisons (six planted difference lists, both fallback branches, three proportion
  forms) equal the old e02/e43 copies on the stats.py oracle; the only adjustment is canonical JSON with non-finite
  floats as null (old copies return -inf/inf and NaN where the studio JSON gives null; `write` already turns them into
  null). Condition 9: 29 keys in tests/r6/r7/keys.txt present in the real MG-899/900 captures and the live results.
- `research.r7_recording_step`: OK. Planted E93 dry run (seed 7, fixed clock): 4 studio calls = 4 listing lines = 4
  recorded files, each hashing to its attempt line's envelope_sha256; 5 of 5 refusals with their technical-failure
  record; planted extra and reordered calls reported at position 2; E35 dev dry run against baseline
  3b357b5b33b52809d97ad59ada783eecf16258c0 through `mg_evidence equiv run`: verdict identical, call lines equal.
