# Quickstart: MG-5374

Build `mg_studio_tests` (preset `agent-ninja-release`), then with `QT_QPA_PLATFORM=offscreen`:

```text
ctest --preset agent-ninja-release -R "mg_5374|mg_5373|mgl_editor|composer_workbench"
```

By hand: open a song made from a plan, change the name of a part in the MGL window and press Dry run; the first line of the preview is the one of [contracts/line.md](contracts/line.md). Paste the same plan into the workbench: the line
stands under the field before Load plan is pressed.
