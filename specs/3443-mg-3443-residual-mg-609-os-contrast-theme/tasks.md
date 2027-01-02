# Tasks: MG-3443 Observed Windows contrast theme kept apart from the screenshot run's own themes

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/manifest-fields.md](contracts/manifest-fields.md)

**Feature test regex**: `^backlog\.mg_3443\.ac01$`
**Regression regex**: `^(governance\.screenshot_inventory|governance\.screenshot_inventory_selftest|ux\.screenshot_inventory_plan)$`

**Splits**: none. **Product files changed**: none (a test tool and a repository check).

**Planted faults** (self-test variants; each must print `defect <name>: detected`):
1. "os contrast in the studio theme list": `studio_themes` gains "os-high-contrast";
2. "os contrast malformed": `os_contrast.on` = "yes";
3. "os contrast without studio themes": `studio_themes` removed, `os_contrast` kept.
With the check rules of T005 removed, all three print `MISSED` and `backlog.mg_3443.ac01` fails.

## Phase 1: Setup

- [x] T001 Confirm the committed manifests under `.autonomy/evidence/MG-302/native-*/` and `.autonomy/evidence/MG-609/native-*/` have neither `studio_themes` nor `os_contrast` (read only; never edit them)

## Phase 2: User Story 1 - A reviewer tells studio themes from the Windows contrast theme (P1)

**Independent test**: `backlog.mg_3443.ac01`

- [x] T002 [P] [US1] In `tests/tools/screenshot_inventory.cpp` after line 1264, write `root["studio_themes"] = ["dark","high-contrast","light"]` and `root["os_contrast"]`: on Windows native runs read `SPI_GETHIGHCONTRAST` (`HIGHCONTRASTW hc{}; hc.cbSize = sizeof(hc)`) and write `{observed: true, on: (hc.dwFlags & HCF_HIGHCONTRASTON) != 0, scheme: lpszDefaultScheme reduced to its last component without folders or extension (never a path, so `pathLeak` cannot trip) or null when empty, source: "SPI_GETHIGHCONTRAST"}`; on query failure `{observed: false, on: null, scheme: null, source: "unavailable", reason: "the system query failed"}`; in the dry run `reason: "offscreen dry run"`; off Windows `reason: "not a Windows host"`. Read only; never call `SystemParametersInfoW` with a SET action
- [x] T003 [US1] In `tools/repo_check/checks/screenshot_inventory.cpp` `cmdBuild` (after the copy loop, line 477) set `studio_themes` from the capture or the sorted `kThemes`, and `os_contrast` from the capture or `{observed: false, on: null, scheme: null, source: "unavailable", reason: "not recorded by this capture"}`
- [x] T004 [US1] In the same file, add to `kReadme609` (lines 113-130) the line "Shot themes are the studio's own three themes; the Windows contrast state during the run is recorded separately in `os_contrast`." (new READMEs only; `readmePhrases` unchanged)
- [x] T005 [US1] In the same file, `checkManifest` (line 630): only when `studio_themes` or `os_contrast` is present, refuse with the contract messages: one without the other; `studio_themes` not exactly `["dark","high-contrast","light"]`; `os_contrast` not an object, `observed` not a boolean, `source` not "SPI_GETHIGHCONTRAST" or "unavailable", observed with `on` not a boolean or `scheme` neither a string nor null, not observed with `on` or `scheme` not null or `reason` missing or empty
- [x] T006 [US1] In the same file, `syntheticCapture` (line 941) gains `studio_themes` and `os_contrast` {observed true, on false, scheme null, source "SPI_GETHIGHCONTRAST"}; `variants()` (line 1026) gains the three planted variants above
- [x] T007 [US1] In `tests/repo_check/batches/r6-271.cmake` after line 28, inside `if(MIDIGENESIS_BUILD_QT)`: `mg_add_repo_check(NAME backlog.mg_3443.ac01 CHECK screenshot-inventory ARGS self-test PASS_REGULAR_EXPRESSION "defect os contrast in the studio theme list: detected")` and set `FAIL_REGULAR_EXPRESSION "MISSED|selftest: FAIL"`, `TIMEOUT 120`

## Phase 3: Polish

- [x] T008 Build `mg_repo_check` and `screenshot_inventory` through the build token (`--target`), run the feature regex and the regression regex; run `ctest --preset agent-ninja-product` because CMake files changed
- [x] T009 (decision 494: planted run not made) Plant-out check once by hand: comment out the T005 rules, run `backlog.mg_3443.ac01`, see it fail with three `MISSED` lines, restore; name the result in the merge note
- [x] T010 Note for the lead: a native capture under a Windows contrast theme is an owner step (the owner switches the theme on and agrees to the run; never a CTest)

## Dependencies

T001 first; T002 beside T003-T006 (different files); T003-T006 in order in one file; T007 after T006; T008-T010 last.

## Implementation strategy

One increment.
