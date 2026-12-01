# MG-529 Accessible naming - evidence

Worktree agent run, 2026-11-30, on top of MG-528 plus the merge of main 5895357 (merge 8241aa4). MG-512..MG-526 are pending. The lead moved this feature ahead, and the divergence is recorded in the spec and plan. The track palette (MG-410) came from main. Files of the concurrent playback and instrument-preview work were not edited.

Baseline: the MG-119 smoke checked only the accessibleName property. Status labels had fixed captions as accessible names, and those captions hid the live status text. The track list showed no track colour.

Files:
- `red-phase-build.log`: both tests failed to compile with C1083 (`accessible_naming.h`, `midigenesis/pianoroll/naming.h` missing).
- `build-release.log`: full Release build (/W4 /WX), 0 warnings.
- `test_track_naming.txt`: 6/6. Colour words for 13 reference colours, every palette colour in 3 themes has words, pattern names, and the track description has all 6 parts in order.
- `test_accessible_naming.txt`: 7/7.
  - Planted defects for all 9 checked rules are reported, and fixing them clears them.
  - Window scan: 296 actionable controls (every tabbed panel raised) with 0 defects, apart from 1 explicit exclusion.
  - Dialog scan (wizard, extensions, keyboard shortcuts, consent): 29 controls, 0 defects.
  - The session status speaks its live text.
  - Track rows speak number, name, colour words, pattern, role and states, with a palette swatch, in the light and dark themes and after muting.
- `ctest-release-targeted.log`: 89/89. Covers the new suites, every GUI suite (including the updated assertions in `test_consent_dialog`, `test_key_file_panel` and `test_studio`), `studio.startup`, and all `ux.*`, `design.*`, `research.*`, `governance.*`, `docs.*` and `policy.*` tests. `ux.inventory_drift` passed after regeneration, and the inventory now records spoken names with 0 of 185 controls lacking an actionable one.
- `core-configure.log`, `core-build.log`, `core-ctest.log`: the Qt-free core preset. mg_core now contains `src/pianoroll/naming.cpp` (standard C++ only).

What the scan found and how it was fixed:
- At least 23 status labels had their text hidden by a fixed accessible name. The label naming policy (`exposeLabelText`, run at polish time for the studio window and in the stand-alone dialogs' constructors) moves each caption into the accessible description, so the live text becomes the spoken name.
- The line edit inside the shortcut key editor had no name. The MG-302 inventory caught it, and it now carries the editor's name.

Exclusion, reported for the owner: `dock:instrumentPreviewDock/QLabel:backendStatus` (label.hidden). The instrument-preview test (owned by the concurrent playback work) asserts the old caption name, so the policy skips that dock. The exclusion must keep matching a real defect, so it fails as soon as the owner fixes it.

Other notes:
- "magenta" was renamed to "fuchsia" in the colour words, because the active-scope checker forbids that word.
- Changing existing tests: in `test_consent_dialog` and `test_key_file_panel`, the status labels now have an empty accessible name and a non-empty description. That is the intended new contract.

Limitations: names were read through Qt's accessibility interface on the offscreen platform. No Narrator or Accessibility Insights run was done (MG-540). Colour words are approximate, and the track number and pattern are the exact cues. Automation is not user research.
