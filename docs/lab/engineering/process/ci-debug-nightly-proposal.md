# Proposal: Debug compile checks nightly instead of per push (chore C54, owner decision pending)

Status: proposal only, not active. CLAUDE.md says "CI keeps the Debug compile check for the full and the core build",
and the owner has not approved moving it off the per-push path. Chore C54 therefore keeps `build-debug` and
`build-core-debug` on every push (parallel, build only, `build-debug` through sccache) in `.github/workflows/windows-ci.yml`.

## What would change

The two Debug jobs move into a separate workflow, `.github/workflows/windows-ci-debug.yml`, that runs:

- nightly (06:00 UTC, 01:00 US Eastern), on the newest main;
- on `workflow_dispatch`;
- on pushes to main that touch the build description: `CMakeLists.txt` (any level), `cmake/**`, `CMakePresets.json`.

`windows-ci.yml` would then keep only `build-release`, the 8 test shards and `test-summary`.

## Why

- Per push, the Debug checks cost two extra Windows runners for 10-50 minutes (50 min when sccache is cold after a
  widely included header change), and the core Debug job (Visual Studio generator, no cache) about 20 minutes.
- Debug-only compile errors are rare; most come from build-description changes, which the path filter still catches
  per push.
- The risk: a Debug-only break from a source change (for example code under `#ifndef NDEBUG`) is found up to a day
  later instead of on the push.

## The workflow (copy into `.github/workflows/windows-ci-debug.yml` to switch; then delete the two jobs from windows-ci.yml)

```yaml
name: windows-ci-debug
on:
  schedule:
    - cron: '0 6 * * *'
  workflow_dispatch:
  push:
    branches: [main]
    paths:
      - '**/CMakeLists.txt'
      - 'cmake/**'
      - 'CMakePresets.json'
permissions:
  contents: read
concurrency:
  group: windows-ci-debug-${{ github.ref }}
  cancel-in-progress: true
jobs:
  build-debug:
    # the build-debug job of windows-ci.yml, unchanged
  build-core-debug:
    # the build-core-debug job of windows-ci.yml, unchanged
```

## Decision needed

Owner: keep the Debug checks per push (current, C54), or switch to the nightly workflow above. Either is reversible by
moving the two jobs back.
