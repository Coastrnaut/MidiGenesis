# MG-608 Round 4 accessibility gate

Gate over every new or moved Round 4 surface in the Studio 2.0 shell: the 15 surfaces named by the plan, scanned as 18
surface ids (the four Studio pages separately; the MG-611 tools checkbox and the Roles panel cost note separately).
Automated results come from CTest on the offscreen platform; they describe the software, not people or Narrator
speech. WCAG 2.2 criteria are design targets for this desktop studio (S410), and this report makes no conformance
statement. Owner checks are listed as pending; nothing here reports an owner or human result. The MG-541 gate
([accessibility-gate.md](../round3/performance/measured-results.md#mg-541-accessibility-gate)) is unchanged and still covers the main window.

Run: `ctest --preset windows-msvc-release -R "test_round4_accessibility_gate|round4_accessibility_gate"`.
Evidence: `.autonomy/evidence/MG-608/` (red run with the findings before the fixes, green run). Report check:
`mg_repo_check round4-accessibility-gate` (CTest `governance.round4_accessibility_gate`, self-test
`governance.round4_accessibility_gate_negative`).

## Rules (evidence class: automated)

| Rule | What is checked |
|---|---|
| focus.initial | a dialog or window opens with focus on its documented default control (Settings: on a control inside it) |
| unreachable | every visible, enabled, Tab-focusable control of the surface is visited by repeated Tab from its first control |
| trap | Tab and Shift+Tab leave every control (MG-541 rule); a one-field popup passes only when its field says how to leave and Escape closes it and returns focus |
| order | a dialog's Tab cycle moves up to an earlier row (more than 24 px) at most once (the wrap) |
| name.* | the MG-529 naming scan (missing, weak, mnemonic, role suffix, duplicate, view, dialog, toggle state, hidden label text) |
| desc.missing | every input control (line edit, text edit, spin box, combo box, list or tree view, check box) exposes a description (UI Automation help text) |
| contrast | each visible, enabled text-bearing widget's text against its background is at least 4.5:1 under the light, dark and high-contrast token palettes (disabled widgets exempt) |
| shortcut.missing | toolbar actions, which are not Tab stops, each have a key of their own |

## Automated checks

| Surface | State | Result | Measured |
|---|---|---|---|
| `start_screen` | offer pending | pass | 7 controls, 7 reachable, focus on Compose with AI, 0 traps, 0 order, 0 names, descriptions 2/2, 36 contrast rows (3 themes), 0 low |
| `connect_claude` | MOCK loopback port without a model; key empty | pass | 3 controls, 3 reachable, focus on the key field, descriptions 1/1, 15 contrast rows, 0 findings |
| `local_offer` | MOCK loopback model offered | pass | 3 controls, 3 reachable, focus on Use local model, 12 contrast rows, 0 findings |
| `connection_status` | start screen after a MOCK connection failure (fallback announced); status indicator | pass | 7 controls, focus on Compose offline, descriptions 2/2, 39 contrast rows; indicator 1 control, 3 contrast rows; 0 findings |
| `ai_song_flow` | File > Compose with AI, Brief step | pass | 2 controls, 2 reachable, 15 contrast rows, 0 findings |
| `context_ai_actions` | contextual AI toolbar shown | pass | 3 toolbar actions, each with a key (not Tab stops), 9 contrast rows, 0 findings |
| `ai_activity` | opened from its status bar button | pass | 2 controls, descriptions 1/1, 9 contrast rows; button 1 control, 3 contrast rows; 0 findings |
| `page_create` | Create page, Simple level | pass | 8 controls, 8 reachable, descriptions 5/5, 63 contrast rows, 0 findings |
| `page_edit` | Edit page, Simple level | pass | 3 controls, 3 reachable, 0 findings (editors are custom-drawn; see limitations) |
| `page_arrange` | Arrange page, Simple level | pass | 2 controls, 2 reachable, 0 findings (custom-drawn timeline; see limitations) |
| `page_review` | Review page, Approvals section | pass | 8 controls, 8 reachable, descriptions 5/5, 33 contrast rows, 0 findings |
| `panels_tab` | Panels tab, MGL editor anchor open with its help header | pass | 12 controls, 12 reachable, descriptions 5/5, 57 contrast rows, 0 findings |
| `command_palette` | Ctrl+K, empty query | pass | 1 control, focus on the search field, Escape closes it and returns focus, descriptions 1/1, 9 contrast rows, 0 findings |
| `settings_window` | Ctrl+, first section | pass | 7 controls, 7 reachable, focus inside, descriptions 4/4, 33 contrast rows, 0 findings |
| `level_switch` | Simple level | pass | 1 control, reachable, 3 contrast rows, 0 findings |
| `guided_tour` | step 1 | pass | 2 controls, focus on Next, 18 contrast rows, 0 findings |
| `composer_tools` | composer Session tab, tools checkbox on | pass | 11 controls, 11 reachable, descriptions 9/9, 18 contrast rows, 0 findings |
| `roles_cost_note` | Roles panel role settings with the tools cost note | pass | 9 controls, 9 reachable, descriptions 9/9, 69 contrast rows, 0 findings |

## Findings fixed by this gate

The red run (`.autonomy/evidence/MG-608/red-phase.log`) reported 30 findings on 6 surfaces; all are fixed in code:

- 29 input controls without a description: Create page (description, style, tempo, length, key), Review > Approvals
  (inbox list, rationale, compare-with list, comparison text), composer Session tab (genre, duration, seed, steps,
  provider calls, use provider, proposals and findings tables), Roles panel role settings (role, provider, requests,
  tokens, tools, reason, session, budget, preview) and the MGL editor shown in the Panels tab (seed, diagnostics,
  preview). Each now exposes a one-sentence description; the Roles tools switch reads its cost note
  ("More requests, about 2x the cost") as its description.
- The command palette's one search field kept Tab (a trap under the MG-541 rule). Escape already closed the palette and
  returned focus; the field now says so in its description, and the gate checks both.
- Found by the MG-606 tool-loop journey and fixed here (core, `src/ai/response_isolation.cpp`): the response isolation
  layer of the provider chain denied every tool-use turn of a structured request as malformed JSON, so the MG-611 role
  tool loop never got past its first call in the app (`.autonomy/evidence/MG-608/red-tool-loop-isolation.log`;
  regression case in `test_response_isolation`).

## Owner-available checks (evidence class: owner-walkthrough)

| Check | How | Result |
|---|---|---|
| NR-R4 | Narrator over the Round 4 surfaces: start screen to composing, Connect Claude (key field, consent text, status), local model offer, fallback announcement, AI song steps, Review page, command palette, Settings window, guided tour, Roles tools switch with its cost note; protocol as NR1..NR5 in [accessibility-review.md](../round3/evaluation/accessibility-review.md) | pending |
| HC-R4 | High-contrast walk-through of the same surfaces in the studio's High contrast theme and in a Windows contrast theme | pending |
| AX-R4 | Accessibility Insights FastPass or Axe.Windows scan of the Round 4 dialogs; the owner installs the tool, nothing downloads automatically | pending |

A tool or screen reader that is unavailable on the owner's machine gives `not performed (reason)`, never pass.

## Limitations

- Contrast is measured from each widget's resolved palette roles; colours set only in style sheets or painted by custom
  code (piano roll, timeline, the Edit and Arrange canvases) are not seen here (MG-540 L6 unchanged).
- The studio does not switch to its High contrast theme when a Windows contrast theme is turned on (MG-540 L5).
- The reading-order rule applies to dialogs only; panels inside the main window are checked for reachability and traps.
- Offscreen key routing matches Windows for Qt widgets; native file dialogs are outside the scan.
- Providers are mocks; the connected states come from scripted model lists and a loopback server, never a real model.
