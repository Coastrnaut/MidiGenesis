# Contract: `scripts/quality_gate.py`

```text
python -I scripts/quality_gate.py run --build-dir DIR [--config Release] [--junit FILE] [--probe EXE] [--jobs N]
python -I scripts/quality_gate.py check --build-dir DIR [--config Release] [--probe EXE] [--file PATH]
python -I scripts/quality_gate.py scan
```

- `run`: without `--junit`, runs ctest in DIR for the configuration (excluding `^governance\.quality_gate`),
  writing JUnit to the build tree; evaluates criteria; writes `docs/release/quality-gate.json` and `.md`. Prints
  `quality gate: technical <pass|fail>; release: research preview; good-music claim: not permitted`. Exit 0 when the
  report was written (whatever the verdict), 2 on tool errors.
- `check`: exit 0 and `quality gate report: OK` when consistent and fresh; 1 with one `ERROR ...` line per
  violation; 2 unreadable input.
- `scan`: runs only the two static scans and prints hits (path:line, term index, never the term); exit 1 on hits.

Never touches the network, never reads the sealed holdout or the local key file.

# Contract: `quality_probe` (CTest `core.quality_probe`)

Prints one JSON line `{"metrics": M, "role_profiles": R}` then `quality_probe: OK`.
