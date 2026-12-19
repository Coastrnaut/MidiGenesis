# Quickstart: MG-3718

```powershell
midigenesis midi-export v1.mgchart --dialect funk --out v1.mid --occurrences v1.json
midigenesis midi-export v4.mgchart --dialect funk --out v4.mid --occurrences v4.json
midigenesis occurrences lock --sidecar v1.json --lead LEAD --hook ID1,ID2 --out lock.json
midigenesis occurrences join --by-position --before v1.json --after v4.json --before-midi v1.mid --after-midi v4.mid --out join.json
midigenesis occurrences lock-check --lock lock.json --join join.json        # 0 intact, 5 chart.lock.occurrence_changed
midigenesis target check v1.mgchart v4.mgchart --dialect funk --rules R.json --hook-lock lock.json --json
```

Tests: `ctest --preset agent-ninja-release -R "analysis\.fault_hook_measured|cli\.occurrences_join_position|cli\.fault_check"`.
Expected: all pass; without `--hook-lock` or a plan hook the check fails "hook not measured".
