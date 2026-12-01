# Quickstart: MG-568

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16 --target test_keyboard_journey
$env:MG_KEYBOARD_JOURNEY_REPORT = "$PWD/.autonomy/evidence/MG-568/keyboard-journey.json"
ctest --preset windows-msvc-release -R "keyboard_journey" --output-on-failure
python -I scripts/keyboard_journey_check.py
python -I scripts/keyboard_journey_check.py --self-test
```

Expected: `test_keyboard_journey` passes with 0 pointer events in both shells and every failed step matching an open
register entry; the checker prints `keyboard_journey_check: OK`; the self-test reports every planted defect caught.
Owner checks stay pending until the owner fills a record in `docs/round3/evaluation/records/`.
