# Contract: scripts/update_goldens.py

```
python -I scripts/update_goldens.py --reason TEXT [--class mcp,regression,journeys,pins] [--build-dir DIR]
       [--config Release] [--report PATH] [--root DIR] [--mcp-server "exe|arg|..."] [--cmake PATH]
python -I scripts/update_goldens.py --check-pins [--root DIR]
```
Exit codes: 0 done (report written) / pins OK; 1 a class failed (tool error, determinism value disappeared) or pin check
failed; 2 refusal (no/empty reason, unknown class, dirty tree, missing or stale binary, bad arguments) with nothing
written. Last stdout line: `update_goldens: OK <n> changed` / `update_goldens: REFUSED <why>` /
`pins: OK <files> files <literals> literals` / `pins: FAIL <n> problems`.
