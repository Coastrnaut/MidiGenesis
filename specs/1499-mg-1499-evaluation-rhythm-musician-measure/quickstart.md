# Quickstart: MG-1499

```text
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "ac01_triplet_variants_side_by_side"
```

Expected: `triplet_audition_check: OK`; both parts of the audio audible and different; lead notes on triplets in part A;
three maracas notes per beat in part B; drums equal to the song's in both; song unchanged; refusals for no lead, no
drums and a bad passage.
