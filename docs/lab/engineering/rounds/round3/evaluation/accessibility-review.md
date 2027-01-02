# MG-540 Accessibility review: owner Narrator and high-contrast walkthrough

Status: prepared, not performed. Every script below is `pending` until the owner fills a record. Evidence class of
every script: owner-walkthrough (MG-315). Validate with `mg_repo_check accessibility-review` (CTest
`governance.accessibility_review`, negative self-test `governance.accessibility_review_negative`); the expected
announcements are compared with the live studio by CTest `test_accessibility_review`. Protocol:
[protocol.md](protocol.md) (W7 keyboard-only and Narrator pass; accessibility checks A3, A4, A5, A6, A8). Research
note: [MG-540 research page](../../../../../../specs/540-mg-540-manual-accessibility-review/research.md).

## How to start

- Build: a Release build of a committed revision; note the revision (`git rev-parse --short HEAD`) in the record.
- Studio: `MidiGenesis.exe --shell=studio2` for NR1..NR4, NR6, NR7 and all HC and AX scripts; NR5 also in the classic window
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

### NR6 - Pages, panels and docks

**Preconditions:** Narrator on; Studio 2.0 shell at the Professional level; a song with three or more tracks open.
**Steps:**
1. Press Ctrl+1 to Ctrl+5 one after the other; listen to the page name each time. Open File > Start screen for the
   start screen and press Escape to leave it.
2. On each page press F6 until every panel of the page has been announced once; listen to its name.
3. For each panel that the Surfaces table lists with NR6 and that no page shows, open it from the Panels tab (Ctrl+Tab)
   or View > Panels.
4. In each panel press Tab once around; listen to the name and role of every control, and to the text of an empty panel.
5. Press Escape or F6; focus should leave the panel and its new place should be announced.
**Expected:** every panel is announced with the name in the expected-announcement table; no control is
announced without a name; focus is never lost.
**MG-315:** W7, A4, A5
**Features:** MG-596, MG-597, MG-600, MG-2560
**Evidence class:** owner-walkthrough
**Status:** pending

### NR7 - Windows and questions

**Preconditions:** Narrator on; Studio 2.0 shell; a song open that may be changed (a copy).
**Steps:**
1. For each window that the Surfaces table lists with NR7, open it the way the table says. Leave out a question that
   only appears after a fault or an interruption unless it appears by itself.
2. Listen to the window title and to the control that has the focus.
3. Press Tab once around; listen to the name and role of every control and, in a question, to its whole text.
4. Press Escape. Never press Send, Delete, Remove, Restore or Promote in this script. Nothing should have been sent or
   changed, and the focus should be back where it was.
**Expected:** the title, the text and every control are announced; Escape closes the window without an effect;
focus returns.
**MG-315:** W7, A4, A5, A6
**Features:** MG-528, MG-529, MG-601, MG-2560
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

### HC4 - Pages, panels and docks in high contrast

**Preconditions:** Narrator off; Studio 2.0 shell at the Professional level; a song with three or more tracks; View > High
contrast.
**Steps:**
1. Open every page and panel that the Surfaces table lists with HC4.
2. In each one look at headings, table headers, selected rows, buttons, disabled buttons and empty-panel texts.
3. Press Tab once around; the focus mark is visible on every control.
4. Repeat steps 1 to 3 with a Windows contrast theme on (left Alt + left Shift + Print Screen).
**Expected:** all text is readable; selection, focus and state are visible without colour.
**MG-315:** A3, A4
**Features:** MG-533, MG-596, MG-2560
**Evidence class:** owner-walkthrough
**Status:** pending

### HC5 - Windows and questions in high contrast

**Preconditions:** Narrator off; Studio 2.0 shell; View > High contrast; a copy of a song open.
**Steps:**
1. Open every window that the Surfaces table lists with HC5, as in NR7.
2. Look at the title, the text, the buttons, the default button and the focus mark.
3. Press Escape; never press Send, Delete, Remove, Restore or Promote in this script.
4. Repeat steps 1 to 3 with a Windows contrast theme on.
**Expected:** all text is readable; the default button and the focus are visible without colour.
**MG-315:** A3, A4
**Features:** MG-533, MG-601, MG-2560
**Evidence class:** owner-walkthrough
**Status:** pending

## Axe.Windows scripts

### AX1 - Pages, panels and docks with Axe.Windows

**Preconditions:** Axe.Windows is installed by the owner on the owner's machine (the studio, its build and its tests never
download, install or run it); Studio 2.0 shell; a song with three or more tracks open.
**Steps:**
1. Open each page and panel that the Surfaces table lists with AX1, as in NR6.
2. Run the scanner on the MidiGenesis window while that surface shows.
3. Write down the scanner's version and, for each finding, the surface, the control and the rule it names.
4. Repeat in the Light theme, the Dark theme and High contrast.
**Expected:** each finding is recorded as an issue; an empty result is recorded as "no finding by this scanner", not
as a proof.
**MG-315:** A3, A4, A5
**Features:** MG-529, MG-2560
**Evidence class:** owner-walkthrough
**Status:** pending

### AX2 - Windows and questions with Axe.Windows

**Preconditions:** Axe.Windows is installed by the owner on the owner's machine (the studio, its build and its tests never
download, install or run it); Studio 2.0 shell; a song with three or more tracks open.
**Steps:**
1. Open each window that the Surfaces table lists with AX2, as in NR7.
2. Run the scanner on the MidiGenesis window while that surface shows.
3. Write down the scanner's version and, for each finding, the surface, the control and the rule it names.
4. Repeat in the Light theme, the Dark theme and High contrast.
**Expected:** each finding is recorded as an issue; an empty result is recorded as "no finding by this scanner", not
as a proof.
**MG-315:** A3, A4, A5
**Features:** MG-529, MG-2560
**Evidence class:** owner-walkthrough
**Status:** pending

## Surfaces

Every page, dock, panel and dialog of `resources/ux/ia-catalogue.json` with the scripts that cover it, or the reason why none
does. NR1 to NR5 and HC1 to HC3 are the scripts of MG-540; a surface that they do not cover came later and has all three kinds.
`mg_repo_check accessibility-review` compares this table with the catalogue.

| Surface | Name and where it opens | Scripts or reason |
|---|---|---|
| `page:start` | Start screen: Start screen shown on launch when no song is open, and File > Start screen... | NR6, HC4, AX1 |
| `page:compose` | Create page (today Compose workspace): Create page (Ctrl+1): Compose with AI card first (it opens the AI composer), the offline form beside it | NR1, HC1, HC3 |
| `page:edit` | Edit page: Edit page (Ctrl+2) | NR2, HC1 |
| `page:arrange` | Arrange page: Arrange page (Ctrl+3) | NR6, HC4, AX1 |
| `page:analyze` | Analyze workspace: Review page, Overview section (Ctrl+4) | NR6, HC4, AX1 |
| `page:history` | History workspace: Review page, History section (Ctrl+5) | NR6, HC4, AX1 |
| `dock:dockTracks` | Tracks: Shown on the Edit page (both levels); Arrange page (both levels) | NR2, HC1 |
| `dock:dockChords` | Chords: Shown on the Edit page (professional level) | NR6, HC4, AX1 |
| `dock:dockQuality` | Quality: Review page > Analysis section | NR6, HC4, AX1 |
| `dock:dockVariations` | Alternatives (Variations): Review page > Alternatives section | NR6, HC4, AX1 |
| `dock:dockEvaluation` | Evaluation: Review page > Analysis section | NR6, HC4, AX1 |
| `dock:dockMgl` | MGL plan: Panels tab > Create and AI composer (Ctrl+Tab); View > Panels mirror | NR6, HC4, AX1 |
| `dock:dockGenerators` | Generators: Panels tab > Create and AI composer (Ctrl+Tab); View > Panels mirror | NR6, HC4, AX1 |
| `dock:instrumentPreviewDock` | Sound (instrument preview): Shown on the Arrange page (both levels) | NR6, HC4, AX1 |
| `dock:instrumentBrowserDock` | Instrument browser: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:trackMixerDock` | Track mixer: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockJobs` | Jobs: Shown on the Create page (professional level); Review > History page (professional level) | NR6, HC4, AX1 |
| `dock:dockAiActivity` | AI activity: Right dock opened from the AI button in the status bar (classic studio: a tool window) | NR6, HC4, AX1 |
| `dock:dockLibrary` | Library: Shown on the Review > History page (both levels) | NR6, HC4, AX1 |
| `dock:dockCompare` | Compare candidates: Review page > Compare section | NR6, HC4, AX1 |
| `dock:dockComposer` | AI composer: Shown on the Create page at the professional level, and at both levels by the Create page card Compose with AI | NR3, HC1 |
| `dock:dockEnergyCurve` | Energy curve: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockHarmonyLane` | Harmony lane: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockMotifLane` | Motif lane: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockAlbum` | Album: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockBoundaryCadences` | Boundary cadences: Shown on the Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockPunchJoins` | Punch joins: Shown on the Edit page (professional level) | NR6, HC4, AX1 |
| `dock:dockInspector` | Context inspector: Shown on the Edit page (professional level); Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockFindingAudition` | Finding audition: Panels tab > Edit (Ctrl+Tab); View > Panels mirror and Ctrl+Alt+F; no page shows it by default | NR6, HC4, AX1 |
| `dock:dockNotifications` | Notifications: Shown on the Create page (professional level); Review > History page (professional level) | NR4 |
| `dock:dockProviders` | AI providers: No page shows it by default; View > Panels mirror and the AI settings page; Panels tab anchor | NR6, HC4, AX1 |
| `dock:dockRoles` | Roles: Panels tab > AI roles (Ctrl+Tab); View > Panels mirror | NR6, HC4, AX1 |
| `dock:dockSectionEdit` | Section inspector: Shown on the Edit page (professional level); Arrange page (professional level) | NR6, HC4, AX1 |
| `dock:dockTrackManager` | Track manager: Shown on the Edit page (professional level); Arrange page (professional level) | NR6, HC4, AX1 |
| `panel:RegionLockPanel` | Region locks: Hosted in its own panel on the Edit page, right (professional level), tabbed with Chords | NR6, HC4, AX1 |
| `panel:ArrangementTemplatePanel` | Arrangement templates: Hosted in its own panel on the Arrange page, right (professional level), tabbed with Section inspector | NR6, HC4, AX1 |
| `panel:TimelineComparePanel` | Timeline comparison: Review > History, Timeline comparison view | NR6, HC4, AX1 |
| `panel:AgentOverlayPanel` | AI work overlay: Hosted in its own panel on the Arrange page, bottom (professional level) | NR6, HC4, AX1 |
| `dialog:CompositionWizard` | New composition: Generate > Compose | NR7, HC5, AX2 |
| `dialog:CliSendPreviewDialog` | Send to Claude Code (subscription): AI verbs tab > Send, with Claude Code chosen in Settings > AI | NR7, HC5, AX2 |
| `dialog:FactoryAskView` | Make a batch of songs: Compose page > Create sentence such as make 12 funk songs, with Claude Code chosen | NR7, HC5, AX2 |
| `dialog:ConsentDialog` | Consent: Before the first provider request | NR7, HC5, AX2 |
| `dialog:ExportAssistantDialog` | Guided export: File > Guided export | NR7, HC5, AX2 |
| `dialog:ExtensionsDialog` | Extensions: Tools > Extensions | NR7, HC5, AX2 |
| `dialog:HistorySearchDialog` | Search history: Edit > Search history | NR7, HC5, AX2 |
| `dialog:KeyboardReferenceDialog` | Keyboard reference: Help > Keyboard reference | NR5, NR7 |
| `dialog:GuidedTourDialog` | Guided tour: Help > Guided tour...; offered once on the first start screen | NR7, HC5, AX2 |
| `dialog:KeyboardShortcutsDialog` | Keyboard shortcuts: Tools > Keyboard shortcuts | NR7, HC5, AX2 |
| `dialog:LyricFitDialog` | Fit words to melody: Edit > Fit words to melody | NR7, HC5, AX2 |
| `dialog:MergeDialog` | Merge from branch: Edit > Merge from branch | NR7, HC5, AX2 |
| `dialog:MidiDevicesDialog` | MIDI devices: Transport > MIDI devices | NR7, HC5, AX2 |
| `dialog:PayloadInspectorDialog` | Payload inspector: Provider studio > Inspect | NR7, HC5, AX2 |
| `dialog:QFileDialog:Choose a backup folder` | Choose a backup folder: File > Restore Backup | out of scope: Windows draws this file window and gives it its names |
| `dialog:ImportPreviewDialog` | Import preview: File > Import MIDI... | NR7, HC5, AX2 |
| `dialog:QFileDialog:Import MIDI` | Import MIDI file: File > Import MIDI... | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Choose a portable archive` | Choose a portable archive: File > Import Portable Archive | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Add reference file` | Add reference file: Evaluation > Originality > Add reference file | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export evaluation` | Export evaluation: Evaluation > Export | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export into` | Export into: Guided export > Folder | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export MIDI file` | Export MIDI file (file): File > Export MIDI file... > Save as | out of scope: Windows draws this file window and gives it its names |
| `dialog:KeptPlansWindow` | Kept AI plans: Generate > Kept AI plans | NR7, HC5, AX2 |
| `dialog:PrivateMarksDialog` | Private parts: Edit > Private parts | NR7, HC5, AX2 |
| `dialog:QDialog` | Export MIDI file (choices): File > Export MIDI file... > Choices | NR7, HC5, AX2 |
| `dialog:QFileDialog:Export portable archive` | Export portable archive (file): File > Export Portable Archive | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export preview as MIDI` | Export preview as MIDI: Generators > Export preview | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export production MIDI into` | Export production MIDI into: File > Export production MIDI | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export production bundle into` | Export production bundle into: File > Export bundle | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Export song` | Export song: Song export from the studio | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:FluidSynth library` | FluidSynth library: Instrument preview > FluidSynth | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Folder for the new song` | Folder for the new song: New song wizard | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Folder for the recovery copy` | Folder for the recovery copy: Edit > Save Recovery Copy | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Load key file` | Load key file: Models > Load key file | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:New song workspace folder` | New song workspace folder: Restore backup / import archive | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Open project` | Open project: File > Open | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Save alternative as new song` | Save alternative as new song: Arrangement templates > Create alternative | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Save project` | Save project: File > Save (first time) | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:Save the AI's answer` | Save the AI's answer: AI composer > the answer box > Save as a file | out of scope: Windows draws this file window and gives it its names |
| `dialog:QFileDialog:SoundFont` | SoundFont: Instrument preview > SoundFont | out of scope: Windows draws this file window and gives it its names |
| `dialog:QInputDialog:Generate with extension` | Generate with extension: Tools > Generate (extension) | NR7, HC5, AX2 |
| `dialog:QInputDialog:Named backup` | Named backup: File > Create Named Backup | NR7, HC5, AX2 |
| `dialog:QInputDialog:Tuning` | Tuning: Edit > Tuning... | NR7, HC5, AX2 |
| `dialog:QFileDialog:Run folder` | Run folder: AI composer > Song factory | out of scope: Windows draws this file window and gives it its names |
| `dialog:QInputDialog:Add a drum row` | Add a drum row: Layered roll > More > Add a drum row... | NR7, HC5, AX2 |
| `dialog:QInputDialog:Set velocity` | Set velocity: Layered roll > More > Set velocity... | NR7, HC5, AX2 |
| `dialog:QInputDialog:Promote candidate` | Promote candidate (choose): Edit > Promote candidate | NR7, HC5, AX2 |
| `dialog:QInputDialog:Restore backup` | Restore backup (choose the copy): File > Restore Backup as New Workspace... | NR7, HC5, AX2 |
| `dialog:QInputDialog:Restore version` | Restore version (choose): Edit > Restore version | NR7, HC5, AX2 |
| `dialog:QInputDialog:Switch branch` | Switch branch (choose): Edit > Switch branch | NR7, HC5, AX2 |
| `dialog:QMessageBox` | Confirmations (general): Where the command runs | NR7, HC5, AX2 |
| `dialog:QMessageBox:About MidiGenesis` | About MidiGenesis: Help > About | NR7, HC5, AX2 |
| `dialog:QMessageBox:Backup status` | Backup status (message): File > Backup Status | NR7, HC5, AX2 |
| `dialog:QMessageBox:Cancel run` | Cancel run: Run controls > Cancel | NR7, HC5, AX2 |
| `dialog:QMessageBox:Consent needed` | Consent needed: Role settings | NR7, HC5, AX2 |
| `dialog:QMessageBox:Delete composition` | Delete composition: Library > Delete | NR7, HC5, AX2 |
| `dialog:QMessageBox:Delete this request?` | Delete this request?: Prompt history > Delete | NR7, HC5, AX2 |
| `dialog:QMessageBox:Delete transcripts` | Delete transcripts: Transcripts > Delete | NR7, HC5, AX2 |
| `dialog:QMessageBox:Export portable archive` | Export portable archive (result): File > Export Portable Archive | NR7, HC5, AX2 |
| `dialog:QMessageBox:Import portable archive` | Import portable archive (result): File > Import Portable Archive | NR7, HC5, AX2 |
| `dialog:QMessageBox:Promote candidate` | Promote candidate (confirm): Promote candidate / Side by side | NR7, HC5, AX2 |
| `dialog:QMessageBox:Promote draft` | Promote draft: Run controls > Promote | NR7, HC5, AX2 |
| `dialog:QMessageBox:Recover` | Recover: At start after an interruption | NR7, HC5, AX2 |
| `dialog:QMessageBox:Remove candidates` | Remove candidates: Storage and clean-up | NR7, HC5, AX2 |
| `dialog:QMessageBox:Replace the brief?` | Replace the brief?: Templates > Apply | NR7, HC5, AX2 |
| `dialog:QMessageBox:Reset choices` | Reset choices: Preferences > Reset | NR7, HC5, AX2 |
| `dialog:QMessageBox:Restore backup` | Restore backup (result): File > Restore Backup | NR7, HC5, AX2 |
| `dialog:QMessageBox:Restore version` | Restore version (confirm): Edit > Restore version | NR7, HC5, AX2 |
| `dialog:QMessageBox:Send again` | Send again: Revision requests > Send | NR7, HC5, AX2 |
| `dialog:QMessageBox:Settings file damaged` | Settings file damaged: At start when the settings file is damaged | NR7, HC5, AX2 |
| `dialog:QMessageBox:Start a new composer session` | Start a new composer session: Composer session > New | NR7, HC5, AX2 |
| `dialog:QMessageBox:Unsaved changes` | Unsaved changes: On close | NR7, HC5, AX2 |
| `dialog:ResumeChoiceDialog` | Resume this run?: Run controls > Resume | NR7, HC5, AX2 |
| `dialog:StorageDialog` | Storage and clean-up: Tools > Storage and cleanup | NR7, HC5, AX2 |
| `dialog:RegisterPlannerDialog` | Register planner: Tools > Register planner... | NR7, HC5, AX2 |
| `dialog:CliKeptRepliesDialog` | Claude Code replies: Tools > Claude Code replies... | NR7, HC5, AX2 |
| `dialog:TranscriptControlsDialog` | Transcripts: Tools > Transcripts | NR7, HC5, AX2 |
| `dialog:QuickStartWizard` | New song wizard: File > New song | NR7, HC5, AX2 |
| `dialog:TakeReviewDialog` | Take review: Shown by Stop after recording | NR7, HC5, AX2 |
| `dialog:CommandPalette` | Command palette: Tools > Command palette | NR7, HC5, AX2 |
| `dialog:ProviderHandoffDialog` | Provider hand-off: Built, not opened from a menu | out of scope: no menu or button opens it yet |
| `dialog:SettingsWindow` | Settings window: Tools > Settings... | NR7, HC5, AX2 |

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
| `dockTracks` | studio2 | Pane | Tracks | NR6 |
| `dockChords` | studio2 | Pane | Chords | NR6 |
| `dockQuality` | studio2 | Pane | Quality | NR6 |
| `dockVariations` | studio2 | Pane | Alternatives (Variations) | NR6 |
| `dockEvaluation` | studio2 | Pane | Evaluation | NR6 |
| `dockMgl` | studio2 | Pane | MGL plan | NR6 |
| `dockGenerators` | studio2 | Pane | Generators | NR6 |
| `instrumentPreviewDock` | studio2 | Pane | Sound (instrument preview) | NR6 |
| `instrumentBrowserDock` | studio2 | Pane | Instrument browser | NR6 |
| `trackMixerDock` | studio2 | Pane | Track mixer | NR6 |
| `dockJobs` | studio2 | Pane | Jobs | NR6 |
| `dockAiActivity` | studio2 | Pane | AI activity | NR6 |
| `dockLibrary` | studio2 | Pane | Library | NR6 |
| `dockCompare` | studio2 | Pane | Compare candidates | NR6 |
| `dockComposer` | studio2 | Pane | AI composer | NR6 |
| `dockEnergyCurve` | studio2 | Pane | Energy curve | NR6 |
| `dockHarmonyLane` | studio2 | Pane | Harmony lane | NR6 |
| `dockMotifLane` | studio2 | Pane | Motif lane | NR6 |
| `dockAlbum` | studio2 | Pane | Album | NR6 |
| `dockBoundaryCadences` | studio2 | Pane | Boundary cadences | NR6 |
| `dockPunchJoins` | studio2 | Pane | Punch joins | NR6 |
| `dockInspector` | studio2 | Pane | Context inspector | NR6 |
| `dockFindingAudition` | studio2 | Pane | Finding audition | NR6 |
| `dockProviders` | studio2 | Pane | AI providers | NR6 |
| `dockRoles` | studio2 | Pane | Roles | NR6 |
| `dockSectionEdit` | studio2 | Pane | Section inspector | NR6 |
| `dockTrackManager` | studio2 | Pane | Track manager | NR6 |
| `keyboardReferenceDialog` | both | Dialog | Keyboard reference | NR5, NR7 |
| `keyboardReferenceSearch` | both | EditableText | Search commands and keys | NR5 |
| `keyboardReferenceTable` | both | Table | Keyboard reference | NR5 |

## Automated evidence relied on

| Check | Evidence class | Where |
|---|---|---|
| Expected announcements match the live accessibility tree (both shells) | automated | `test_accessibility_review` |
| Text of the Edit page against what is behind it, light, dark and high contrast, default and largest text | automated | MG-2560 `test_edit_contrast_walk` |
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
| L8 | platform | No build, test or gate runs Narrator or Axe.Windows; a Windows contrast theme is turned on only by the owner. | MG-2560 |
| L9 | platform | The expected-announcement table holds the panels and pages; the names inside a window that is opened on demand are checked by `test_accessible_naming`, not by the table. | MG-2560 |

## Forbidden claims

The checker rejects, outside this section and in every record, compliance or verification claims such as
"WCAG compliant", "fully accessible", "accessible to everyone", "Narrator verified", "passes accessibility",
"conforms to WCAG", "high contrast confirmed", and the MG-315 forbidden outcome wording, unless the sentence negates
them. WCAG 2.2 criteria are design targets for this desktop studio, not a conformance statement (S410).

## Evidence status

No Narrator, high-contrast or human result in this document has been observed by anyone but its recorded performer.
No records exist yet; every script is pending.
