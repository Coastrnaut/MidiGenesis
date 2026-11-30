# CLI contracts: MG-297

## scripts/release_regression.ps1

```text
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/release_regression.ps1
    [-OutDir <dir>]            default .autonomy/evidence/MG-297/<run-id>
    [-RequireCompleteMapping]  release mode for the evidence map (final run)
    [-KeepPackage]             keep the temporary package directory
    [-Jobs <n>]                build parallelism (default 16)
```
Exit 0 and prints `release regression: clean` only when every step passed; otherwise prints
`release regression: FAILED at <step> (log <path>)` and exits 1.

## scripts/offline_probe.py

```text
python -I scripts/offline_probe.py selftest
    -> "offline_probe selftest: OK (...)" exit 0; exit 1 on any failed control
python -I scripts/offline_probe.py smoke --build-dir <dir> [--package-root <dir>] [--config Release] --out <json>
    -> "offline smoke: OFFLINE (<n> commands, 0 violations, 0 proxy attempts)" exit 0; "offline smoke: FAILED ..." exit 1
python -I scripts/offline_probe.py watch [--allow-loopback|--deny-loopback] [--expect-exit N] -- <command...>
    -> JSON record on stdout; exit 0 when no violations and expected exit, else 1
```
Exit 2: observer unavailable (connection table unreadable) or usage error.

## scripts/evidence_map.py

```text
python -I scripts/evidence_map.py check [--release] [--root <repo>] [--ledger <path>] [--out <json>] [--md <md>]
    -> "evidence map: OK (<mapped>/165 mapped, <k> unmapped)" exit 0
    -> one "ERROR <id>: <problem>" line per problem, "evidence map: FAILED" exit 1
```
Exit 2: ledger unreadable.
