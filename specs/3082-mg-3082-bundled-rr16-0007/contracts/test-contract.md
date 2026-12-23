# Contract: backlog.rr16_0007.ac01_notes100k_p95_required

Program `whole_song_bench_check rr16`; prints "whole_song_bench_check: OK" on success.
| Build | Product notes100k | DeferredPlant notes100k |
|-------|-------------------|-------------------------|
| optimized | pass, p95 < 33 ms, target33 met, 0 mismatches | failures contains bench.target_missed |
| debug | pass, timing printed, targetEnforced false, 0 mismatches | targetEnforced false |
