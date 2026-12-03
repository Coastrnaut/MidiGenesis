# MG-541 Accessibility gate

Gate over the accessibility phase MG-527..MG-541 in both studio shells: the classic window and the Studio 2.0 shell
(both levels, every workspace page). Automated results come from CTest on the offscreen platform with pinned system
preferences; they describe the software, not people or Narrator speech. WCAG 2.2 criteria are design targets for this
desktop studio (S410), and this report makes no conformance statement. Owner checks are listed as pending; nothing
here reports an owner or human result.

Run: `ctest --preset windows-msvc-release -R "accessibility_gate|accessibility_claims|accessibility_review"`.
Evidence: `.autonomy/evidence/MG-541/`.

## Automated checks (evidence class: automated)

| Check | Shell or theme | Result | Measured | Test |
|---|---|---|---|---|
| Keyboard traps (Tab and Shift+Tab leave every focusable control) | classic | pass | 171 controls, 0 traps | `test_accessibility_gate` |
| Keyboard traps | Studio 2.0 (2 levels x 5 pages, docks raised) | pass | 205 controls, 0 traps | `test_accessibility_gate` |
| Space presses the focused button; Play/Pause from elsewhere | classic | pass | 67 buttons, 0 without Space | `test_accessibility_gate` |
| Space presses the focused button; Play/Pause from elsewhere | Studio 2.0 | pass | 80 buttons, 0 without Space | `test_accessibility_gate` |
| Accessible names (MG-529 scan) | classic | pass | 0 defects | `test_accessibility_gate`, `test_accessible_naming` |
| Accessible names (MG-529 scan) | Studio 2.0 | pass | 0 defects | `test_accessibility_gate` |
| Colour-only status (MG-532 cue audit) | light, dark, high contrast | pass | 32 states each, 0 colour-only pairs | `test_accessibility_gate`, `test_noncolor_cues` |
| Token contrast, text 4.5:1 and non-text 3:1 targets (MG-533) | light, dark, high contrast | pass | 20 rows each, 0 failing | `test_accessibility_gate`, `test_contrast_audit` |
| Focus order and visible focus (MG-528) | both | pass | see its evidence | `test_focus_traversal` |
| Keyboard-only first song, listening optional (MG-539) | Studio 2.0 | pass | 0 pointer events | `test_first_run_accessibility` |
| Expected announcements match the accessibility tree (MG-540) | both | pass | 21 and 9 rows | `test_accessibility_review` |
| Unsupported accessibility claims in docs, accessibility specs and studio strings | repository | pass | 0 claims | `governance.accessibility_claims` |

Found and fixed by this gate: before MG-541, Space on a focused button ran Play/Pause instead of pressing the button
(67 buttons in the classic window, 27 in the Studio 2.0 shell's first scan; red-phase log). The application-wide
ButtonSpaceGuard now gives Space to the focused, enabled button only.

## Owner-available checks (evidence class: owner-walkthrough)

| Check | How | Result |
|---|---|---|
| Narrator journeys NR1..NR5 (MG-315 W7, A4, A5, A6) | [accessibility-review.md](../evaluation/accessibility-review.md) | pending |
| High-contrast journeys HC1..HC3 (MG-315 A3) | [accessibility-review.md](../evaluation/accessibility-review.md) | pending |
| Accessibility Insights FastPass (MG-315 A8) | owner installs the tool; nothing downloads automatically | pending |

A tool or screen reader that is unavailable on the owner's machine gives `not performed (reason)`, never pass.

## Advisory findings and limitations

- The studio does not switch to its High contrast theme when a Windows contrast theme is turned on (MG-540 L5).
- Custom-drawn surfaces (piano roll, timeline) use the studio's token colours, not Windows contrast colours (MG-540 L6).
- The approval inbox with reject is not built yet, so a reject journey cannot be checked (MG-540 L2).
- Dialogs are covered by their own feature tests (MG-528, MG-529) rather than by this gate's trap scan.
- Offscreen key routing matches Windows for Qt widgets; native dialogs (file dialogs) are outside the scan.
