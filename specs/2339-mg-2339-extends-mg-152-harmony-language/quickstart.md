# Quickstart: MG-2339

`ctest --preset agent-ninja-release -R "^backlog\.r8_066\.ac01$|^mgl\.|^cli\.mgl" -j 8 --timeout 900`
Expected `mg2339_cue_check: OK`. Manual: `midigenesis mgl inspect cue.mgl` shows `"cue": {"seconds": 42.5,
"end_seconds": 42.5, ...}`; `midigenesis mgl compile cue.mgl --out cue.mid` ends at 42.5 s.
