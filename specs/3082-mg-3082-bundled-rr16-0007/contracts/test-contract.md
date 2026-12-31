# Contract: backlog.rr16_0007.ac01_notes100k_p95_required

Program `whole_song_bench_check rr16`; prints "whole_song_bench_check: OK" on success.
| Build | Product notes100k | DeferredPlant notes100k |
|-------|-------------------|-------------------------|
| optimized | five runs after one warm-up, each p95 printed; at least one under 33 ms; 0 mismatches | all five runs at 33 ms or more, 0 mismatches |
| debug | the same runs, timing printed only, 0 mismatches | all five runs at 33 ms or more, 0 mismatches |
