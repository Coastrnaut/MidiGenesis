# Task-path inventory: first song (MG-1074, FR-005/FR-006)

Audited on branch `round8/mg-1074-1077-taskpaths` after the MG-1072 merge (973db358f). One interaction is one key press
or key chord sent to the window; typing the description counts as one; waiting for the compose job is not an
interaction (spec Clarifications). Counts marked "measured" are taken by `test_first_song_task_path` in the same run
and stored in `tests/fixtures/r8/mg1074/task_paths.json`; the others are counted from the code paths listed.

Dispositions: kept (unchanged), merged (its effect is now reached by another step), removed (deleted from the Simple
level or the Compose page; never a menu action, Professional action, dock or shortcut).

## Path 1: start_screen (Studio 2.0 start screen, MG-586)

| n | action | control or key | required | disposition | reason | replacement |
|---|--------|----------------|----------|-------------|--------|-------------|
| 1 | Choose how to compose | Compose offline (Tab, Space) or Compose with AI (default focus, Space) | yes | kept | the only place the online offer and its consent are made (MG-585) | - |
| 2 | Describe the song | type in the description (focus lands there) | yes | kept | the brief | - |
| 3 | Create | Ctrl+Enter | yes | kept | starts the offline job | - |
| 4 | Export | File > Export production MIDI (before) / Alt+X or Tab to Export MIDI, Space (after) | yes | merged | the page button reaches the same writer without a workspace switch or menu walk (FR-006 second case) | Compose page Export MIDI |

## Path 2: quick_start_wizard (File > New song, MG-448)

| n | action | control or key | required | disposition | reason | replacement |
|---|--------|----------------|----------|-------------|--------|-------------|
| 1 | Title and brief | type, Alt+N (Next) | yes | kept | creates a song workspace with a stored brief; different outcome from the Compose page (a workspace folder) | - |
| 2 | Provider | Alt+N (offline is preselected) | no | kept | the provider choice is recorded with the brief (consent rule) | - |
| 3 | Location | Alt+N (proposed folder) | yes | kept | where the workspace is created | - |
| 4 | Review and create | Alt+C | yes | kept | the creating step | - |

No wizard step is redundant: each one changes what is created (workspace, provider record, folder). The wizard is not
part of the Compose page path.

## Path 3: simple_compose (Compose workspace, Simple level)

| n | action | control or key | required | disposition | reason | replacement |
|---|--------|----------------|----------|-------------|--------|-------------|
| 1 | Describe | type in the description | yes | kept | the brief | - |
| 2 | Create | Ctrl+Enter | yes | kept | starts the job | - |
| 3 | Listen | Tab to Listen, Space | no | kept | optional; never required (MG-539) | - |
| 4 | Export (before) | Alt+F, M (File > Export production MIDI), folder dialog | yes | merged | same writer reached from the page | step 4 (after) |
| 4 | Export (after) | Alt+X (page key), or Tab to Export MIDI and Space; folder dialog | yes | kept | new page control (FR-001) | - |

Measured counts (describe to exported file, folder dialog replaced by the injected provider, which is not counted):
see `task_paths.json` (`before` = the menu route, `after` = the page route).

## Path 4: level_switch (Simple / Professional, MG-602)

| n | action | control or key | required | disposition | reason | replacement |
|---|--------|----------------|----------|-------------|--------|-------------|
| 1 | Switch level | Ctrl+Shift+L or the header switch | no | kept | view only; keeps the song revision; not needed for a first song | - |

## Outcome

- Removed steps: none. Every step either changes what is made or is optional; the one simplification is a merge (the
  page Export MIDI button replaces the menu walk for the same writer). An empty removal list is valid (FR-006).
- Files named by T012 (`quick_start_wizard.cpp`, `level_presenter.cpp`, `studio_shell.cpp`): untouched.
- Professional surface: checked against `tests/fixtures/r8/mg1074/professional_surface_before.txt` (SC-003).
- Human task time and friction: not evaluated (MG-1095 owns human observation).
