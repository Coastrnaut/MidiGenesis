# Quickstart: lab commands (MG-720)

Build Release (agent: `agent-ninja-release`), then from the build output directory:

```text
midigenesis_ws studio lab arm --arm A0 --prompt "calm piano in D minor 80 bpm" --seed 7 --json
midigenesis_ws studio lab arm --arm P-text --prompt "calm piano in D minor 80 bpm" --seed 7 --out p.mid --json
midigenesis generate --prompt "calm piano in D minor 80 bpm" --seed 7 --out g.mid     # same bytes as p.mid
midigenesis_ws studio lab plant --song tests/fixtures/r6/main/songs/main-01.mgl --transform transpose --level 2 --seed 11 --out planted.mgproj --labels-out labels.json --json
midigenesis_ws studio lab detect --song planted.mgproj --detector motif --labels labels.json --json
midigenesis_ws studio lab rank --pool <dir of .mgl songs> --ranker pareto --json
midigenesis_ws studio lab retry --script tests/cli/studio/lab/fixtures/retry-script.json --json
```

Validation: `ctest --preset agent-ninja-release -R "^cli\.r6_studio_lab_"` (both named tests run every command twice
and compare bytes, check exit 2 for unknown names and the generate byte equality).
