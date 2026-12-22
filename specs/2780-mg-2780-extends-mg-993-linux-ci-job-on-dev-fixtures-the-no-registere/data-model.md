# Data model: MG-2780

| Entity | Fields | Rule |
|---|---|---|
| Workflow file | stem, top `name:`, jobs | name unique and equal to stem (ac03) |
| Job | id, runs-on label, build flag, calls | build job on `macos-` label (ac01); no `./.github/workflows/` call (ac01); no `macos-` label outside macos-ci (ac03) |

## Planted trees
| Part | Planted fault | Expected |
|---|---|---|
| ac01 | macos-ci.yml removed (MG-993 passed state) | refused |
| ac01 | `name: macos-ci` changed to `name: mac` | refused |
| ac01 | `runs-on: macos-26` of job `core` changed to `ubuntu-latest` | refused |
| ac01 | a job line `uses: ./.github/workflows/linux-ci.yml` added to `qt-retry` | refused |
| ac03 | linux-ci.yml gains a job on `macos-26` running `cmake --build` (MG-993 passed shape) | refused |
| ac03 | windows-ci.yml gains a line `cmake --preset macos-appleclang` | refused |
| ac03 | linux-ci.yml `name:` changed to `windows-ci` | refused |
