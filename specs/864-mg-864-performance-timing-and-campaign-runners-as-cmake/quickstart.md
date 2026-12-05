# Quickstart: validate MG-864

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(governance\.r6_perf_runner_cmake|governance\.r6_repo_check_batch_parity)"   # Total Tests: 2
ctest --preset windows-msvc-release -R "^(governance\.r6_perf_runner_cmake|governance\.r6_repo_check_batch_parity|docs\.check)$"
```

Manual runs (see contracts/runners.md):

```bash
cmake -DQUICK=ON -DONLY=studio -DOUT=out/perf -P cmake/perf_gate.cmake
cmake -DPRESET=windows-msvc -DBINARY_DIR=build/timing-full -DLABEL=full -DOUT_DIR=out/timing -P cmake/build_timing.cmake
cmake -DCONFIG=tests/fixtures/campaign_small.json -DDIR=out/camp -DMAX_JOBS=1 -DOUT_DIR=out/meas -DLABEL=phase1 -P cmake/campaign.cmake
```

Expected: gate folder accepted by `mg_repo_check performance-gate check`; timing and campaign reports with the field
lists of data-model.md; no PowerShell file named in the guides.
