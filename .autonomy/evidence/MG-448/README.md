# MG-448 Quick-start flow: evidence

Worktree agent run on 2026-12-01, on top of the MG-447 commit (main 93299632 + MG-447).

## Red phase

- `red-phase-build.log`, `red-phase.log`: `include/midigenesis/composer/quickstart.h`, `core.composer_quickstart` and
  `test_quick_start_wizard` were written first; with stub implementations both built and failed (`core.composer_quickstart`
  at the draft round trip; the wizard test on a missing control).

## Build

- `build-targets.log`: the two targets after the implementation (one MSVC escape warning in a test literal was fixed;
  the final build is clean).
- `configure.log`, `build-release.log`: full Release build with /W4 /WX, exit 0, no warnings (the tree also held the
  MG-449 template red-phase stubs, which compile and are not part of this commit).
- `core-build-debug.log`, `ctest-core-debug.log`: Qt-free core preset; `core.composer_brief`, `core.composer_quickstart`
  (and the not yet registered-for-commit composer files) 3/3 passed.
- `arch-check.log`: clean.

## Tests

`ctest-release-targeted.log` (78 tests: `core.composer_*`, `test_brief_panel`, `test_quick_start_wizard`,
`test_simple_mode`, `core.shell_simple`, provider profile suites and all `governance.*`, `docs.*`, `research.*`, `ux.*`):
78/78 passed (after the capability rows and the regenerated UX inventory for the new folder dialog).

`core.composer_quickstart` (Qt-free): draft round trip and refusals (schema, unknown key, secret-looking provider field,
long title); folder names (reserved characters, CON/con/NUL.txt/COM1/LPT9, trailing dots and spaces, empty, 80-character
cap on a code point boundary, Unicode kept); locations (relative, `C:songs`, dot components, UNC warning, five
synchronised-folder names, 240-byte cap, reserved component, occupied folder, existing workspace, empty folder
accepted); provider options equal the registry with offline first and the only default; a missing profile is refused
with the MG-483 message (never substituted); provider choice round trip; the step machine (refusals per step, Back,
Create only on Review, cancel); the brief and provider choice stored in ONE checkpoint before a ticket is taken; a
failing or read-only store gives an error and nothing to generate from.

`test_quick_start_wizard` (offscreen; per-user settings in a temporary INI file; temporary parent folder): naming scan
clean; offline first and selected, plan-now on; cancelling on each of the 4 steps creates nothing on disk and a new
wizard shows the same title, description, folder and provider; Create song with three Next presses: when planning is
requested the song folder, `workspace.sqlite`, `composer.brief` and `composer.provider` exist and the ticket hash equals
the stored brief; transport counters unchanged; the kept draft is cleared; an occupied folder is refused on the location
page with its file untouched and nothing requested; a malformed kept draft starts empty with a notice; a missing
provider profile is reported and offline stays selected; every wizard control takes keyboard focus; with planning
skipped by the host the song exists and its brief is there after reopening.

## Spec Kit

- Analyze (`analyze.md`): 0 critical, 0 high (2 medium, 1 low).
- Converge: one task appended (T014, kept-draft recovery and keyboard coverage) and implemented.
- Checklists left unchecked for the lead: requirements.md 0/16, quick-start-flow.md 0/25.

## Limitations

- The wizard is not wired into the Studio 2.0 shell or the classic File menu (seam for MG-402..406).
- Folder checks are string rules plus existence facts; permission and disk errors are reported at creation (covered in
  the core check by a failing saver, not by a real permission error).
- No provider was contacted; no usability claim is made from automation.

## Amendment 2026-12-01: File > New song... in the Studio 2.0 shell (gap of the MG-553 journey)

The new-user journey recorded a gap: no in-app command created a song workspace from a first launch. The spec placed
the wizard as a dialog with a "New song" entry as a shell seam; it is now File > New song... (Alt+F, W; `actionNewSong`,
directly after File > New). It opens the quick-start wizard on the window's document when no song is open (window
modal); with a song open it says so in the status bar and opens nothing (the wizard itself also refuses then). Create
song attaches and saves the song workspace before anything is generated; "Start planning now" opens the AI composer's
plan editor on the stored brief (MG-466 brief-to-plan mapping). Limitation: the window's autosave pause uses the
document default rather than the `--autosave-debounce` launch option. Test (written first): `test_journey_followups`
(newSongCommandOnFirstLaunch); the MG-553 default-launch journey now creates the workspace with the wizard before
composing. Keyboard map and capability map updated. Also recorded in `docs/round3/migration.md`.
