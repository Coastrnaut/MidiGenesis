---
name: "r6-new-experiment"
description: "Scaffold, preregister, freeze and run a new offline research experiment with the Python studio client (MG-752). Argument: the experiment name (letters a-z, digits, -)."
---

# New research experiment (MG-752)

Use this in a research worktree to add an offline experiment under `docs/lab/experiments/<name>/`. Every studio call
goes through the recorded client, so the call list can later be replayed without an agent. Offline only: providers
`offline`, `mock`, `mock:<script>` or `replay:<transcript>`; no paid or remote provider, no network, 0 USD.
Reference: docs/lab/engineering/rounds/round6/operator/studio-client.md.

Replace `<name>` with the experiment name, `<bin>` with the folder of the built `midigenesis_ws` and `<evidence>` with
the folder of the built `mg_evidence` (for example `build/windows-msvc/Release`). The commands, in step order (1, 5,
6 and 7 below):

```sh
<evidence>/mg_evidence op new-experiment <name>
<evidence>/mg_evidence op freeze <name>
<evidence>/mg_evidence run --entry docs/lab/experiments/<name>/prereg.md --bin <bin>
<evidence>/mg_evidence op verify --session exp-<name> --chain --schema
<evidence>/mg_evidence op replay --session exp-<name>
```

1. Scaffold: `op new-experiment <name>` (MG-959). It writes `prereg.md` (the 23 fields of the
   docs/lab/round6/experiments-r6.md entry form, empty), `run.py` (a client template), `fixtures.json` and `results/`.
   A name that is not `[a-z0-9-]` or already exists is refused (exit 7) and nothing is written.
2. Preregister: fill every `- **Field**: value` line of `prereg.md`. `Cost class` must be `offline`.
3. Fixtures: list every file the script reads in `fixtures.json` as `{"path": <relative to the repository>, "sha256":
   <its sha256>}`. Read fixtures only through those paths.
4. Script: edit `run.py`. Call studio commands as `api.<command>(client, ..., input=..., clock=..., seed=...)`
   (`from studio import Client, StudioError, api`); pin `clock` and `seed` for repeatable results. A refused or failed
   call raises `StudioError` (`exit`, `code`, `field`) and is never retried. Avoid the lint hazards: unseeded random,
   wall-clock reads, reads not in fixtures.json, subprocess or socket use, output in set order.
5. Freeze: `op freeze <name>`. It refuses an empty field, a non-offline cost class or a fixture whose sha256 differs
   (exit 7), records the lint findings in `prereg.lock.json` (findings never refuse; until the lint scanner MG-959b is
   merged the list is empty) and fixes the sha256 of prereg.md, run.py and fixtures.json. Do not edit those files
   afterwards.
6. Run: `run --entry docs/lab/experiments/<name>/prereg.md --bin <bin>`. It refuses a file changed after freeze
   (`freeze_mismatch`, `fixture_mismatch`, exit 7) and writes `results/run.json`; exit 5 means run.py itself failed.
7. Check the record: `op verify --session exp-<name> --chain --schema` (outcome `verified`), and replay it agent-free:
   `op replay --session exp-<name>` (outcome `replayed`).
8. Commit the experiment folder (not `out/`), with the lint findings named in the write-up.
