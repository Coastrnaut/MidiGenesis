# MG-609 native screenshot re-capture (Round 4)

The Round 4 screenshots are actual captures of the live studio on the native Windows platform. They come from the
MG-302 tool, `tests/tools/screenshot_inventory.cpp`, now with a Round 4 pass, driven by
`tests/repo_check/r6-271/screenshot_driver.cmake` and checked by `mg_repo_check screenshot-inventory` (MG-847 moved
both out of the former Python script). The capture shows real windows on the desktop. **Only the lead runs it, and only
after the owner agrees** (the owner works on this computer over Remote Desktop). Agents and CTest never run the
capture. They run only the offscreen dry-run, which cannot show a window and writes no image.

Status: the tooling is built and checked. The capture is pending the lead's run, and the **owner visual review is
pending** (`owner-pending (MG-609)` in the manifest). Nothing here reports a human or owner result.

## What the capture covers

The same run contains the MG-302 passes and the Round 4 pass:

- **MG-302 passes** (unchanged): the classic and Studio 2.0 windows in light, dark and high contrast, every Studio 2.0
  workspace in Simple and Professional, every dock and dock tab, and every dialog reachable from a menu (each dialog is
  captured, then rejected).
- **Round 4 pass** (shell label `round4`; Studio 2.0 windows). These use mock providers only: an in-memory key store
  that holds a fake key, a scripted Claude model list that refuses the connection, and a scripted local detection that
  finds either a mock model or no server. No socket is opened. Each scenario checks that no network object exists.

| Kind | Captures | Themes |
|---|---|---|
| Round 4 dialogs | start screen (offer pending); start screen with the announced offline fallback; Connect Claude (empty key) and its result after the mock failure; local model offer (mock model); guided tour step 1; command palette (Ctrl+K); Settings window (Ctrl+,) | 3 each (the Connect Claude result: light) |
| Guided tour steps | steps 2 to 7 | light |
| Studio pages | Create, Edit, Arrange, Review (Overview) and Review > History, each in Simple and Professional, with a two-note fixture song | 3 (30 captures) |
| Review sections | every section of the Review hub (Professional) | light |
| Panels tab | the tab with its first anchor open, then every anchor (every panel of the 8 Panels groups) | 3 / light |
| Settings sections | AI, Audio and MIDI, Appearance, Keyboard, Advanced (local detection is mocked: no server) | light |
| Indicators | connection status after the fallback, the window after the fallback, the level switch in both levels, the AI activity button | light |
| Panels and menus | AI activity view, contextual AI actions toolbar and editor menu, AI song flow (Brief step), composer Session with the MG-611 tools checkbox, Roles role settings with the tools cost note | light |

The manifest maps each shot to one of the 18 Round 4 surface ids of the MG-608 gate (`r4_surface`) and, where one
exists, to an IA catalogue id (`catalogue_id`). Coverage is cross-checked against both
[the Round 3 inventory](../../../../../tools/repo_check/data/ux/inventory.json) and [the Round 4 IA catalogue](../../../../../resources/ux/ia-catalogue.json). Each
Studio 2.0 page, tab, panel, dock and dialog of the catalogue is either captured or listed with a recorded reason.
Examples of reasons: File > New song needs a window without a song workspace; the take review needs a MIDI recording;
the provider handoff dialog has no menu entry; the Round 3 dialog reasons are unchanged. Menus and areas are part of
the window captures. Actions are not screenshot subjects.

Expected size, from the offscreen dry-run of all passes on 2026-12-02: 289 planned captures (152 in the Round 4 pass),
all 18 surfaces, and 107 of 137 catalogue items planned. The other 30 are dialogs, each with a recorded reason. The
native run decides the real numbers. The dry-run plans are kept as `.autonomy/evidence/MG-609/dry-run-plan-*.json` and
are labelled `planned` (no image was written).

## Lead's commands

Before starting, get the owner's agreement and keep the Remote Desktop window restored (not minimised; a minimised
session gives single-colour captures, which are recorded as blank and never committed). The run takes a few minutes,
under the 15-minute hard limit.

```powershell
cmake --build --preset windows-msvc-release --target screenshot_inventory mg_repo_check -j 6
# 1. Check the plan offscreen first (no window, no image):
ctest --preset windows-msvc-release -R "screenshot" --output-on-failure
# 2. Native capture (windows appear on the desktop; every setting stays in temporary INI files):
cmake -DMODE=capture -DTOOL=build/windows-msvc/Release/mg_studio_tests.exe -DROOT=. -DRAW=build/screenshot-raw-609 -P tests/repo_check/r6-271/screenshot_driver.cmake
# 3. Manifest with hashes, coverage and the PNGs that fit the 5 MB budget:
build/windows-msvc/Release/mg_repo_check.exe screenshot-inventory build --feature MG-609 --raw build/screenshot-raw-609 --evidence .autonomy/evidence/MG-609/native-<UTC timestamp>
# 4. Check both manifests (MG-302 stays valid):
build/windows-msvc/Release/mg_repo_check.exe screenshot-inventory check
```

Step 3 writes `manifest.json` and a `README.md` template into the evidence folder. Edit the README to record how the
run went (for example Remote Desktop, the DPI, anything that was not reached). Keep the phrases the check needs:
Remote Desktop, native, owner-pending, MG-609, DPI, mock. After step 4 prints `MG-609 manifest OK`, commit the
evidence folder. Raw PNGs that did not fit the budget stay outside git and are identified by their SHA-256 in the
manifest.

## Checks

- `ux.screenshot_inventory_plan` runs the tool's dry-run (`--dry-run --round4-only`, offscreen forced before the
  application starts) through the CMake driver and then `mg_repo_check screenshot-inventory plan-check`. It confirms that all 18 surfaces are planned (three themes where required),
  along with every Panels group, every Settings section, the 7 tour steps, the Review sections, both levels, and every
  catalogue page, tab, panel and dock (or a recorded reason for each).
- `governance.screenshot_inventory` checks the MG-302 manifest and, once it exists, the MG-609 manifest: hashes,
  sizes, budget, labels, path leaks, Round 3 and Round 4 coverage, the 18 surfaces and their themes, and that the owner
  review is still pending. Until the capture is run it prints `MG-609 capture pending`.
- `governance.screenshot_inventory_selftest` builds synthetic MG-609 manifests and confirms that every injected defect
  is detected.

## Limitations

- The connection states use mocks; they show the interface, not a real provider result (real connects are MG-607).
- Theme captures use the studio's own token themes. A Windows contrast theme is not switched on by the run.
- The dry-run renders offscreen to prove each state is reachable. Its pixels are never kept or presented as native.
