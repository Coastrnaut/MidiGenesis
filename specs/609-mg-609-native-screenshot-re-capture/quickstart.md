# Quickstart: Native screenshot re-capture (MG-609)

## Agent / CI validation (no window, no network)

```powershell
cmake --build --preset windows-msvc-release --target screenshot_inventory -j 6
ctest --preset windows-msvc-release -R "screenshot" --output-on-failure
```

Expected: `ux.screenshot_inventory_plan` (dry-run + plan-check: `screenshot plan: OK surfaces=18/18`),
`governance.screenshot_inventory` (`screenshot_inventory: OK`, MG-609 pending until captured),
`governance.screenshot_inventory_selftest` (all defects detected).

## Lead capture (only with the owner's agreement; windows appear on the desktop)

See [docs/round4/screenshots.md](../../docs/round4/screenshots.md) and the [CLI contract](contracts/screenshot-inventory-cli.md).
After the build: `python -I scripts/screenshot_inventory.py check` prints `MG-609 manifest OK` and the owner visual
review stays `owner-pending (MG-609)`.
