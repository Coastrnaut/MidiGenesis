# MG-302 native on-screen screenshot inventory (2026-12-01)

**What this is.** These are native captures of real studio windows. They were taken in a Windows Remote Desktop session
on 2026-12-01 at 21:57 UTC, after the owner chose "Run now, warned" for MG-302 and MG-431. Windows appeared on the
owner's screen for about two minutes. The run used the native `windows` Qt platform (not `offscreen`) with Qt 6.11.1 and
the `windows11` style. The Windows colour scheme was dark.

**How they were captured.** `tests/tools/screenshot_inventory.cpp` ran as one batch, through
`scripts/screenshot_inventory.py capture`, under a hard 15-minute timeout (the run took about two minutes). It:
- builds the real `mg::gui::MainWindow` twice, once with the Studio 2.0 shell (the default) and once with the classic
  shell;
- shows each window on the desktop;
- captures the windows with the app's own `QWidget::grab()`;
- closes everything at the end.

What it captured:
- Both shells in the light, dark and high-contrast themes.
- Every Studio 2.0 workspace page (Compose, Edit, Arrange, Analyze, History) at both levels (Simple, Professional), in
  every theme.
- Every dock. Tabbed docks were also captured once per tab, including the 17 AI composer tabs and the 2 AI providers
  tabs.
- Every dialog the run could reach. A dialog reached from a menu command or panel button was captured, then rejected.
  ConsentDialog and PayloadInspectorDialog were constructed the way the provider panels construct them.

The rejected dialogs were opened with `QAction::trigger()` or `QAbstractButton::click()`. Nothing was accepted. The run
never moved the mouse or typed into any app.

**Renderer and DPI.**
- Renderer: the Qt Widgets raster paint engine. `QWidget::grab()` renders the live widget tree of the shown window.
- Display: one screen, 1728x1084 logical pixels, 96 logical DPI (100 %), device pixel ratio 1, 32-bit depth.
- The physical DPI that the Remote Desktop display driver reports is not meaningful. It is recorded as given.

The run also tried `QScreen::grabWindow()` of the on-screen window area, six times. Every result was all black: the
Remote Desktop session was not rendering the desktop at that moment. Those six images are listed in `manifest.json`
with `"blank": true` and their hashes. They are not committed and no claim rests on them.

**Isolation.**
- Every `QSettings` went to temporary INI files: `QSettings::setDefaultFormat(IniFormat)` with paths in a temporary
  folder.
- The journal, library, extensions folder and song workspace were temporary.
- The credential store was an empty in-memory store, never Windows Credential Manager.
- No audio device was opened. MIDI used mock ports, so no WinMM device was opened.
- The run checked that no network object existed. There were no provider calls.

Qt's widget file dialog still updated `HKCU\Software\QtProject`. That key was exported before the run and restored
from the export afterwards (`registry_changed_and_restored` in the manifest). No other registry key changed.

File pickers were pointed at an empty, neutral folder before capture, and their sidebar was limited to "My Computer".
Each picker capture records this as `capture_adjustment`. As a result, no captured image contains personal folder
names.

**Files.**
- `manifest.json` lists all 139 captures. For each one it gives the file name, bytes, SHA-256, pixel size, device pixel
  ratio, logical DPI, shell, window, dock or dialog, state and theme.
- 133 PNGs (about 2.2 MB, under the 5 MB limit) are committed next to the manifest. The 6 blank screen grabs are not.
- `inventory_coverage` cross-checks every dock and dialog in `docs/round3/ux/inventory.json`:
  - all 16 of 16 docks are captured;
  - 29 of 54 dialogs are captured;
  - each of the other 25 has a recorded reason. Most need song data or a prior choice that an unattended run must not
    make, or come from a startup or close prompt.
- `unhosted_panels` lists 23 visualization and candidate panels. They exist on main, but no studio window hosts them
  yet, so there is no window state to capture.
- CTest `governance.screenshot_inventory` checks completeness, hashes, budget, labels and path hygiene without a display.

**Automated observations, not a person's review.**
- Under the app's light theme with the dark Windows scheme, several standard dialog buttons show light text on a light
  button face, so the labels are hard or impossible to read. Affected buttons include OK, Cancel, Close, Refresh list and
  Apply budget.
- On the Edit page, an "Inspec..." element overlaps the workspace tab row.

These are only candidate findings for review.

**The person's visual review of these screenshots is owner-pending (MG-431).** Nothing here claims that a person has
looked at or approved the images.

Regenerate: build the Release `screenshot_inventory` target, then run these two commands:

```
python -I scripts/screenshot_inventory.py capture --tool <screenshot_inventory.exe> --raw <folder outside git> --models-dir models/manifests
python -I scripts/screenshot_inventory.py build --raw <same folder> --evidence .autonomy/evidence/MG-302/native-<UTC timestamp>
```

Start the capture only when the person at the computer agrees that windows will appear on the screen.
