# Quickstart: plan commands (MG-686)

Prerequisite: Release build in the slot (`agent-ninja-release`), Qt bin on PATH for `midigenesis_ws`.

```sh
B=build/windows-msvc-ninja/Release
$B/midigenesis_ws create /tmp/p1 --title demo
$B/midigenesis_ws studio plan lint --mgl tests/fixtures/r6/main/songs/main-01.mgl --json          # exit 0
HEAD=$($B/midigenesis_ws studio info --project /tmp/p1 --json | ...)                                # head revision
$B/midigenesis_ws studio plan apply --mgl tests/fixtures/r6/main/songs/main-01.mgl --seed 20261203 \
    --base-revision $HEAD --project /tmp/p1 --json                                                  # exit 0, music_hash
$B/midigenesis mgl compile tests/fixtures/r6/main/songs/main-01.mgl --seed 20261203 --out x.mid --project x.mgproj
$B/midigenesis_ws import x.mgproj --into /tmp/p2 --json                                             # same score hash
$B/midigenesis_ws studio plan show --project /tmp/p1 --json                                         # attached
```

Tests: `ctest --preset agent-ninja-release -R "^(core\.r6_studio_plan_apply|cli\.r6_studio_plan)"` (Total Tests: 2).
