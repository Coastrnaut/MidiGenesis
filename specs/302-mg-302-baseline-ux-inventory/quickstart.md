# Quickstart: MG-302 Baseline UX inventory

1. Build: `cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release`.
2. Regenerate (after an intended UI change): `python -I scripts/ux_inventory.py generate --tool out/build/windows-msvc/tests/Release/ux_inventory.exe` (Qt bin directory on PATH).
3. Drift check: `ctest --preset windows-msvc-release -R ux.inventory` -> both tests pass; edit one action text in `inventory.json` -> `ux.inventory_drift` fails naming it.
4. Screenshots: `python -I scripts/ux_inventory.py screenshots --tool ...` -> PNGs + manifest labelled "actual".
5. Read `docs/round3/ux/inventory.md` and `baseline-review.md`.
