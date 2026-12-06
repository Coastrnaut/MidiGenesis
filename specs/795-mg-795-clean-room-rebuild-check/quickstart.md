# Quickstart: Clean-room rebuild check

Compare two bundles:

```bash
python -I scripts/experiments/evidence.py cleanroom --reference out/r6-pipeline/<run>/bundle.zip \
    --candidate out/other/bundle.zip --report-dir out/cleanroom/check
```

Expected: exit 0, `"outcome": "identical"` for two bundles of the same run.

Development clean room (no build, slot binaries, never of record):

```bash
python -I scripts/experiments/evidence.py cleanroom --commit HEAD --reference <bundle> \
    --dev-bin build/windows-msvc-ninja/Release
```

Real clean room (E26, on the evidence commit, from a developer environment):

```bash
cmake -P cmake/msvc_env.cmake -- python -I scripts/experiments/evidence.py cleanroom --commit <evidence sha> \
    --reference <bundle of record>
```

Tests: `ctest --preset agent-ninja-release -R "^(governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)"`.
