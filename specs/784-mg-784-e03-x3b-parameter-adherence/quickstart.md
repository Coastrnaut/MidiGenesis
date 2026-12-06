# Quickstart: MG-784

Development check (any slot with a Release build):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b ctest --preset agent-ninja-release -R ^research\.r6_e03$ --timeout 900 & call exit %^errorlevel%"
```

Expected: `r6_e03: OK` (simulated studio CLI scenarios plus a bounded dry run on a planted root, never of record).

Run of record (after MG-769, on the evidence build):

```text
python -I scripts/experiments/run_experiment.py E03 --bin-root <main>/out/r6-evidence/<commit>
```

Expected: results/E-03/result.md with outcome, estimate, interval, raw p and MDE; per-song.json beside it.
