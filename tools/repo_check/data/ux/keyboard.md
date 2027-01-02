# Keyboard action map (MG-527)

Reference for every keyboard-bound command of the studio window. Default keys are in portable text, so they are the same on every platform. The keyboard path lists the command's key, then its access-key path through the menus. CTest `test_keyboard_action_map` (referenceTableMatchesLiveMap) compares this table with the live window and fails on any difference. Feature notes and sources: [specs/527-mg-527-keyboard-action-map](../../../../specs/527-mg-527-keyboard-action-map/spec.md), [research page](../../../../specs/527-mg-527-keyboard-action-map/research.md).

## Conventions

- Windows conventions (S490, S491, S495): Ctrl+N/O/S/Z/Y, Alt+letter access keys that are unique in each menu and in the menu bar, F6/Shift+F6 for moving between panes (MG-528, see Focus regions), and F10 to activate the menu bar.
- Scopes: `window` commands work everywhere in the studio. A `panel:<dock>` shortcut works only while focus is inside that panel. A panel key must not equal a window key or Alt plus a menu-bar access key. The same key may be used in two different panels.
- Reserved keys, refused in the editor: Tab, Shift+Tab, Esc, F6, Shift+F6, F10, Alt+F4, Ctrl+Tab and Ctrl+Shift+Tab. The one exception is F6 or Shift+F6, which can be given back to the pane command that owns it by default. Alt plus any menu-bar access key is refused as well.
- Editing: Tools > Keyboard shortcuts (Alt+T, K) shows every command and lets you assign a key, clear it or reset all keys. After the commands it lists the fixed keys of the piano roll and for focus, which cannot be changed (MG-1819). A conflicting key is refused, and the message names the other command. Clearing a key always leaves the menu path. Changes are stored per user, as overrides only, in the settings group `keymap/`. They are never stored in a song.
- Fixed baseline conflicts: Transport moved from Alt+T, which it shared with Tools, to Alt+N. The Generators export shortcut moved from Alt+E, which hid the Edit menu, to Alt+X. Twelve panels gained View > Panels commands. Quit gained Ctrl+Q, because Windows defines no standard Quit key.
- Command palette (MG-401): Ctrl+K opens it in both shells. Type a command name, a music term (loop, bounce, regen)
  or a menu path; Up/Down, Page Up/Page Down, Home/End (empty query) and Ctrl+Home/Ctrl+End move; Enter runs the selected command exactly as
  its menu does; Escape closes and returns focus. Unavailable commands are listed with the reason and never run.
- Space on a focused button (MG-541): Space presses the button that has focus (push, tool, check and radio buttons)
  in every studio window and dock instead of running Play/Pause; with focus anywhere else Space is Play/Pause.
- First song with the keyboard only (MG-539, Studio 2.0 Compose page): on a first run (no stored workspace) focus starts in
  the song description; type, press Ctrl+Enter to create (Enter keeps typing line breaks, Tab and Shift+Tab leave the
  field), then Tab to Listen, Open in Edit or Save song, or press Ctrl+S. Listening is optional: if playback does not
  start the page says so and offers Open in Edit. The page shows these keys as text, built from this map. Ctrl+Enter
  belongs to the description field only and is not a window command.
- Piano-roll note keys are listed in "Layered piano roll" below (MG-530). Track switching works by keyboard: in the Tracks panel, move to a row with the arrow keys and press Enter; in the layered roll and the classic roll, press Alt+Down or Alt+Up.

## Bindings

| Id | Command | Scope | Default key | Keyboard path |
|---|---|---|---|---|
| `actionNew` | File > New | window | Ctrl+N | Ctrl+N or Alt+F, N |
| `actionOpen` | File > Open... | window | Ctrl+O | Ctrl+O or Alt+F, O |
| `actionSave` | File > Save | window | Ctrl+S | Ctrl+S or Alt+F, S |
| `actionExportBundle` | File > Export bundle... | window | none | Alt+F, B |
| `actionExportProductionMidi` | File > Export production MIDI... | window | none | Alt+F, M |
| `actionExportPlannedMidi` | File > Export MIDI file... | window | none | Alt+F, F |
| `actionExportAssistant` | File > Guided export... | window | none | Alt+F, G |
| `actionBackupNow` | File > Back Up Now | window | none | Alt+F, U |
| `actionBackupNamed` | File > Create Named Backup... | window | none | Alt+F, C |
| `actionRestoreBackup` | File > Restore Backup as New Workspace... | window | none | Alt+F, R |
| `actionSalvageSong` | File > Salvage Damaged Song... (MG-5385) | window | none | Alt+F, V |
| `actionSalvageReport` | File > Salvage Report... (MG-5385) | window | none | Alt+F, L |
| `actionExportArchive` | File > Export Portable Archive... | window | none | Alt+F, A |
| `actionImportMidi` | File > Import MIDI... (MG-1075) | window | none | Alt+F, P |
| `actionImportArchive` | File > Import Portable Archive as New Workspace... | window | none | Alt+F, I |
| `actionBackupStatus` | File > Backup Status... | window | none | Alt+F, T |
| `actionQuit` | File > Quit | window | Ctrl+Q | Ctrl+Q or Alt+F, Q |
| `actionUndo` | Edit > Undo | window | Ctrl+Z | Ctrl+Z or Alt+E, U |
| `actionRedo` | Edit > Redo | window | Ctrl+Y | Ctrl+Y or Alt+E, R |
| `actionSongTuning` | Edit > Tuning... (MG-3549) | window | none | Alt+E, G |
| `actionMarkHook` | Edit > Mark selection as hook (MG-3831) | window | none | Alt+E, K |
| `actionRemoveHookMark` | Edit > Remove hook mark (MG-3831) | window | none | Alt+E, E |
| `actionFitLyric` | Edit > Fit words to melody... (MG-4123) | window | none | Alt+E, W |
| `actionPrivateParts` | Edit > Private parts... (MG-4341) | window | none | Alt+E, I |
| `actionRetrySave` | Edit > Retry save | window | none | Alt+E, V |
| `actionSaveRecoveryCopy` | Edit > Save Recovery Copy... | window | none | Alt+E, Y |
| `actionSwitchBranch` | Edit > Switch branch... | window | Ctrl+Alt+B | Ctrl+Alt+B or Alt+E, B |
| `actionRestoreVersion` | Edit > Restore version... | window | Ctrl+Alt+R | Ctrl+Alt+R or Alt+E, T |
| `actionMergeFromBranch` | Edit > Merge from branch... | window | none | Alt+E, M |
| `actionPromoteCandidate` | Edit > Promote candidate... | window | none | Alt+E, P |
| `actionCandidateDecisions` | Edit > Candidate decisions... | window | none | Alt+E, D |
| `actionSearchHistory` | Edit > Search history... | window | Ctrl+Alt+H | Ctrl+Alt+H or Alt+E, H |
| `actionCompose` | Generate > Compose... | window | Ctrl+G | Ctrl+G or Alt+G, C |
| `actionRegenerate` | Generate > Regenerate selection | window | Ctrl+R | Ctrl+R or Alt+G, R |
| `actionPadBassGuard` | Generate > Pad and bass guard (MG-1544) | window | none | Alt+G, P |
| `actionMakeVariations` | Generate > Make variations | window | none | Alt+G, V |
| `actionKeptPlans` | Generate > Kept AI plans... (MG-4802) | window | none | Alt+G, K |
| `actionUseComposedSong` | Generate > Use the composed song (MG-4843) | window | none | Alt+G, U |
| `actionExtensions` | Tools > Extensions... | window | none | Alt+T, E |
| `actionGenerateExtension` | Tools > Generate into selected track (extension) | window | none | Alt+T, G |
| `actionTranscriptControls` | Tools > Transcripts... | window | none | Alt+T, T |
| `actionCliKeptReplies` | Tools > Claude Code replies... (MG-4903) | window | none | Alt+T, C |
| `actionStorageCleanup` | Tools > Storage and cleanup... | window | none | Alt+T, S |
| `actionRegisterPlanner` | Tools > Register planner... | window | none | Alt+T, R |
| `actionSettings` | Tools > Settings... | window | Ctrl+, | Ctrl+, or Alt+T, I |
| `actionCommandPalette` | Tools > Command palette... | window | Ctrl+K | Ctrl+K or Alt+T, P |
| `actionKeyboardShortcuts` | Tools > Keyboard shortcuts... | window | none | Alt+T, K |
| `actionPlay` | Transport > Play/Pause | window | Space | Space or Alt+N, P |
| `actionStop` | Transport > Stop | window | . | . or Alt+N, S |
| `actionReturnToStart` | Transport > Return to start | window | Ctrl+Home | Ctrl+Home or Alt+N, T |
| `actionPreviousBar` | Transport > Previous bar | window | [ | [ or Alt+N, V |
| `actionNextBar` | Transport > Next bar | window | ] | ] or Alt+N, E |
| `actionAnnouncePosition` | Transport > Announce position | window | Ctrl+Shift+Space | Ctrl+Shift+Space or Alt+N, O |
| `actionRecordArm` | Transport > Record arm active track | window | none | Alt+N, A |
| `actionRecord` | Transport > Record | window | Ctrl+Shift+R | Ctrl+Shift+R or Alt+N, R |
| `actionPlayExternal` | Transport > Play on external MIDI device | window | none | Alt+N, X |
| `actionMidiPanic` | Transport > MIDI panic (all notes off) | window | none | Alt+N, N |
| `actionMidiDevices` | Transport > MIDI devices... | window | none | Alt+N, D |
| `actionCountIn0` | Transport > Count-in > Count-in off | window | none | Alt+N, C, O |
| `actionCountIn1` | Transport > Count-in > Count-in 1 bar | window | none | Alt+N, C, 1 |
| `actionCountIn2` | Transport > Count-in > Count-in 2 bars | window | none | Alt+N, C, 2 |
| `actionCountInDrums` | Transport > Count-in > Count-in drums | window | none | Alt+N, C, D |
| `actionThemeSystem` | View > Follow system theme | window | none | Alt+V, S |
| `actionThemeLight` | View > Light theme | window | none | Alt+V, L |
| `actionThemeDark` | View > Dark theme | window | none | Alt+V, D |
| `actionThemeHighContrast` | View > High contrast | window | none | Alt+V, H |
| `actionReducedMotion` | View > Reduce motion | window | none | Alt+V, M |
| `actionFollowPlayhead` | View > Follow playhead | window | none | Alt+V, F |
| `actionRollSoundCues` | View > Piano roll sound cues | window | none | Alt+V, E |
| `actionInstrumentPreview` | View > Instrument preview | window | none | Alt+V, I |
| `actionInstrumentBrowser` | View > Instrument browser | window | none | Alt+V, B |
| `actionTrackMixer` | View > Track mixer | window | none | Alt+V, K |
| `actionComposerWorkbench` | View > Composer workbench | window | none | Alt+V, W |
| `actionSaveLayout` | View > Save layout | window | none | Alt+V, Y |
| `actionTextSizeFollowSystem` | View > Text size > Follow Windows text size | window | none | Alt+V, Z, F |
| `actionTextSize100` | View > Text size > 100 % | window | none | Alt+V, Z, 1 |
| `actionTextSize125` | View > Text size > 125 % | window | none | Alt+V, Z, 2 |
| `actionTextSize150` | View > Text size > 150 % | window | none | Alt+V, Z, 3 |
| `actionTextSize175` | View > Text size > 175 % | window | none | Alt+V, Z, 4 |
| `actionTextSize200` | View > Text size > 200 % | window | none | Alt+V, Z, 5 |
| `actionTextSize225` | View > Text size > 225 % | window | none | Alt+V, Z, 6 |
| `actionNextPanel` | View > Next panel | window | F6 | F6 or Alt+V, X |
| `actionPreviousPanel` | View > Previous panel | window | Shift+F6 | Shift+F6 or Alt+V, V |
| `actionShowTracks` | View > Panels > Tracks | window | none | Alt+V, P, T |
| `actionShowChords` | View > Panels > Chords | window | none | Alt+V, P, C |
| `actionShowQuality` | View > Panels > Quality | window | none | Alt+V, P, Q |
| `actionShowVariations` | View > Panels > Variations | window | none | Alt+V, P, V |
| `actionShowModels` | View > Panels > Models | window | none | Alt+V, P, M |
| `actionShowEvaluation` | View > Panels > Evaluation | window | none | Alt+V, P, E |
| `actionShowMgl` | View > Panels > MGL plan | window | none | Alt+V, P, G |
| `actionShowGenerators` | View > Panels > Generators | window | none | Alt+V, P, N |
| `actionShowComposerSession` | View > Panels > Composer session | window | none | Alt+V, P, S |
| `actionShowProviderStudio` | View > Panels > Provider studio | window | none | Alt+V, P, P |
| `actionShowJobs` | View > Panels > Jobs | window | none | Alt+V, P, J |
| `actionShowLibrary` | View > Panels > Library | window | none | Alt+V, P, L |
| `actionKeyboardReference` | Help > Keyboard reference | window | F1 | F1 or Alt+H, K |
| `actionAbout` | Help > About | window | none | Alt+H, A |
| `generators.preview` | Generators panel: Preview | panel:dockGenerators | Alt+P | Alt+P |
| `generators.keepA` | Generators panel: Keep as A | panel:dockGenerators | Alt+K | Alt+K |
| `generators.keepB` | Generators panel: Keep as B | panel:dockGenerators | Alt+B | Alt+B |
| `generators.apply` | Generators panel: Apply | panel:dockGenerators | Alt+A | Alt+A |
| `generators.export` | Generators panel: Export MIDI... | panel:dockGenerators | Alt+X | Alt+X |
| `generators.reset` | Generators panel: Reset parameters | panel:dockGenerators | Alt+Z | Alt+Z |
| `generators.find` | Generators panel: Find strategy | panel:dockGenerators | Ctrl+F | Ctrl+F |
| `providerStudio.stopBatch` | Provider studio: Stop the batch (MG-3847) | panel:dockProviderStudio | Alt+W | Alt+W |

## Candidate decisions window (MG-507..510)

Keys of the Candidate decisions window (Edit > Candidate decisions...). They act only inside that window and are not
main-window shortcuts.

| Key | Command | Window |
| --- | --- | --- |
| Alt+K | Candidate decisions: Keep as alternative | Candidate decisions |
| Alt+P | Candidate decisions: Preview part | Candidate decisions |
| Alt+A | Candidate decisions: Accept part | Candidate decisions |
| Alt+R | Candidate decisions: Reject | Candidate decisions |
| Alt+Z | Candidate decisions: Restore | Candidate decisions |
| Alt+X | Candidate decisions: Export | Candidate decisions |
| Alt+U | Candidate decisions: Refresh | Candidate decisions |

## Approval inbox (MG-454, MG-2468)

Keys of the approval inbox (the composer's Approvals tab and the review hub). They act only inside the inbox and are not
main-window shortcuts; none is Alt plus a menu-bar access key. MG-2468 adds Edit candidate (Alt+I, a guided session's
waiting candidate opens in the "Edit candidate" dialog; Escape cancels and returns to the list) and Discard edit (Alt+Y).

| Key | Command | Window |
| --- | --- | --- |
| Alt+A | Approval inbox: Approve | Approval inbox |
| Alt+R | Approval inbox: Reject | Approval inbox |
| Alt+C | Approval inbox: Compare | Approval inbox |
| Alt+P | Approval inbox: Preview replacement | Approval inbox |
| Alt+I | Approval inbox: Edit candidate | Approval inbox |
| Alt+Y | Approval inbox: Discard edit | Approval inbox |
| Alt+O | Approval inbox: Promote to a branch | Approval inbox |
| Alt+U | Approval inbox: Refresh | Approval inbox |

## Compare dock (MG-497..506, Studio 2.0)

View > Compare candidates (Alt+V, C) opens the Compare dock (follow-up of MG-511 after the MG-552..557 journeys). Its
tabs are Candidates, Differences, Side by side, A/B, Metrics, Notes, Preferences, Revision and Ranking; Ctrl+Tab and
Ctrl+Shift+Tab move between them, Tab moves through the controls of the shown tab. The access keys below act only on
the shown tab and the dock's own button; none of them is Alt plus a menu-bar access key (F, E, G, T, N, V, H) or a
window key. To keep it so, these labels changed in the follow-up: Candidates Task (Alt+K) and Section (Alt+C); A/B Loop
from bar (Alt+M) and Loop to bar (Alt+R); Metrics Changed rows only (Alt+R); Notes Favourite (Alt+O), Tags (Alt+A) and
Favourites only (Alt+Y); Preferences First (Alt+I) and Prefer second (Alt+O); Revision Tracks (Alt+K), How (Alt+O) and
Edit (Alt+I); Ranking Variety (Alt+I). Candidate decisions... (Alt+D) opens the Candidate decisions window.

| Key | Command | Tab |
| --- | --- | --- |
| Alt+D | Compare: Candidate decisions... | every tab |
| Alt+B, Alt+K, Alt+C, Alt+P, Alt+A | Candidates: Branch, Task, Section, Provider, Status filters | Candidates |
| Alt+O, Alt+R | Candidates: Open detail, Refresh | Candidates |
| Alt+P | Side by side: Promote candidate... (opens the Candidate decisions window) | Side by side |
| Alt+P, Alt+A, Alt+B, Alt+W | A/B: Play / pause, Hear A, Hear B, Switch A/B | A/B |
| Ctrl+T, Ctrl+P, Ctrl+., Ctrl+Shift+A | A/B: Switch A/B, Play or pause, Stop, Accept the candidate (asks first) | A/B |
| Alt+M, Alt+R, Alt+I, Alt+O, Alt+L, Alt+C | A/B: Loop from bar, Loop to bar, Lead-in, Lead-out, Loop these bars, Clear loop | A/B |
| Alt+U, Alt+S, Alt+Q (or Escape) | A/B: Start at bar number, Stop (all notes off, back to the start bar), Quit preview (cancel: stop and unload) | A/B |
| Alt+Z | A/B: Keep when switching (the same bar and beat, or the same elapsed time) | A/B |
| Tab, then Space or the arrow keys | A/B: Track, Whole song, First bar, Last bar, Seed, What side B does differently, Make a fair pair | A/B |
| Alt+B, Alt+R, Alt+M | Metrics: Base version as reference, Changed rows only, Compare | Metrics |
| Shift+Up, Shift+Down in the metric table | Metrics: choose the metrics shown by section | Metrics |
| Alt+N, Alt+O, Alt+A, Alt+S, Alt+L, Alt+Y | Notes: Note, Favourite, Tags, Save, Clear, Favourites only | Notes |
| Alt+I, Alt+S, Alt+R, Alt+P, Alt+O, Alt+N, Alt+C | Preferences: First, Second, Reason, Prefer first, Prefer second, No preference, Reset choices | Preferences |
| Alt+W, Alt+B, Alt+K, Alt+O, Alt+I, Alt+P, Alt+M, Alt+N, Alt+R, Alt+A | Revision: What to change, Bars, Tracks, How, Edit, Provider profile, Model, Include note, Include reasons, Save and apply or send | Revision |
| Alt+A, Alt+L, Alt+C, Alt+I, Alt+U, Alt+R | Ranking: Add criterion, Clear criteria, Your choices weight, Variety, Unknown values last, Rank | Ranking |

## Focus regions

The window is divided into regions (MG-528). Tab and Shift+Tab move through the controls of each region in turn, and wrap from the last region back to the first. While the AI connection status in the status bar shows Retry, Tab also stops there, after the last region. F6 and Shift+F6 (View > Next panel and View > Previous panel) jump to the first control of the next or previous region. A region is a docked panel that is visible and in front of its tab group, or one of the two central editors. The order is: left panels, then the timeline and piano roll, then right panels, then bottom panels. Inside each area, panels keep the order they were created in. Closed, hidden, tabbed-behind and floating panels are skipped. To reach a tabbed-behind panel, use View > Panels, which also moves focus into it. In text areas, Tab moves focus instead of inserting a tab character. In tables and lists, Tab leaves the control and the arrow keys move between cells. The timeline and piano roll draw a 2 px outline in the highlight colour while focused. CTest `test_focus_traversal` compares this table with the live default layout:

| Order | Region | Panel |
|---|---|---|
| 1 | `dockTracks` | Tracks |
| 2 | `timeline` | Arrangement timeline |
| 3 | `pianoRollArea` | Piano keyboard strip (MG-520) and piano roll |
| 4 | `dockChords` | Chords |
| 5 | `dockLibrary` | Front panel of the right stack (Library by default) |
| 6 | `dockJobs` | Front panel of the bottom stack (Jobs by default) |

## Arrangement timeline keys (MG-531)

The arrangement timeline (`arrangementTimelineView`) does every pointer action with keys as well. Each row names the pointer gesture, the keys that do the same, and what CTest `test_accessible_arrangement` compares between the two (two views of one song, one driven by the pointer and one by keys). These keys work only while the timeline has focus; Tab, Shift+Tab and F6 still leave it. The keyboard bar cursor starts at the first bar of the focused section, otherwise at the first visible bar, and stops at the first and last bar of the song. The spoken status names the active track, the section and its bars, and the AI work recorded for that cell (stored status words and exact note counts from the agent overlay, never a progress estimate); without a song workspace it says that AI work is shown for a song workspace only. The agent overlay panel speaks each cell the same way. The table equals `mg::arrange::timelineKeyEquivalents()`.

| Id | Pointer gesture | Keys | End state compared |
|---|---|---|---|
| `marker.click` | Click a section marker | Left or Right to the section, then Enter or Space | Focused section; its range over all tracks; section and range notices |
| `lane.click` | Click a lane header | Up or Down | Active track and track selection; track notice |
| `lane.ctrl_click` | Ctrl+click a lane header | Ctrl+Up or Ctrl+Down | Lane added to the track selection and made active |
| `bar.click` | Click a bar on a lane | Ctrl+Left or Ctrl+Right (bar cursor) | One-bar range on the lane's tracks |
| `bar.shift_click` | Shift+click a bar on a lane | Shift+Left or Shift+Right | Bar range from the anchor bar |
| `overview.click` | Click the overview strip | Home, End, Page Up or Page Down | Target position visible; follow suspended |
| `wheel` | Mouse wheel | Page Up or Page Down | View scrolled; follow suspended |
| `ctrl_wheel` | Ctrl+mouse wheel | + or - | One zoom step |
| `tooltip` | Hover a section marker | Left or Right (spoken description) | Section description in the spoken text |
| `escape` | None (keyboard only) | Esc | Range cleared |
| `fit` | None (keyboard only) | F or Shift+F | Song, range or focused section fits the view |
| `listing` | None (keyboard only) | Ctrl+L | Whole arrangement as spoken text until the next key |

Automated evidence only: a Narrator walkthrough of these keys is owner-pending (MG-540).

## Spoken names (MG-529)

Every control that the keyboard reaches has a spoken name: the name Qt passes to screen readers. Each name is at least 2 characters long and contains a letter. It does not end with its control type, and no two buttons in the same panel share it. Every table names its columns. Status texts are read with their current content, and their caption is the description. Each row in the Tracks panel is read as its number, name, colour in words, pattern, role, and mute, solo and lock state. The row also shows the palette colour as a swatch. CTest `test_accessible_naming` scans the window and the studio dialogs. Rules: [research page](../../../../specs/529-mg-529-accessible-naming/research.md); results: [measured-results.md](../../../../docs/lab/engineering/rounds/round3/performance/measured-results.md).

## Layered piano roll (MG-530)

These keys work while the layered piano roll has focus (they are scoped to it, so they never fire elsewhere). Every
note operation has a key; each press is at most one edit through the same lock and scope checks as the mouse.

| Operation | Keys | Feature |
|---|---|---|
| Move the note cursor (selects it) | Ctrl+Right, Ctrl+Left; Ctrl+Up, Ctrl+Down within a chord | MG-419 |
| Step through the active track: says note, rest or locked (sound cues: View menu) | N, Shift+N | MG-2218 |
| Extend or toggle the selection | Ctrl+Shift+arrows, Ctrl+Shift+Home, Ctrl+Shift+End, Ctrl+Space; Ctrl+A selects all | MG-419, MG-414 |
| Clear the selection, cancel a gesture | Esc | MG-419, MG-421 |
| Isolate the tracks or the bars of the selection, end it | I, Shift+I, Esc | MG-1562 |
| Create a note after the cursor | Ctrl+Enter (B toggles the draw tool for the pointer) | MG-420 |
| Move pitch | Up, Down (Shift: one octave) | MG-413 |
| Move in time | Right, Left (one grid step with snap, else one beat) | MG-413, MG-417 |
| Resize the end edge, the start edge | Alt+Shift+Right or Left; Alt+Ctrl+Right or Left | MG-421 |
| Velocity | + or =, - (8 steps) | MG-413 |
| Delete | Delete, Backspace | MG-413 |
| Copy, paste, duplicate | Ctrl+C, Ctrl+V, Ctrl+Shift+V (into the active track), Ctrl+D | MG-422 |
| Paste mode: merge, replace, insert (cycles) | Ctrl+Alt+V | MG-3777 |
| Note context menu on the cursor note (focus returns to the roll) | Shift+F10, Menu | MG-1565 |
| Select the two notes of a voice-leading finding (in the findings list after the roll) | Tab, Enter | MG-1565 |
| Undo the last change to the active track, or to its selected bars | Ctrl+Alt+Z | MG-1576 |
| Switch the active track | Alt+Down next, Alt+Up previous visible, editable track (wraps) | MG-530 |
| Zoom, scroll, fit | Ctrl+= / Ctrl+-, Ctrl+Shift+= / Ctrl+Shift+-, Page Up/Down, Ctrl+Page Up/Down, Z, X | MG-418 |
| Follow the playback: resume, off, on | F | MG-428 |
| Move the playback position to the note cursor | G | MG-428 |
| Scale guide on or off | K | MG-425 |
| Chord guide on or off | J | MG-425 |
| Pitch view or drum lanes for percussion tracks | Ctrl+Shift+D | MG-426 |
| Make the time range longer or shorter by one grid step | Ctrl+Alt+Shift+Right, Ctrl+Alt+Shift+Left | MG-1560 |
| Loop the time range or the selection, clear the loop | L, Shift+L | MG-428, MG-1560 |
| Back one zoom step | U | MG-1566 |
| Earlier selection | Shift+U | MG-1575 |
| Velocity lane: straight ramp by time, by the order of the notes | R, Shift+R | MG-423, MG-1560 |
| Velocity lane: show that ramp first, apply it, drop it | E, Shift+E, Enter, Esc | MG-1556 |

Screen readers: the roll is a list. Each note in view is a list item named with its pitch name and number, bar and
beat, length in beats and ticks, velocity, track number and name, and its states (note cursor, selected, locked,
context and not editable, outside the view). Drum tracks add the General MIDI drum name. The roll's value states the
note cursor, the selection count, the active track and how many notes are in view (at most 512 items; the cursor note
is always listed). Moving the cursor announces the cursor note as the focused item without moving keyboard focus.
CTest `test_layered_roll_accessibility` and `core.pianoroll_accessible_notes`. No screen reader was run (MG-540).

## Classic piano roll (MG-568 follow-up)

The classic single-track roll (`pianoRoll`, classic window and the Studio 2.0 "Single-track roll" tab) uses the same
keys as the layered roll for these rows of the table above: move the note cursor (Ctrl+Right, Ctrl+Left; Ctrl+Up,
Ctrl+Down within a chord; the cursor note is the selection), clear it (Esc), move pitch (Up, Down), move in time
(Right, Left, one grid step), velocity (+ or =, -), delete (Delete, Backspace) and switch the active track (Alt+Down
next, Alt+Up previous unlocked track, wrapping; the Tracks panel row follows). The other rows need the layered roll.
CTest `test_studio` (classicRollKeyboardCursorAndTrackSwitch) and `test_keyboard_journey` (KJ-07, KJ-08).

## Keyboard reference in the studio (MG-538)

Help > Keyboard reference (F1) opens a searchable list of every command above with its current key (your own keys
included) and menu path, plus the piano-roll and focus keys. Keys are shown with the names Qt uses for the current
language. Type words to filter; a line says how many rows are shown. Down (or Page Down) in the search field moves
to the first row shown; when the reference closes (Escape or Close), focus returns to the control that had it when F1
was pressed. Each command's tooltip also names its current key
and follows changes made in Tools > Keyboard shortcuts. CTest `test_shortcut_help`.

## Alerts without focus changes (MG-537)

Save failures, provider and network problems of the composer session, and the number of changes waiting for approval
appear as status bar text (in full in its tooltip and accessible description) and are announced to screen readers:
errors assertively, recovery and approval counts politely. Focus stays where it is and no window opens; a repeated
identical alert is not announced again. CTest `test_accessible_alerts`. No screen reader was run (MG-540).

Automated evidence only. The table shows that the key paths exist and work in Qt. It is not evidence that any person can use them comfortably.

## Studio 2.0 shell (`--shell=studio2`)

The Studio 2.0 shell (MG-393 onward; the default since the MG-406 parity gate, with the classic studio behind
`--shell=classic`) has every binding of the table above, unchanged, plus the commands below. Key overrides are one map
for both shells (`keymap/` settings); CTest `test_shell_parity` compares every classic menu command's keys, default
and overridden, with the Studio 2.0 window (docs/lab/engineering/rounds/round3/performance/measured-results.md). CTest `test_keyboard_action_map` (studio2TableMatchesLiveMap)
compares the whole file with a studio2 window. Workspace switches change only what is shown: the song, selection and
transport stay as they are.

Round 4 Studio pages (MG-596): the page tabs under the header are Create (Ctrl+1), Edit (Ctrl+2), Arrange (Ctrl+3) and
Review (Ctrl+4); Ctrl+5 opens Review > History. The commands keep their MG-393 ids. The Review page holds the MG-600
Review hub: Alt+1..Alt+7 choose its sections (History is the History workspace, every other section the Analyze one);
Ctrl+4 from History opens Approvals. On Create, Tab reaches the Compose with AI button first, then the offline song description.
The second Transport > Return to start entry of the shell is retired: Return to start is Ctrl+Home (classic command)
and the header To start button.

| Id | Command | Scope | Default key | Keyboard path |
|---|---|---|---|---|
| `actionWorkspaceCompose` | View > Workspaces > Create | window | Ctrl+1 | Ctrl+1 or Alt+V, O, C |
| `actionWorkspaceEdit` | View > Workspaces > Edit | window | Ctrl+2 | Ctrl+2 or Alt+V, O, E |
| `actionWorkspaceArrange` | View > Workspaces > Arrange | window | Ctrl+3 | Ctrl+3 or Alt+V, O, A |
| `actionWorkspaceAnalyze` | View > Workspaces > Review | window | Ctrl+4 | Ctrl+4 or Alt+V, O, R |
| `actionWorkspaceHistory` | View > Workspaces > Review > History | window | Ctrl+5 | Ctrl+5 or Alt+V, O, H |
| `actionTransportLoop` | Transport > Loop | window | Ctrl+L | Ctrl+L or Alt+N, L |
| `actionSwitchStudioPanels` | View > Studio or Panels tab | window | Ctrl+Tab | Ctrl+Tab |
| `actionToggleLevel` | View > Professional level | window | Ctrl+Shift+L | Ctrl+Shift+L or Alt+V, A |
| `actionResetLayout` | View > Reset layout | window | none | Alt+V, T |
| `actionViewBack` | View > Go > Previous view | window | Alt+Left | Alt+Left or Alt+V, G, P |
| `actionViewForward` | View > Go > Next view | window | Alt+Right | Alt+Right or Alt+V, G, N |
| `actionOpenEditorWindow` | View > Undocked views > Editor window | window | none | Alt+V, U, E |
| `actionOpenAnalysisWindow` | View > Undocked views > Analysis window | window | none | Alt+V, U, A |
| `actionFoldLeft` | View > Panel areas > Fold left panels | window | Ctrl+F7 | Ctrl+F7 or Alt+V, N, L |
| `actionFoldRight` | View > Panel areas > Fold right panels | window | Ctrl+F8 | Ctrl+F8 or Alt+V, N, R |
| `actionFoldBottom` | View > Panel areas > Fold bottom panels | window | Ctrl+F9 | Ctrl+F9 or Alt+V, N, B |
| `actionFocusEditor` | View > Panel areas > Focus on editor | window | Ctrl+F11 | Ctrl+F11 or Alt+V, N, F |
| `actionShowTrackManager` | View > Panels > Track manager | window | none | Alt+V, P, R |
| `actionShowSectionEdit` | View > Panels > Section inspector | window | none | Alt+V, P, I |
| `actionShowHarmonyLane` | View > Panels > Harmony lane | window | none | Alt+V, P, H |
| `actionShowMotifLane` | View > Panels > Motif lane | window | none | Alt+V, P, O |
| `actionShowEnergyCurve` | View > Panels > Energy curve | window | none | Alt+V, P, Y |
| `actionShowAlbum` | View > Panels > Album | window | none | Alt+V, P, B |
| `actionShowBoundaryCadences` | View > Panels > Boundary cadences | window | none | Alt+V, P, D |
| `actionShowPunchJoins` | View > Panels > Punch joins | window | none | Alt+V, P, U |
| `actionShowInspector` | View > Panels > Context inspector | window | none | Alt+V, P, X |
| `actionShowFindingAudition` | View > Panels > Finding audition | window | Ctrl+Alt+F | Ctrl+Alt+F or Alt+V, P, A |
| `actionShowNotifications` | View > Panels > Notifications | window | none | Alt+V, P, F |
| `actionShowRoleCatalog` | View > Roles > Catalog | window | none | Alt+V, R, A |
| `actionShowRoleTaskCards` | View > Roles > Task cards | window | none | Alt+V, R, D |
| `actionShowProgressMap` | View > Roles > Progress map | window | none | Alt+V, R, P |
| `actionShowRoleFilters` | View > Roles > Filters | window | none | Alt+V, R, F |
| `actionShowRoleQueue` | View > Roles > Queue | window | none | Alt+V, R, Q |
| `actionShowRoleSettings` | View > Roles > Role settings | window | none | Alt+V, R, S |
| `actionShowReviewCoverage` | View > Roles > Review coverage | window | none | Alt+V, R, C |
| `actionShowRoleFindings` | View > Roles > Findings | window | none | Alt+V, R, N |
| `actionShowRoleHandoffs` | View > Roles > Hand-offs | window | none | Alt+V, R, H |
| `actionShowRoleConflicts` | View > Roles > Conflicts | window | none | Alt+V, R, O |
| `actionShowRoleResults` | View > Roles > Results | window | none | Alt+V, R, R |
| `actionShowStageHistory` | View > Roles > Stage history | window | none | Alt+V, R, T |
| `actionShowCompare` | View > Compare candidates | window | none | Alt+V, C |
| `actionNewSong` | File > New song... | window | none | Alt+F, W |
| `actionStartScreen` | File > Start screen... | window | none | Alt+F, R |
| `actionComposeWithAi` | File > Compose with AI | window | none | Alt+F, P |
| `actionConnectAi` | File > Connect AI... | window | none | Alt+F, E |
| `actionGuidedTour` | Help > Guided tour... | window | none | Alt+H, G |
| `compare.abToggle` | Compare dock A/B: Switch A/B | panel:dockCompare | Ctrl+T | Ctrl+T |
| `compare.abPlay` | Compare dock A/B: Play or pause | panel:dockCompare | Ctrl+P | Ctrl+P |
| `compare.abStop` | Compare dock A/B: Stop | panel:dockCompare | Ctrl+. | Ctrl+. |
| `compare.abAccept` | Compare dock A/B: Accept the candidate | panel:dockCompare | Ctrl+Shift+A | Ctrl+Shift+A |
| `findingAudition.abToggle` | Finding audition: Switch A/B | panel:dockFindingAudition | Ctrl+T | Ctrl+T |
| `findingAudition.abPlay` | Finding audition: Play or pause | panel:dockFindingAudition | Ctrl+P | Ctrl+P |
| `findingAudition.abStop` | Finding audition: Stop | panel:dockFindingAudition | Ctrl+. | Ctrl+. |
| `compose.export` | Compose page: Export MIDI (MG-1074) | panel:composePage | Alt+X | Alt+X |
| `providerStudio.stopBatch` | Provider studio: Stop the batch (MG-3847; a tab of the AI providers dock in this shell) | panel:dockProviders | Alt+W | Alt+W |

The top-level tabs Studio | Panels (MG-597, owner decision 2026-12-02) sit left of the page tabs: Ctrl+Tab switches
from anywhere in the window (it is the window's command, so the tabs inside a panel are changed with Left and Right on
their focused tab row); F6 and Shift+F6 still move between regions. In the Panels tab the panel list takes focus: arrow keys move, Enter
opens the panel there and puts the keyboard inside it; "Show on its page" (Tab to it) and a page key (Ctrl+1..Ctrl+5)
go back to the Studio pages. A panel moved to the Panels tab shows "Show here" in its dock.
The page tabs under the header take focus with Tab; Left and Right move between them (each move switches the
page). The Professional button in the header is the same command as View > Professional level (MG-395); View >
Save layout stores the panel arrangement of the current page and level, View > Reset layout restores its default.
The header transport (MG-396) runs the same commands as the Transport menu: Play/Pause (Space), Stop (period), Return
to start and Loop (Ctrl+L); its position slider takes focus with Tab and moves with the arrow and page keys.
The project header above the tabs (MG-397) is read-only text except Retry save, which appears only while saving has
failed and runs Edit > Retry save. In this shell View > Panels > Models and Provider studio open the AI providers
dock on the matching tab, and Composer session / View > Composer workbench open the AI composer dock (MG-399); the
keys and access paths are unchanged. The notification banner under the header (MG-400) never takes focus; its
buttons are reached with Tab, and View > Panels > Notifications shows the history and details.
View > Panel areas (MG-402) folds the left, right or bottom panel area (Ctrl+F7, Ctrl+F8, Ctrl+F9) or all three
(Focus on editor, Ctrl+F11); the same command again brings back exactly the panels that were open. Opening a panel
of a folded area from View > Panels unfolds that area. The Edit page dividers between the arrangement strip, the roll
and the lanes are pointer controls; their keyboard equivalents are the fold commands and the Simple level.
View > Undocked views (MG-405) opens another editor or analysis window of the same song (at most two of each); a
window is reached with Alt+Tab and closed with Alt+F4, which stops nothing but that view.
View > Compare candidates opens the Compare dock (MG-497..506; keys in "Compare dock" above); its A/B tab plays
through the studio's single transport, so Space and the header transport stop or take over the audition. File > New
song... (MG-448) opens the quick-start wizard on a window without an open song (Esc cancels and keeps the typed
draft); with a song open it says so in the status bar and opens nothing. The Run controls tab of the AI
composer has Promote draft... (Alt+M, MG-369) for autonomous and collaborative sessions: it asks for confirmation and
merges the session's draft into main as one version.
View > Roles (MG-481) opens the Roles dock at one view of the stored role work of the open song workspace (catalog,
task cards, progress map, filters, queue, role settings, review coverage, findings, hand-offs, conflicts, results,
stage history); the Session box above the views chooses the session (catalog, cards and progress map keep their own
source choice). The task event strip (MG-470) sits under the arrangement timeline of the Arrange page: Tab reaches it,
Left and Right move between events, Enter selects the task's bars and tracks in the shared selection. Inside a view: filters toggle with Space, Alt+L clears and Alt+U refreshes; the queue
moves the selected pending task with Ctrl+Up and Ctrl+Down, retries with Alt+R and skips with Alt+K; role settings
save with Alt+S and apply with Alt+A; review coverage refreshes with Alt+U. These keys act only while focus is in that
view and never use a menu-bar access key (File, Edit, Generate, Tools, Transport, View, Help).
