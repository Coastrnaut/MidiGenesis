# Quickstart: MG-4160

Prerequisite: Release build of `midigenesis` (agent-ninja-release).

```powershell
ctest --preset agent-ninja-release -R "^cli\.mg4160\." -j 8
```

Expected: `cli.mg4160.fill`, `cli.mg4160.rest`, `cli.mg4160.rename`, `cli.mg4160.same` pass, each printing
`mg4160 <mode>: OK`. Planted faults: see tasks.md.
