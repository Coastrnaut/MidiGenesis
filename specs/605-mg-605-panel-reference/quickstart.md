# Quickstart: MG-605 validation

```powershell
python -I scripts/panel_reference.py --write     # regenerate after a catalogue change
python -I scripts/panel_reference.py             # expect "... 0 defects"
python -I tests/scripts/test_panel_reference.py  # expect "panel reference selftest: all N defects detected"
cmake --preset windows-msvc                      # registers the CTest entries
ctest --preset windows-msvc-release -R "^docs\.panel_reference"
```

Expected: both tests pass; running `--write` again leaves `git status` clean.
