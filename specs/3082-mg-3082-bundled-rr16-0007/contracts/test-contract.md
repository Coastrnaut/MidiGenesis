# Contract: backlog.rr16_0007.ac01_notes100k_p95_required

Program `whole_song_bench_check rr16` (the gate) and `whole_song_bench_check rr16_alone` (by hand, nothing else running); each
prints "whole_song_bench_check: OK" on success. The gate limit is looser because the gate machine is loaded (ruling 571).
| Build | Product notes100k | DeferredPlant notes100k |
|-------|-------------------|-------------------------|
| optimized, `rr16` | five runs after one warm-up, each p95 printed; at least one at most 100 ms; 0 mismatches | 101 ms more: all five runs above 100 ms, 0 mismatches |
| optimized, `rr16_alone` | the same runs; at least one under 33 ms; 0 mismatches | 40 ms more: all five runs at 33 ms or more, 0 mismatches |
| debug | the same runs, timing printed only, 0 mismatches | as above |
