# Quickstart: MG-1457
```
ctest --preset agent-ninja-release -R "^core\.candidate\.salvage_plan_on_arrangement_failure$|^core\.full_song_standalone$" -j 8 --timeout 900
```
Expected: salvage on + read-only store at orchestration start gives a report with `stage_failure` naming plan, foundation and rhythm drafts; the plan exports to SMF; salvage off gives `ws.service.read_only` as an error; the existing full-song test is unchanged.
