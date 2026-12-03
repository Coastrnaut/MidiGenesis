# MG-568 Keyboard-only journey and owner accessibility walkthrough

## Status

Automated part run on the offscreen platform (evidence class: automated). Owner part prepared, not performed: every
owner check below is `pending`. This is automation and an owner checklist, not a usability study; no
human-participant study is required (owner decision OD-E1 in [protocol.md](protocol.md)). Validate with
`python -I scripts/keyboard_journey_check.py` (CTest `governance.keyboard_journey`, negative self-test
`governance.keyboard_journey_negative`); the journey is CTest `test_keyboard_journey`. Feature notes:
[specs/568-mg-568-accessibility-usability-test](../../../../../../specs/568-mg-568-accessibility-usability-test/spec.md).

## How to run

```powershell
cmake --build --preset windows-msvc-release -j 16 --target test_keyboard_journey
$env:MG_KEYBOARD_JOURNEY_REPORT = "$PWD/keyboard-journey.json"   # optional JSON step report
ctest --preset windows-msvc-release -R "keyboard_journey" --output-on-failure
```

The test opens the classic window (`--shell=classic`) and the Studio 2.0 shell offscreen, one at a time, and walks the
21 steps below with key events only. Each step is recorded as passed or failed with what was seen, and the journey
goes on after a failure; a step whose prerequisite failed is recorded as failed "blocked by KJ-nn". An application
event filter counts pointer input (mouse buttons, double clicks, wheel, tablet, touch); the count must be 0. Commands
without a key are run through the command palette (Ctrl+K, type, Enter). The save dialog is replaced by an injected
path (the Save command itself is production code). The test passes only when, for each shell, the failed steps equal
the `open` rows of the failure register below: a new failure without a row fails the test, and so does an `open` row
whose step now passes (close the row when a fix lands).

## Step catalogue

Journey references: W1 and W3 are MG-315 walkthroughs (W7 asks for them without a mouse), NR2 and NR5 are the MG-540
Narrator scripts.

| Step | Journey | What | Keys (classic / Studio 2.0) | Passes when |
|---|---|---|---|---|
| KJ-01 | W1 | Describe the first song | Ctrl+G, type / type on first run | the description field has focus and the text |
| KJ-02 | W1 | Create it offline | Tab to the accept button, Space / Ctrl+Enter | the song has notes |
| KJ-03 | W1 | Open the editor | always shown / Ctrl+2 | the piano roll is shown (Edit workspace) |
| KJ-04 | NR2 | Reach the Tracks panel | F6 | focus is in the Tracks panel |
| KJ-05 | NR2 | Make another track active | Down, Enter | the panel reports a track activation |
| KJ-06 | NR2 | Reach the piano roll | F6 | focus is on the piano roll |
| KJ-07 | NR2 | Put a note under the note cursor | Ctrl+Right | a note is selected by the key |
| KJ-08 | NR2 | Switch the active track in the roll | Alt+Down | the roll's active track changes |
| KJ-09 | W1 | Play | Space | the transport plays (no audio device needed) |
| KJ-10 | W1 | Stop | period | the transport stops |
| KJ-11 | W1 | Save | Ctrl+S | the song is written and no longer marked unsaved |
| KJ-12 | W3 | Open the composer workbench | Ctrl+K, "Composer workbench", Enter; F6 if focus is elsewhere | focus is in the workbench |
| KJ-13 | W3 | Load an MGL plan | Tab to the Plan tab and plan text, type, Tab to Load plan, Space | the stored plan is shown, no diagnostics |
| KJ-14 | W3 | Generate offline proposals | Tab to the Proposals tab and Generate proposals, Space | proposals exist |
| KJ-15 | W3 | Select a proposal | Tab to Proposals, Down | a proposal is selected |
| KJ-16 | W3 | Compare it | Tab to Compare, Space | the preview is shown |
| KJ-17 | W3 | Audition the candidate | Tab to Audition candidate, Space | the transport plays the candidate |
| KJ-18 | W3 | Reject the proposal | Tab through the window | a control named Reject is reached |
| KJ-19 | NR5 | Open the keyboard reference | F1 | the dialog is open with focus in its search field |
| KJ-20 | NR5 | Search it | type "save", Down | fewer rows are shown and focus is in the table |
| KJ-21 | NR5 | Close it | Escape | the dialog closes and focus returns to where it was |

## Automated result

Latest run: 2026-12-01, MG-568 follow-up (owner "Fix a11y findings") on a worktree branch based on fba6c869 (Release,
Qt 6.11.1, offscreen platform, Windows 11 x64). Raw output and JSON step report:
`.autonomy/evidence/MG-568/followup-20261201/`. Every step passes in both shells; KJ-F1..KJ-F7 are closed.

| Shell | Steps | Passed | Failed | Pointer events | Evidence class |
|---|---|---|---|---|---|
| classic | 21 | 21 | 0 | 0 | automated |
| studio2 | 21 | 21 | 0 | 0 | automated |

First run (2026-12-01, branch based on 04673b17, this feature's files): classic 16 of 21, studio2 19 of 21, the failed
steps being KJ-F1..KJ-F7. Raw output: `.autonomy/evidence/MG-568/test_keyboard_journey.txt`; JSON step report:
`.autonomy/evidence/MG-568/keyboard-journey.json`.

Harness adjustments (not user input, same as the MG-314 baseline): the offscreen platform does not activate a new
dialog window or hand activation back when one closes, so the test activates the window a desktop would activate; the
test waits briefly after a song is created so queued panel updates run (a person never presses the next key within
microseconds); the save dialog is replaced by an injected path. No pointer event is sent or received.

## Failure register

Every failing step of the latest automated run, in both shells. `open` rows are expected to fail now; the test fails
when a step fails without an open row or when an open row's step passes (then set it to `closed`, keep the row).
Owner feature is the feature whose scope would fix it.

| ID | Shell | Step | Observed (automated, offscreen) | Owner feature | Status |
|---|---|---|---|---|---|
| KJ-F1 | classic | KJ-07 | The classic piano roll has no note cursor: Ctrl+Right selects nothing, and its note keys (arrows, +/-, Delete) act only on a note selected with the pointer. The Studio 2.0 layered roll passes this step. Fixed (follow-up): the classic roll has the MG-530 note cursor (Ctrl+arrows, Esc). | MG-530 | closed |
| KJ-F2 | classic | KJ-08 | The classic piano roll has no key for switching the active track (Alt+Down does nothing); the Tracks panel route (KJ-05) works. Fixed (follow-up): Alt+Down/Alt+Up switch the classic roll's active track; the Tracks panel row follows. | MG-530 | closed |
| KJ-F3 | classic | KJ-18 | No Reject control can be reached: the composer workbench offers Approve but no Reject, and the MG-454 approval inbox panel is not added to the window. Fixed (follow-up): the composer workbench has Reject next to Approve (Tab reaches it). | MG-454 | closed |
| KJ-F4 | studio2 | KJ-18 | Same as KJ-F3 in the Studio 2.0 shell. Fixed (follow-up): same workbench Reject in the Studio 2.0 shell. | MG-454 | closed |
| KJ-F5 | classic | KJ-20 | In the keyboard reference, Down keeps focus in the search field (the filter works: 4 rows for "save"); MG-540 NR5 step 2 expects Down to move into the table. Fixed (follow-up): Down in the search field moves to the first shown row. | MG-538 | closed |
| KJ-F6 | studio2 | KJ-20 | Same as KJ-F5 in the Studio 2.0 shell. Fixed (follow-up): same in the Studio 2.0 shell. | MG-538 | closed |
| KJ-F7 | classic | KJ-21 | After Escape the dialog closes but focus goes to the arrangement timeline, not to the control that had focus before F1 (the proposal list); the dialog does not remember it. In the Studio 2.0 shell focus did return. Seen offscreen; the owner pass KB1 should confirm it on Windows. Fixed (follow-up): the reference remembers the control focused at F1 and gives focus back on close. | MG-538 | closed |
| KJ-F8 | studio2 | KJ-12 | View > Composer workbench (run from the command palette) showed the AI composer dock, but the automatic panel fit folded the right area away again, so focus never reached the workbench and KJ-13..KJ-17 were blocked. Cause: the command skipped the "bring a folded area back" step that View > Panels does. Fixed in this feature (`src/gui/mainwindow.cpp`); the step passes since. | MG-402 | closed |

## Owner checks

Owner-only real validation on the owner's own machine (real Windows platform, not offscreen). An agent never performs
these or reports their result. A tool or screen reader that is not available gives `not performed (reason)`, never a
pass.

| ID | Check | How | Evidence class | Status |
|---|---|---|---|---|
| KB1 | Keyboard-only pass of KJ-01..KJ-21 on the real platform, mouse unused (MG-315 W7 step 1, A4) | this catalogue; note every step that cannot be done and compare with the register | owner-walkthrough | pending |
| NR1 | Narrator: first song | [accessibility-review.md](accessibility-review.md#nr1---first-song-with-narrator) | owner-walkthrough | pending |
| NR2 | Narrator: tracks and the layered piano-roll note list | [accessibility-review.md](accessibility-review.md#nr2---tracks-and-the-layered-piano-roll-note-list) | owner-walkthrough | pending |
| NR3 | Narrator: review a proposal in the workbench | [accessibility-review.md](accessibility-review.md#nr3---review-a-proposal-in-the-workbench) | owner-walkthrough | pending |
| NR4 | Narrator: alerts without moving focus | [accessibility-review.md](accessibility-review.md#nr4---alerts-without-moving-focus) | owner-walkthrough | pending |
| NR5 | Narrator: keyboard reference | [accessibility-review.md](accessibility-review.md#nr5---keyboard-reference) | owner-walkthrough | pending |
| HC1 | Studio High contrast theme | [accessibility-review.md](accessibility-review.md#hc1---studio-high-contrast-theme) | owner-walkthrough | pending |
| HC2 | Windows contrast theme while the studio runs | [accessibility-review.md](accessibility-review.md#hc2---windows-contrast-theme-while-the-studio-runs) | owner-walkthrough | pending |
| HC3 | Contrast theme with large text | [accessibility-review.md](accessibility-review.md#hc3---contrast-theme-with-large-text) | owner-walkthrough | pending |
| FP1 | Accessibility Insights FastPass tab-stops step (MG-315 A8; the owner installs the tool, nothing downloads automatically) | FastPass, tab stops: Tab through the Compose page and the Edit workspace and mark missing or out-of-order stops | owner-walkthrough | pending |

## Owner record form

One file per run in [records/](records/README.md): `KB1-<YYYY-MM-DD>.md` for the keyboard-only pass and FP1 notes,
`NR<n>-<YYYY-MM-DD>.md` and `HC<n>-<YYYY-MM-DD>.md` for the Narrator and contrast scripts (form and rules in
[accessibility-review.md](accessibility-review.md#record-form), checked by `scripts/accessibility_review_check.py`).
Leave fields empty rather than guessing. A `performed` record needs Performer role `owner`, the date and the source
revision; then set the check's status to `performed (see records/<file>)`. No names, e-mail addresses or user-profile
paths. Under Issues, list each step that failed with its KJ step ID, so it can be compared with the register.

```text
- Walkthrough: KB1
- Status: pending
- Performer role:
- Date:
- Source revision:
- Build:
- Evidence class: owner-walkthrough
- Consent record:
- Windows build:
- Narrator version:
- Steps performed:
- Observations:
- Issues:
- Owner decisions:
```

## Automated evidence relied on

| Check | Evidence class | Where |
|---|---|---|
| `test_keyboard_journey`: this journey, both shells, 0 pointer events | automated | `.autonomy/evidence/MG-568/` |
| `test_accessibility_gate`: no keyboard traps, Space on buttons, names, cues, contrast (MG-541) | automated | `docs/lab/engineering/rounds/round3/ux/accessibility-gate.md` |
| `test_first_run_accessibility`: first song with keys only in the Studio 2.0 shell (MG-539) | automated | `.autonomy/evidence/MG-539/` |
| `test_accessibility_review`: expected announcements equal the accessibility tree (MG-540) | automated | `accessibility-review.md` |
| Axe.Windows CLI 2.4.2 rule scan of both shells' first window, owner-approved tool run by an automation agent (40 tab Invoke-pattern findings and 12 empty table-corner rectangles in Qt's UI Automation bridge; no missing names or unreachable controls) | automated | `.autonomy/evidence/MG-541/owner-axe-20261201/` |

## Limitations

- Offscreen key routing follows Qt widget behaviour; it is not native Windows UI Automation, and nothing here says what
  Narrator speaks (KB1 and NR1..NR5 stay pending until the owner runs them).
- One scripted path per shell; other key orders and other dialogs are not covered.
- Playback is checked as the transport's playing state; no sound is heard or judged.
- The save dialog and the compose dialog's native file pickers are not driven (the save path is injected).
- The Axe.Windows scan covered only the first window of each shell, with no song loaded.

## Forbidden claims

The checker rejects, outside this section and in every KB record, compliance or verification claims such as
"WCAG compliant", "fully accessible", "Narrator verified", "passes accessibility", claims that the owner observed or
Narrator announced something without a record, and the MG-315 forbidden outcome wording ("users found", "usability
confirmed", "proven usable", "statistically significant"), unless the sentence negates them.

## Evidence status

No owner, Narrator or human observation is reported in this document. The automated result describes the software on
the offscreen platform only; every owner check is pending until a record file with a performer role, date and source
revision exists.
