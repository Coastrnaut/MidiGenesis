# MG-639 build timing evidence

All numbers are wall-clock measurements by `scripts/build_timing.ps1` (JSON plus one raw log per step in the stamped
directories). Policy for every compared pair: `-j 8`, below-normal priority, fresh binary directory, Release
configuration, host with 32 logical processors shared with the lead's gate and other agent builds. Load is the mean
CPU load sampled every 10 s during the step; `cl max` is the largest number of concurrent `cl.exe` processes on the
whole host (all builds, not only this one). No compiler cache is installed on this host (`MG_COMPILER_CACHE_STATUS`
= `absent` in every after tree); the cache-present path is covered by a labelled stub in `build.compiler_cache` only.

Revisions: before = df3281c4 (local clone `build/b0`); after = feature head merged with main b1938e75 (fc469f11;
later commits changed only spec text and evidence). The after tree therefore also contains main's new work (9 more
core check programs, 1 more Qt test program, 50 more registered tests); see `20261203T180847Z-after/equality.txt`.
After trees were configured with `-DMIDIGENESIS_VS_COMPILE_PROCESSES=8` so the Multi-ToolTask process limit matches
the `-j 8` policy.

## Project counts (`.vcxproj` entries of the generated solution)

| Tree | Before | After | Note |
|---|---|---|---|
| Full (`windows-msvc`) | 2329 (1550 code-generation helpers) | 1731 (942 helpers) | -25.7 %, despite +10 test programs from main |
| Core (`windows-msvc-core`) | 273 (0) | 282 (0) | +9 = exactly the 9 core check programs main added |

(The `autogen_projects` value 3100 in `20261203T131852Z-before/full-before.json` came from an earlier regex that
counted every mention; recounted from the same solution file with the fixed regex: 1550.)

## Timings, full preset

| Step | Before s (load mean) | After s (load mean) |
|---|---|---|
| configure | 443.2 (87 %) | 26.1 (26 %) |
| clean build | 4870.7 (95 %) | 863.7 (70 %) |
| no-op build | 107.2 (98 %) | 34.3 (20 %) |
| touch test source | 78.9 (97 %) | 33.6 (20 %) |
| touch core source | 154.2 (95 %) | 45.1 (8 %) |
| touch `include/midigenesis/mgl/ast.h` | 3995.2 (95 %) | 540.0 (56 %) |
| Release ctest | 2253.6 (93 %), 3 failed of 1102 | 947.4 (76 %), 1 failed of 1155 |

The before run was taken under much heavier host load (mean 87-98 %, up to 34 concurrent compilers host-wide) than
the after run, so this table cannot attribute the difference to the feature alone. It records what was measured.

## Timings, core preset

| Step | Before s (load mean) | After s (load mean) |
|---|---|---|
| configure | 8.0 (39 %) | 43.6 (94 %) |
| clean build | 1095.0 (71 %) | 413.1 (96 %) |
| no-op build | 4.2 (79 %) | 5.3 (93 %) |
| touch core source | 11.6 (75 %) | 14.0 (95 %) |
| touch `ast.h` | 758.9 (75 %) | 246.1 (93 %) |
| core Release ctest | 171.5 (41 %), 1 failed of 498 | 185.3 (36 %), 0 failed of 539 |

Here the after run had the heavier load and was still faster on the clean and ast.h builds.

## `mg_core` critical path, same revision, Multi-ToolTask off vs on

Core preset, `--target mg_core`, fresh directories, run back to back on fc469f11:

| Setting | Clean build s | Load mean | cl max (host) |
|---|---|---|---|
| `-DMIDIGENESIS_VS_PARALLEL_COMPILE=OFF` | 911.8 | 75 % | 12 |
| ON, `MIDIGENESIS_VS_COMPILE_PROCESSES=8` | 124.0 | 71 % | 8 |

This is the cleanest pair (same source, similar load, minutes apart): parallel compile within the project cut the
`mg_core` build from 911.8 s to 124.0 s on this host at this load. A Debug measurement was not taken (owner rule
2026-12-03: no Debug core build outside CI).

## Suite results

- Before full (df3281c4): failed `core.melody_guards`, `test_panels_tab`, `test_professional_mode`; core before:
  failed `core.melody_guards`. These are pre-existing at df3281c4.
- After core: 539/539 passed.
- After full: 1154/1155 passed; `docs.check` failed with three DRIFT lines for `samples/morning_canon.mgl` (the CLI
  now prints the MG-637 `mgl.compile.no_effect` warning, so `warnings=0` in the docs is stale). That drift comes
  from main (MG-637) and main fixed the sample in its next commits, which are merged into this branch afterwards;
  the slot re-run after that merge passed: `slot-ctest-release-build-governance-docs.log` 118/118
  (`^(build|governance|docs)\.`, incl. `docs.check`) and `slot-ctest-core-release.log` 539/539. Slot Release and
  core Release builds: exit 0, no compiler warnings (/W4 /WX).

## Earlier reference run

`20261203T120709Z-before/` is the first before run at `-j 16`, normal priority (superseded policy), kept for
reference only. `20261203T131852Z-before/core-before-*.log` are the logs of a core before run that stopped before its
JSON was written; the core before numbers above come from the complete re-run in `20261203T180847Z-after/core-before.json`.

## Limitations

- Shared, loaded host: before/after loads differ widely; only the `mg_core` off/on pair is closely comparable.
- The after tree includes main's additions; equality is shown as "nothing removed, every addition attributed".
- The idle-machine comparison of the Release suite with the earlier 500 s baseline remains open for the lead.
- No real compiler cache run (sccache not installed; the build never downloads it).
