# Data model: MG-639

No runtime data. Two build-time records.

## Compiler cache status (CMake cache entry `MG_COMPILER_CACHE_STATUS`, INTERNAL)

| Value | Meaning | Launcher set |
|---|---|---|
| `disabled` | `MIDIGENESIS_COMPILER_CACHE=OFF` | no |
| `user-launcher` | the developer set `CMAKE_CXX_COMPILER_LAUNCHER` | the developer's |
| `absent` | no `sccache` found on the search path or at `MG_SCCACHE_PROGRAM` | no |
| `unsupported-generator` | found, but the generator is not Ninja/Makefile | no |
| `active` | found and used | `MG_SCCACHE_PROGRAM` for C and CXX |

Recomputed on every configure (no stale state); `MG_SCCACHE_PROGRAM` is the normal `find_program` cache entry the
developer may set to an explicit path.

## Timing record (`<label>.json`)

`label, preset, configuration, jobs, source_revision, source_dirty, binary_dir, logical_processors, vs_projects,
autogen_projects, compiler_cache_status, steps[]`; each step: `step, command, exit_code, started_utc, seconds,
host_before{cpu_load_percent, cl, link, msbuild}, host_after{...}, samples, cpu_load_mean, cpu_load_max, cl_max,
msbuild_max, log`.

## Test program properties

`AUTOMOC`, `AUTOUIC`, `AUTORCC` per program target: OFF by default from `mg_test_program`, ON only when the program
sets it. Runners: always OFF.
