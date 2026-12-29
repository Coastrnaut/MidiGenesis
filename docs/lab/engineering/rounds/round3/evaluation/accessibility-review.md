# MG-540 Accessibility review: owner Narrator and high-contrast walkthrough

Status: prepared, not performed. Every script below is `pending` until the owner fills a record. Evidence class of
every script: owner-walkthrough (MG-315). Validate with `mg_repo_check accessibility-review` (CTest
`governance.accessibility_review`, negative self-test `governance.accessibility_review_negative`); the expected
announcements are compared with the live studio by CTest `test_accessibility_review`. Protocol:
[protocol.md](protocol.md) (W7 keyboard-only and Narrator pass; accessibility checks A3, A4, A5, A6, A8). Research
note: [MG-540 research page](../../../../../../specs/540-mg-540-manual-accessibility-review/research.md).

## How to start

- Build: a Release build of a committed revision; note the revision (`git rev-parse --short HEAD`) in the record.
- Studio: `MidiGenesis.exe --shell=studio2` for NR1..NR4 and HC1..HC3; NR5 also in the classic window
  (`MidiGenesis.exe`). Use a fresh settings state for NR1 (first run) and keep provider access off.
- Narrator: start and stop with Ctrl + Windows logo key + Enter; Narrator key is Caps Lock or Insert; scan mode is
  Narrator key + Spacebar (S411). Note the Windows build (Settings > System > About) and the Narrator voice.
- Contrast themes: Settings > Accessibility > Contrast themes (Aquatic, Desert, Dusk, Night sky), or left Alt + left
  Shift + Print Screen to turn the last theme on or off (S784). Microsoft asks apps to be tried in all four built-in
  themes while running (S783).
- Studio themes: View > High contrast (also View > Light theme, View > Dark theme).
- Write what was heard and seen in your own words; an expected value that differs from what Narrator said is an
  issue to record, not something to correct afterwards.

## Narrator scripts

### NR1 - First song with Narrator

**Preconditions:** Narrator off; studio not running; fresh settings (first run); no provider configured.
**Steps:**
1. Start Narrator, then start the studio in the Studio 2.0 shell.
2. Listen to what is announced when the window opens; the focus should be in the song description.
3. Type a two-sentence description; press Ctrl+Enter.
4. Press Tab until Save song is reached; listen to each control announced on the way (Create song, Listen or Open in
   Edit, Save song, More composition options).
5. Press Ctrl+S; listen for the save confirmation (status bar) without moving focus.
6. Press Narrator key + Spacebar (scan mode) and read the page text: title, keyboard guide, song state, save state.
**Expected:** each control announces the name and role in the expected-announcement table; the song state is read as
text (no sound needed); saving is announced or readable without leaving the page.
**MG-315:** W7 (W1 steps 1-4), A4, A5
**Features:** MG-394, MG-527, MG-528, MG-529, MG-535, MG-537, MG-539
**Evidence class:** owner-walkthrough
**Status:** pending

### NR2 - Tracks and the layered piano-roll note list

**Preconditions:** Narrator on; a project with three or more tracks open in the Studio 2.0 shell (create one with NR1).
**Steps:**
1. Press Ctrl+2 to open the Edit page; press F6 until the Tracks panel is announced.
2. Move between tracks with the arrow keys; press Enter on a track to make it active.
3. Move focus to the layered roll; listen to the roll's name and the announced active track.
4. Use the roll's note-list keys (keyboard.md, Layered piano roll) to move between notes; listen to pitch, start, length and track for each note.
5. Switch the active track with Alt+Down; listen for the change.
**Expected:** the track list and the roll are announced with the names in the table; each note is read with pitch and
position; the active-track change is announced; nothing requires colour.
**MG-315:** W7, A3, A4, A5
**Features:** MG-409, MG-412, MG-527, MG-528, MG-529, MG-530, MG-531, MG-532
**Evidence class:** owner-walkthrough
**Status:** pending

### NR3 - Review a proposal in the workbench

**Preconditions:** Narrator on; a song with a stored plan so the composer workbench can generate proposals (load
`tests/fixtures/mgl/workbench/plan.mgl` with Load plan).
**Steps:**
1. Open the AI composer dock (View > Panels) and its Workbench tab; press Tab to Generate and press Space.
2. Tab to the proposal list; move through proposals with the arrow keys and listen to each summary.
3. Tab to Audition candidate and Audition current; press each and listen for the playback state.
4. Tab to Approve; listen to its name; leave the proposal unapproved. (Reject is in
   the approval inbox, Review > Approvals, Alt+R there; this script has no step for it.)
**Expected:** proposal list, audition and approve controls are announced with the names in the table; the proposal
summary is readable in scan mode.
**MG-315:** W7 (W3 steps 1-3), A5, A6
**Features:** MG-454, MG-455, MG-498, MG-529
**Evidence class:** owner-walkthrough
**Status:** pending

### NR4 - Alerts without moving focus

**Preconditions:** Narrator on; Studio 2.0 shell with a song workspace whose folder can be made read-only (to cause a
save failure), or any song for the approval count.
**Steps:**
1. With focus in the song description, cause a save failure (make the workspace folder read-only, then edit).
2. Listen: the failure should be announced assertively while focus stays where it was.
3. Open the Notifications dock (View > Panels > Notifications) and read the notice with the arrow keys.
4. Restore the folder and use Edit > Retry save; listen for the resolution.
**Expected:** alerts are spoken without a window opening and without moving focus; the notice text is readable in the
Notifications dock.
**MG-315:** W7, A5, A6
**Features:** MG-400, MG-537
**Evidence class:** owner-walkthrough
**Status:** pending

### NR5 - Keyboard reference

**Preconditions:** Narrator on; studio running (repeat in the classic window).
**Steps:**
1. Press F1; listen to the dialog name and the search field.
2. Type "save"; listen to the result count; press Down to move into the table and read a row.
3. Press Escape; focus should return to where it was.
**Expected:** the dialog, search field and table are announced with the names in the table; rows read command, keys
and menu path.
**MG-315:** W7, A4, A5
**Features:** MG-527, MG-538
**Evidence class:** owner-walkthrough
**Status:** pending

## High-contrast scripts

### HC1 - Studio High contrast theme

**Preconditions:** Narrator off; Studio 2.0 shell with a three-track song; View > High contrast.
**Steps:**
1. Look at the menu bar, workspace tabs, project header, transport and status bar: text readable, borders visible.
2. Press Tab through the Compose page: the focus indicator is visible on every control.
3. Open Edit: track identity, active track, ghost layers, selected notes and the playhead are told apart without
   relying on colour (patterns, outlines, labels).
4. Open the workbench: proposal state and approve controls are readable.
**Expected:** no text or state is lost; non-colour cues stay visible (A3).
**MG-315:** A3, A4
**Features:** MG-403, MG-410, MG-532, MG-533
**Evidence class:** owner-walkthrough
**Status:** pending

### HC2 - Windows contrast theme while the studio runs

**Preconditions:** studio running in Light theme; Windows contrast themes off.
**Steps:**
1. Turn on Aquatic (left Alt + left Shift + Print Screen, or Settings > Accessibility > Contrast themes).
2. Note what changes in the studio and what does not (the studio does not follow the Windows theme by itself; see
   limitation L5).
3. Repeat with Desert, Dusk and Night sky; then choose View > High contrast in the studio and repeat step 1 of HC1.
4. Turn the contrast theme off.
**Expected:** native menus, dialogs and the title bar follow Windows; any studio surface that stays unreadable is
recorded as an issue.
**MG-315:** A3, A8
**Features:** MG-403, MG-533
**Evidence class:** owner-walkthrough
**Status:** pending

### HC3 - Contrast theme with large text

**Preconditions:** Windows text size 200 % (Settings > Accessibility > Text size); studio High contrast theme.
**Steps:**
1. Start the studio; confirm View > Text size follows Windows.
2. Read the Compose page, the notices and the save status; nothing should be cut off.
3. Repeat HC1 step 2 (focus indicator).
**Expected:** text stays readable and unclipped with the contrast theme; focus stays visible.
**MG-315:** A3, A4
**Features:** MG-534, MG-535
**Evidence class:** owner-walkthrough
**Status:** pending

## Expected announcements

Role is the role exposed to Windows UI Automation (Qt accessible role key); Narrator speaks the name and a role word,
then state. Rows are compared with the live studio by `test_accessibility_review` (automated, not a Narrator result).

| Object name | Shell | Role | Accessible name | Scripts |
|---|---|---|---|---|
| `workspaceTabs` | studio2 | PageTabList | Create page | NR1, NR2 |
| `globalTransport` | studio2 | Client | Transport | NR1 |
| `simplePrompt` | studio2 | EditableText | Describe your song | NR1 |
| `simpleStyle` | studio2 | ComboBox | Style | NR1 |
| `simpleTempo` | studio2 | SpinBox | Tempo (BPM) | NR1 |
| `simpleLength` | studio2 | SpinBox | Length (seconds) | NR1 |
| `simpleKey` | studio2 | ComboBox | Key | NR1 |
| `simpleCreate` | studio2 | Button | Create song | NR1 |
| `simpleSave` | studio2 | Button | Save song | NR1 |
| `simpleMoreOptions` | studio2 | Button | More composition options | NR1 |
| `trackPanel` | both | Table | Track controls | NR2 |
| `layeredPianoRoll` | studio2 | List | Layered piano roll | NR2 |
| `wbGenerate` | both | Button | Generate offline proposals | NR3 |
| `wbProposals` | both | List | Proposals | NR3 |
| `wbAuditionCandidate` | both | Button | Audition the compared candidate | NR3 |
| `wbAuditionCurrent` | both | Button | Audition the current piece | NR3 |
| `wbApprove` | both | Button | Approve the compared proposal | NR3 |
| `dockNotifications` | studio2 | Pane | Notifications | NR4 |
| `keyboardReferenceDialog` | both | Dialog | Keyboard reference | NR5 |
| `keyboardReferenceSearch` | both | EditableText | Search commands and keys | NR5 |
| `keyboardReferenceTable` | both | Table | Keyboard reference | NR5 |

## Automated evidence relied on

| Check | Evidence class | Where |
|---|---|---|
| Expected announcements match the live accessibility tree (both shells) | automated | `test_accessibility_review` |
| Theme token contrast, light, dark and high contrast (A1, A2) | automated | MG-533 `test_contrast_audit` |
| Non-colour cues for tracks, ghost layers, proposals and locks | automated | MG-532 `test_noncolor_cues` |
| Focus order and visible focus | automated | MG-528 `test_focus_traversal` |
| Every interactive control has an accessible name | automated | MG-529 `test_accessible_naming` |
| Keyboard-only first song, 0 pointer events, listening optional | automated | MG-539 `test_first_run_accessibility` |
| Alerts announced without moving focus | automated | MG-537 `test_accessible_alerts` |

Automated checks find some problems only; passing them says nothing about what Narrator speaks on the owner's machine.

## Record form

One file per run in `records/`, named `<script>-<YYYY-MM-DD>.md` (for example `NR1-2027-01-15.md`), with the MG-315
fields plus the Windows build, the Narrator version or voice and the steps performed. Leave fields empty rather than
guessing. A `performed` record needs Performer role `owner` (or `P<n>` with Consent record `C<n>`), the date and the
source revision; then change the script's status to `performed (see records/<file>)`. A run that could not be done is
`not performed (reason)`.

```text
- Walkthrough: NR1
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

## Remaining limitations

| ID | Category | Limitation | Owner feature |
|---|---|---|---|
| L1 | automated-finding | Resolved by MG-541 (Space now presses any focused button); the owner should still note in NR1..NR5 if Space ever starts playback while a button has focus. Found by MG-539's test. | MG-541 |
| L2 | automated-finding | Resolved by MG-454: the approval inbox (Review > Approvals) has Reject (Alt+R). NR3 has no step that rejects an item there. | MG-454 |
| L3 | platform | No automated screen-reader run exists; the accessibility tree is checked, not what Narrator speaks. | MG-540 |
| L4 | platform | Narrator wording and scan-mode behaviour vary by Windows build and voice; one owner pass on one machine is one observation. | MG-540 |
| L5 | design | The studio does not switch to its High contrast theme when a Windows contrast theme is turned on; the person chooses View > High contrast. | MG-541 |
| L6 | design | Ghost-layer and track cues are drawn by the studio, so Windows contrast theme colours do not reach the piano roll. | MG-410 |
| L7 | design | Optional Accessibility Insights FastPass (A8) needs an owner-installed tool; nothing downloads automatically. | MG-540 |

## Forbidden claims

The checker rejects, outside this section and in every record, compliance or verification claims such as
"WCAG compliant", "fully accessible", "accessible to everyone", "Narrator verified", "passes accessibility",
"conforms to WCAG", "high contrast confirmed", and the MG-315 forbidden outcome wording, unless the sentence negates
them. WCAG 2.2 criteria are design targets for this desktop studio, not a conformance statement (S410).

## Evidence status

No Narrator, high-contrast or human result in this document has been observed by anyone but its recorded performer.
No records exist yet; every script is pending.
