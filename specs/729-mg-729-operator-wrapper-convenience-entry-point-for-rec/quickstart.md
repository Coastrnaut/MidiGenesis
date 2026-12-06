# Quickstart: MG-729

```text
python -I scripts/experiments/studio.py op studio info --session demo --bin build/windows-msvc-ninja/Release --input out/r6-operator/demo/scratch/song.json --clock 2026-12-06T00:00:00Z --seed 1
python -I scripts/experiments/studio.py op verify --session demo
python -I scripts/experiments/studio.py op report --session demo
```

Tests (through the build token):
`ctest --preset agent-ninja-release -R "^(governance\.r6_operator_wrapper_table|governance\.r6_operator_wrapper_schema|governance\.r6_operator_exit_codes|cli\.r6_operator_wrapper_smoke)"` -> 4/4.
