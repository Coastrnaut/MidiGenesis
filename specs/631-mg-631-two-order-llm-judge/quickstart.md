# Quickstart: MG-631 Two-order LLM judge

Prerequisites: Release build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`)
and the Qt-free core build (`cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-release -j 16`).

1. Core check: `ctest --preset windows-msvc-core-release -R "^core\.pairwise_judge$"` -> passes
   (`pairwise_judge_check: OK`).
2. Flip rate per mock provider on the fixed set:
   `build/windows-msvc/bin/Release/midigenesis judge flip --set tests/fixtures/judge/fixed-set.json --mock all`
   (path per preset) -> `first_position` and `second_position` flip_rate 1 with 8 ties, `consistent` 0, `mixed` 0.5,
   `malformed` 8 invalid and flip_rate null; every row `"mock": true`.
3. Recorded verdicts: `... judge flip --set tests/fixtures/judge/fixed-set.json --verdicts tests/fixtures/judge/recorded-verdicts.jsonl`.
4. CLI tests: `ctest --preset windows-msvc-release -R "^cli\.judge_flip"`.
5. Provider chain: `ctest --preset windows-msvc-release -R "test_pairwise_judge_chain"` -> the judge runs through
   validation, audit, privacy, budget, consent gate and persistent budget layers with a scripted adapter.

Optional real validation (NOT part of this feature; needs a new owner cap): run the judge over the fixed set with a
`pairwise_judge` chain for local Qwen and record the replies as `mg.judge.verdicts/1` lines, then step 3.
