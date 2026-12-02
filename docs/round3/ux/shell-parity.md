# Shell parity and default shell (MG-406)

**Decision (2026-12-01): the parity gate passed; the studio starts in the Studio 2.0 shell.** The classic studio
stays available: start it with `--shell=classic` (or `--shell classic`). `--shell=studio2` still works; an unknown
value starts the default shell and the status bar names it. Windows built in code (tests, tools) stay classic unless
they ask for Studio 2.0, so every classic test still tests the classic studio. The recorded outcome is
`shell::kStudio2IsDefault` (include/midigenesis/shell/integration.h); `test_shell_parity` fails if it disagrees with
the live comparison.

## Evidence (automated, offscreen; not a usability study)

CTest `test_shell_parity` builds a classic and a Studio 2.0 window on the same per-user settings and compares them:

| Check | Result |
|---|---|
| Named commands of the classic menu bar found in a Studio 2.0 menu | 71 of 71 |
| Key sequences differing (defaults, plus an override saved before start) | 0 |
| Classic panels shown in Studio 2.0 (directly, or in the MG-399 merged dock and tab) | 16 of 16 |
| Theme choice, reduced motion and key overrides carried classic to Studio 2.0 and back | pass |
| Every settings key either shell wrote classified by the preference table | pass |
| Dock arrangement kept per shell (neither overwrites the other; consolidated docks never come back) | pass |
| Provider entry points from Studio 2.0 through the window's single provider factory (mock adapters; offline builds nothing) | 4 of 4 (`studio_compose_local`, `models_connection_test`, `provider_studio_check`, `composer_session`) |
| End to end on a song workspace: compose offline, edit (one undo step), Arrange, Analyze, History, undo, reopen | pass |

Summary line printed by the test: `parity: 87 objects (71 commands, 16 docks), 0 missing, 0 key differences`.
Logs: `.autonomy/evidence/MG-406/`. Startup choices: CTest `core.shell_integration` (10 command lines);
`studio.startup` (default shell) and `studio.startup_classic`.

Found and fixed by the gate: a panel requested right after the window appeared could be folded away again by the
pending MG-402 automatic fit; the area holding a requested panel is now kept open until the window has room again.

## Intended differences after the Round 4 page redesign (MG-596)

The parity checks above are unchanged and still pass: every classic command keeps its route and keys, every classic
panel is still shown in Studio 2.0. These Studio 2.0-only changes are intended and tested (CTest `test_studio_pages`):

| Studio 2.0 change | Why | Classic shell |
|---|---|---|
| Four page tabs Create, Edit, Arrange, Review replace the five workspace tabs; Analyze and History are Review sections (Ctrl+4, Ctrl+5) | Owner decision 2026-12-02 (one Review page) | unchanged (no tabs) |
| View > Workspaces commands read Create, Edit, Arrange, Review, Review > History (same object names and keys) | the menu mirrors the page tabs | not present |
| The shell's second Transport > Return to start entry is gone; Return to start (Ctrl+Home) and the header To start button remain | one command per task (IA catalogue: retired) | unchanged |
| Panels shown per page follow the IA catalogue (page table in `src/shell/layout.cpp`); the MGL plan, Generators, Roles and AI providers open from View > Panels (mirror) and the Panels tab instead of the Compose layout | no primary task depends on the View menu; the rest are anchored | unchanged |
| Region locks, arrangement templates, AI work overlay and timeline comparison are hosted on Edit, Arrange and Review > History | built panels that no menu reached | not present |
| A top-level tab bar Studio and Panels (Ctrl+Tab, View > Studio or Panels tab); the Panels tab moves a panel there and back (MG-597) | owner request 2026-12-01 and decisions 2026-12-02 | not present |
| Quality, Evaluation, Variations and Compare open in the Review page (MG-600 hub sections) instead of their own docks, which say "Moved to Review" | one Review page (owner decision 2026-12-02) | unchanged (own docks) |
| Saved Studio 2.0 page layouts of version 399 are discarded once (version 596) | stale arrangements would hide the page panels | `window/state` untouched |

## Preferences

One per-user settings store for both shells (no copies):

| Settings | Shared | Note |
|---|---|---|
| `keymap/` | yes | key overrides (MG-527 editor) |
| `ui/` | yes | theme choice, reduced motion, follow playhead, text scale |
| `midi/`, `export/` | yes | MIDI devices, export assistant |
| `network/`, `consent/`, `studio/` | yes | network mode and endpoints, consent, provider and model choices |
| `window/geometry` | yes | the same main window |
| `window/state` | classic only | classic dock arrangement |
| `window/studio2/state` | Studio 2.0 only | Studio 2.0 dock arrangement (beside its per-workspace layouts) |
| `shell/`, `viewSession/` | Studio 2.0 only | workspace, level, layouts, folds, splitters, undocked windows, per-song views |

Settings written by older builds keep working: a missing key means the default. Credentials are never part of these
settings, and nothing here enters a song.

## Limits

- Reachability and key equality are checked automatically on the live windows; comfort and discoverability for people
  are not measured (no participant study in scope).
- Real-monitor and real-provider runs remain owner-pending as recorded by MG-402, MG-405 and the provider features.
