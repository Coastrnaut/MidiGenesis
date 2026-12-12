# F23 planning note: progressive controls, accessibility and producer tasks

Static planning only (no MG ids yet, no Spec Kit, no build, no GUI run). Branch `round8/plan-f07-f08`, cut from
round8/integ e2e2415c6. Line numbers are at that commit.

## 1. Scope

Plan handle R8F23 (master plan §6), phase 2C/6A. Entry F20, F13, F22 (early). Owner/reviewer: Studio UX and
independent QA. Audit existing workspaces and shortcuts, remove redundant steps, keep professional controls. Task
paths: first song, import+lock, arrange, repair, export. Keyboard focus, accessible names, layout, cancel, recovery.
Plain-language controls only when their note effect is understandable. Real owner/volunteers only; no paid or
simulated participants.

Acceptance references (§6.2):
- **R8F23-AC01** first task: no account/project; offline compose, audition, export; real time/completion/friction;
  no simulated participant (also the shared execution of R8F12-AC06).
- **R8F23-AC02** develop idea: owned synthetic hook; import, lock, accompany, accept, undo; hook exact, scope clear;
  stale revision handled.
- **R8F23-AC03** keyboard: core tasks keyboard only; focus and accessible names; focus loss tested.
- **R8F23-AC04** layout: small window, platform fonts, switch modes/panels; no critical control unreachable;
  assistive tech marked unverified when absent.
- **R8F23-AC05** recovery: invalid brief or export failure; cause and action clear, project intact; no hidden resend.
- **R8F23-AC06** plain controls: an approved "more space" control; compare actual selected notes; effect understandable,
  locks unchanged; ambiguity disclosed.

Exit: real task completion/time/friction/kept music; automated and assistive-tech/manual results kept apart; no
invented participants or success quota; a usable fallback stays.

## 2. Current code facts

- Shell model: five workspaces Compose, Edit, Arrange, Analyze, History and two levels Simple/Professional
  (include/midigenesis/shell/presentation.h:27-37). Level switch view-only, Ctrl+Shift+L, Professional docks hidden
  at Simple and restored later (src/gui/level_presenter.h:1-12; level_presenter.cpp 103 lines). Critical controls per
  workspace: `criticalControls` (include/midigenesis/shell/responsive.h:95).
- Large UI files: src/gui/mainwindow.cpp 2,087 lines (classic window), src/gui/studio_shell.cpp 2,138 (Studio 2.0
  shell), src/shell/inspector.cpp 325 (context inspector, MG-398), src/gui/quick_start_wizard.cpp 348,
  src/gui/export_assistant_dialog.cpp 214. src/gui has 280 files.
- Accessibility: 782 `setAccessibleName` calls in src (most in src/gui/panels.cpp 75, plan_editor_panel.cpp 31,
  generator_browser.cpp 22); 167 `QKeySequence`/`setShortcut` sites, 70 in mainwindow.cpp.
- Export entry points: mainwindow.cpp:328-332 (export assistant, MG-524), :710 (bundle folder dialog), :714-715
  ("Export production MIDI...", MG-295).
- Regenerate selection: mainwindow.cpp:1668-1684 (owned by F14, see below).
- No "more space" or similar plain-language control exists today (grep for "more space"/"moreSpace" finds nothing).
- Existing automated tests (tests/gui, 181 files, offscreen): test_accessibility_gate (keyboard traps, Space on buttons,
  naming scan in both shells, MG-541), test_round4_accessibility_gate, test_accessible_naming, test_focus_traversal,
  test_keyboard_journey (KJ-01..KJ-21 key-only journey, MG-568; its catalogue lives in a docs file,
  docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md, which F07 should note), test_keyboard_action_map,
  test_shortcut_help, test_responsive_layout (1280x720 at scale 1, 1.5, 2; MG-402), test_first_run_accessibility,
  test_quick_start_wizard (cancel creates nothing, occupied folder refused, MG-448), test_studio_recovery (MG-346),
  test_export_assistant, test_composer_journey. Core-side: tests/core_standalone/pianoroll_keyboard_check.cpp,
  pianoroll_focus_check.cpp, accessible_arrangement_check.cpp, composer_access_check.cpp.
- So F23 is mostly audit, task paths and gaps, not new accessibility infrastructure.

## 3. Proposed design

### 3.1 Audit first (no code)

One table per task path (first song, import+lock+accompany, arrange, repair, export): steps, clicks/keys, dialogs,
existing test that covers it, gaps. Done from the code and an offscreen run of the existing journeys, not from guesses.
Remove a step only when the table shows it is redundant; keep Professional controls reachable.

### 3.2 Task-path fixes (small, reuse existing widgets)

- First task (AC01): quick-start wizard offline default already exists; make audition and export reachable from the
  result without leaving Compose (one action each, reuse export assistant and audition).
- Develop idea (AC02): import hook, lock, accompany, accept/undo use the workspace service and F14 regeneration; F23
  adds only the visible scope (which bars/tracks change) and the stale-revision message.
- Recovery (AC05): invalid brief and export failure show cause and next action in one place (status/alert), project
  untouched; no provider call on retry unless the user asks (offline default; no resend).
- Plain control (AC06): only after the owner approves the control; it maps to an existing generator option with a
  shown before/after note diff of the selection; locks unchanged. Ambiguity shown in the tooltip/report.

### 3.3 Accessibility checks extended, not replaced

- Extend the naming scan and focus traversal to new and changed controls; add a keyboard-only test for each task path
  (reuse the KJ journey harness).
- Layout: add a small-window case (for example 1024x640) to test_responsive_layout and a large platform font case;
  record assistive-tech results (Narrator/NVDA) only when a person ran them, else "not run".

### 3.4 Human task sessions (6A)

Owner (and volunteers if any) run the task paths with real files; record time, help needed, kept material,
frustration and next improvement; automated results are reported separately. No participant counts or quotas.

## 4. File ownership and shared-file write order

F23 touches: `src/gui/quick_start_wizard.cpp`, `src/gui/export_assistant_dialog.cpp`, `src/gui/level_presenter.cpp`,
`src/gui/studio_shell.cpp` (task actions, labels, focus order), `src/shell/responsive.*` (critical controls, layout
rules), the UI parts of `src/shell/inspector.cpp`, `src/gui/mainwindow.cpp` except `regenerateSelection`
(:1668-1684, F14) and except the export functions until F11/F22 land, accessibility tests in `tests/gui/` (new task
journey tests; extensions to the gate, layout and naming tests).

Shared files and order:
- `src/gui/mainwindow.cpp`: F14 first (regenerateSelection only), then F13 if it adds a findings hook, then F23 last
  for the rest of the UI. F11/F22 do not edit it.
- `src/shell/inspector.cpp` / `include/midigenesis/shell/inspector.h`: F13 first (data and findings display), F23
  after (layout, names, focus).
- `src/export/package.cpp`, `production_midi.cpp`: F23 does not edit them; it consumes F11's options (replace consent)
  and F22's checklist text through the dialog.
- Export dialog wiring: after F11 (consent option) and F22 (checklist), F23 updates
  `export_assistant_dialog.cpp` and the mainwindow export actions.
- `src/orchestration/variant_jobs.cpp` is F14/F20; F23 does not edit it.

## 5. Predecessors

F20 (audition, alternatives), F13 (findings in the inspector), F14 (scoped regeneration and stale revision refusal),
F22 early (export checklist and fallback), F11 (export consent). The keyboard-journey catalogue doc move is F07/F43.

## 6. Independent oracle and test plan

- AC01/AC02 automated part: offscreen key-only journeys with temporary workspaces; the resulting MIDI read with the
  independent SMF oracle (tests/oracles/fileformat) to check the hook's notes are exact and locked notes unchanged.
- AC03: focus traversal and naming scan on every control a task path uses; focus loss case (dialog closes, focus
  returns to the invoking control).
- AC04: responsive layout at the small window and large font; critical controls visible and not clipped.
- AC05: fault injection (invalid brief JSON, export folder read-only, disk full through F08's hook): message names
  cause and action; project hash unchanged; provider mock records zero sends.
- AC06: before/after note lists of the selection computed by the oracle, not by the UI; locks compared.
- Human parts: recorded observation sheets with files and times; "not run" when nobody ran them.

## 7. Risks

- mainwindow.cpp and studio_shell.cpp are large and shared; small scoped edits and the write order above avoid
  conflicts.
- Removing a step can remove a professional's shortcut; keep every action in the command palette and menus.
- Human evidence is easy to overstate; label automated vs manual results.
- Two shells (classic window and Studio 2.0) double the test work; F23 should ask whether the classic window stays
  (open question 1).

## 8. Proposed MG groupings

1. **Task-path audit and redundant-step removal**: audit tables, first-song path with audition/export in Compose
   (AC01 automated part).
2. **Develop-idea path**: import, lock, accompany, accept/undo scope display and stale-revision message (AC02).
3. **Keyboard and layout extensions**: task-path keyboard journeys, focus-loss cases, small window and large font
   (AC03, AC04).
4. **Recovery messages**: invalid brief and export failure with cause/action, project intact, no resend (AC05).
5. **Plain control and human task sessions**: the approved "more space" control with note diff (only after owner
   approval), and the recorded owner task sessions (AC06, AC01/AC02 human parts, R8F12-AC06).

## 9. Open questions (recommended default)

1. Keep both shells (classic window and Studio 2.0) for Round 8? Default: keep both; F23 changes Studio 2.0 first and
   keeps the classic window working, not improved.
2. Which plain-language control does the owner approve first? Default: "more space" on the selected bars, mapped to an
   existing density option, shown with a note diff.
3. Small-window size for the layout test? Default: 1024x640 logical at scale 1.
4. Assistive tech: run Narrator once with the owner, or report "not run"? Default: report "not run" unless the owner
   runs it.
5. Should audition and export be reachable at Simple level from Compose? Default: yes, as two visible actions.
