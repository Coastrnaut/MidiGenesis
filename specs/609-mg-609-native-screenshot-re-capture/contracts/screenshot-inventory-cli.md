# Contract: screenshot inventory command line (MG-609)

## Tool

```text
screenshot_inventory --out DIR [--models-dir DIR] [--timeout-s N] [--neutral-dir DIR] [--dry-run] [--round4-only]
```

- Without `--dry-run`: native platform only (offscreen refused, exit 1); shows windows; writes PNGs + capture.json.
- `--dry-run`: forces offscreen before the application starts; writes only DIR/plan.json; exit 0 when every pass
  reached its states, 1 on an error (listed in `errors`).
- `--round4-only`: only the Round 4 pass (dry-run tests); the lead's capture never uses it.
- Exit 2: usage.

## Script

```text
python -I scripts/screenshot_inventory.py capture --tool PATH --raw DIR [--timeout 900] [--models-dir DIR]
python -I scripts/screenshot_inventory.py build --raw DIR --evidence DIR [--feature MG-302|MG-609] [--budget-bytes N]
python -I scripts/screenshot_inventory.py check [--manifest PATH] [--feature MG-302|MG-609]
python -I scripts/screenshot_inventory.py plan-run --tool PATH --out DIR [--models-dir DIR]   # dry-run + plan-check
python -I scripts/screenshot_inventory.py plan-check --plan PATH
python -I scripts/screenshot_inventory.py self-test
```

Output lines (CTest regexes):

- check: `MG-302 manifest OK ...`, then either `MG-609 manifest OK ...` or `MG-609 capture pending (lead run with
  owner agreement)`, and the final line `screenshot_inventory: OK (...)` only when every present manifest passed
  (CTest matches the final line; a failing manifest prints `screenshot_inventory: FAIL`).
- plan-check: `screenshot plan: OK surfaces=18/18 ...`
- self-test: `screenshot_inventory selftest: all N defects detected`
