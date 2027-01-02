# Studio 2.0 capability map (MG-309)

Status: design artifact, not built UI. Every named action, dock and control of the current studio (source tree at
the Round 3 baseline, `src/gui/*.cpp`) has exactly one row giving its future workspace, presentation level and a
discovery path. Companion document: [information-architecture.md](information-architecture.md).

MG-406: the Studio 2.0 shell is the default (classic behind `--shell=classic`). CTest `test_shell_parity` checks on
the live windows that every named classic menu command and panel in this map is reachable in Studio 2.0 with the same
keys; see [shell-parity.md](../../../../docs/lab/engineering/rounds/round3/performance/measured-results.md#shell-parity-and-default-shell-mg-406).

Checker: `mg_repo_check ux-capability` (CTest `ux.capability_map`; MG-844 ported it from Python) extracts named
objects with its static src/gui scan (`mg_repo_check ux-gui-inventory`) and fails on any orphan (object without a row),
stale row, duplicate, invalid field or Professional-only row without an AI-first route. Negative self-test:
`mg_repo_check ux-capability --self-test` (CTest `ux.capability_map_negative`).

Field rules (contract: specs/309-mg-309-information-architecture/contracts/capability-map-format.md):

- Workspace: Compose, Edit, Arrange, Analyze, History, or Global (header, transport, menus, settings and provider
  surfaces reachable from every workspace).
- Level: AI-first (shown in the default level), Professional (shown only in the professional level; must name a View
  menu, menu, level switch, command search or shortcut route), Both.
- Steps: design target for the number of user actions from the default AI-first level, 0..3 (0 = always visible or
  shown automatically when relevant). Targets, not measured performance.
- Notes: `alias of` marks a capability that exists twice today; the primary row is the target home.

Cross-reference hooks:

- MG-302 (baseline UX inventory, produced concurrently): when `tools/repo_check/data/ux/*inventory*.json` is merged, the
  checker also requires every `objectName` in it to be mapped. Until then it prints "MG-302 cross-check: skipped".
- MG-303 (task analysis): verify discovery paths against the journey flows when merged; duplicated provider controls
  flagged below are input for consolidation.
- Unnamed child widgets (labels, layout containers, unnamed buttons inside panels) are covered by their parent panel
  row and by the MG-302 inventory.

## Duplicates found in the current studio

The Models dock and the Provider studio both offer: request and token limits, key-file path and load, account list
and switch, and provider status. The Provider studio is the target home; the Models dock rows are marked
`alias of`. No capability is removed; consolidation is a later implementation decision with its own tests.

MG-399 decision (Studio 2.0 shell only; classic unchanged): the Models and Provider studio widgets are tabs of one AI
providers dock (`dockProviders`), Composer session and Composer workbench tabs of one AI composer dock (`dockComposer`).
Source review showed that only the account list/switch and key-file path/load pairs change the same state; those four
Models controls are hidden in that shell (parity tests in `test_dock_consolidation`). The request limit, token limit and
status pairs store or show different things (per-session provider request limit vs session budget; output tokens per
request vs session token budget; gate status vs mode summary) and both stay visible.

## Capability table

| Object | Kind | Current location | Workspace | Level | Discovery path | Steps | Notes |
|---|---|---|---|---|---|---|---|
| `actionTranscriptControls` | action | Tools > Transcripts | Global | Professional | Tools menu > Transcripts; command search | 2 | MG-492: opens the transcript controls for the open workspace project |
| `actionCliKeptReplies` | action | Tools > Claude Code replies... | Global | Both | Tools menu > Claude Code replies; command search | 2 | MG-4903: lists, shows and copies the kept answers of Claude Code; sends nothing |
| `MidiGenesisMainWindow` | window | Main window | Global | Both | Always open; hosts header, workspace tabs and transport | 0 | Shell; layout saved per workspace and level (S383) |
| `actionAbout` | action | Help > About | Global | Both | Help menu > About | 2 |  |
| `actionKeyboardReference` | action | Help > Keyboard reference (F1) | Global | Both | F1 or Help menu > Keyboard reference | 1 | MG-538: searchable reference from the live key map; native, translated key names |
| `keyboardReferenceDialog` | control | Keyboard reference dialog | Global | Both | F1 | 1 | MG-538 non-modal |
| `keyboardReferenceSearch` | control | Keyboard reference dialog | Global | Both | F1 > Search | 1 | MG-538 all words, case-insensitive |
| `keyboardReferenceTable` | control | Keyboard reference dialog | Global | Both | F1 (table) | 1 | MG-538 Section, Command, Keys, Menu path |
| `keyboardReferenceCount` | control | Keyboard reference dialog | Global | Both | F1 (count line) | 0 | MG-538 rows shown of total |
| `actionCompose` | action | Generate > Compose (Ctrl+G) | Compose | Both | Compose workspace > Create song, or Ctrl+G | 1 | Opens the composition wizard dialog |
| `actionComposerWorkbench` | action | View > Composer workbench | Compose | Both | View menu > Composer workbench, or Compose workspace (default panel) | 1 |  |
| `actionExportBundle` | action | File > Export bundle | Global | Both | File menu > Export > Production bundle; AI-first Export step | 2 |  |
| `actionExportProductionMidi` | action | File > Export production MIDI | Global | Both | File menu > Export > Production MIDI; AI-first Export step | 2 |  |
| `actionExportPlannedMidi` | action | File > Export MIDI file | Global | Both | File menu > Export MIDI file | 1 | MG-3591 the song as MIDI with every lane placed by the channel plan |
| `actionExportAssistant` | action | File > Guided export... | Global | Both | File menu > Guided export; AI-first Export step | 1 | MG-524: guided export reusing the production export; every file listed first; replace only after confirmation |
| `actionBackupNow` | action | File > Back Up Now | Global | Both | File menu > Back Up Now | 1 | MG-348: verified backup of the song workspace (MG-347 snapshot) |
| `actionBackupNamed` | action | File > Create Named Backup... | Global | Both | File menu > Create Named Backup | 1 | MG-348: named backups are never removed automatically |
| `actionRestoreBackup` | action | File > Restore Backup as New Workspace... | Global | Both | File menu > Restore Backup as New Workspace | 2 | MG-349: complete check before opening; restores into a new folder only, the open song is unchanged |
| `actionSalvageSong` | action | File > Salvage Damaged Song... | Global | Both | File menu > Salvage Damaged Song | 2 | MG-5385: makes a new song from the versions of a damaged song that can still be read; the damaged song is unchanged |
| `actionSalvageReport` | action | File > Salvage Report... | Global | Both | File menu > Salvage Report | 2 | MG-5385: shows what a salvage restore saved and what was lost |
| `salvageQuestion` | control | Message box before a salvage restore | Global | Both | File menu > Salvage Damaged Song | 2 | MG-5385: says why a backup is the better way and that the damaged song isn't changed |
| `salvageYes` | control | Message box before a salvage restore: Salvage restore button | Global | Both | File menu > Salvage Damaged Song | 3 | MG-5385: starts the salvage restore; Enter stays with Close |
| `salvageReportDialog` | control | Salvage report dialog | Global | Both | File menu > Salvage Report | 2 | MG-5385 |
| `salvageReportText` | control | Salvage report dialog: report text | Global | Both | File menu > Salvage Report | 2 | MG-5385: what was saved and what was lost, text only |
| `actionExportArchive` | action | File > Export Portable Archive... | Global | Both | File menu > Export Portable Archive | 2 | MG-353: one verified .mgarchive of the whole song (snapshot, manifest, hashes); transcripts excluded; never replaces a file |
| `actionImportMidi` | action | File > Import MIDI... | Global | Both | File menu > Import MIDI (Alt+F, P); Compose page > Develop an idea > Import MIDI idea | 2 | MG-1075: reads a standard MIDI file into the song as one undoable change; refusals in words; asks first about unsaved changes; the second file type in the dialog also estimates sections and chords (MG-1602) |
| `actionSongTuning` | action | Edit > Tuning... | Global | Both | Edit menu > Tuning (Alt+E, G) | 1 | MG-3549: how low the bass and the guitars of the song may play; set from the lowest notes when a song text or MIDI file is opened; one undo step, no note changes |
| `actionMarkHook` | action | Edit > Mark selection as hook | Edit | Both | Edit menu > Mark selection as hook (Alt+E, K) | 2 | MG-3831: the selected bars of the selected track become the hook of the song; one undo step, no note changes |
| `actionRemoveHookMark` | action | Edit > Remove hook mark | Edit | Both | Edit menu > Remove hook mark (Alt+E, E) | 2 | MG-3831: names the marked bars and forgets them; one undo step, no note changes |
| `actionFitLyric` | action | Edit > Fit words to melody | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) | 2 | MG-4123: fits marked words to the notes of one part and keeps them with the song; no note changes |
| `actionPrivateParts` | action | Edit > Private parts | Edit | Both | Edit menu > Private parts (Alt+E, I) | 2 | MG-4341: marks tracks, bars, a section or the whole song private; no AI feature gets a song with a mark |
| `privateMarksDialog` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) | 2 | MG-4341: the dialog: what to mark, the list of marks, one sentence on what a mark does and does not do |
| `privateKind` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > What to mark | 2 | MG-4341: tracks, bars, a section or the whole song |
| `privateTracks` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Tracks | 2 | MG-4341: the tracks to mark; the space bar ticks one |
| `privateSection` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Section | 2 | MG-4341: the section to mark |
| `privateFirstBar` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > First bar | 2 | MG-4341: first bar to mark |
| `privateLastBar` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Last bar | 2 | MG-4341: last bar to mark |
| `privateMark` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Mark private | 2 | MG-4341: sets the mark; it takes effect at once in every version |
| `privateNotice` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) (text) | 2 | MG-4341: what a mark does and does not do |
| `privateList` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Private parts of this song | 2 | MG-4341: every mark in words |
| `privateRemove` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Remove the mark | 2 | MG-4341: asks first and names what AI features can see afterwards |
| `privateSettle` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Settle as private song | 2 | MG-4341: shown when marks lost their place or cannot be read; makes the whole song private |
| `privateOpenCopy` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Open to AI | 2 | MG-4303: opens a restored copy whose original isn't found to AI; its own private marks stay (ruling 598) |
| `privateClose` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Close | 2 | MG-4341: closes the dialog |
| `privateStatus` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) (status) | 2 | MG-4341: the last result in words |
| `privateRemoveBox` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Remove the mark (question) | 2 | MG-4341: names what AI features can see afterwards |
| `privateRemoveYes` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Remove the mark > Remove it | 2 | MG-4341: removes the mark |
| `privateRemoveNo` | control | Private parts dialog | Edit | Both | Edit menu > Private parts (Alt+E, I) > Remove the mark > Keep it private | 2 | MG-4341: keeps the mark; the default |
| `lyricFitPart` | control | Fit words to melody dialog | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) > Part | 2 | MG-4123 the part whose notes take the words |
| `lyricFitWords` | control | Fit words to melody dialog | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) > Words | 2 | MG-4123 the marked words: syllables split by -, a stressed one led by ' |
| `lyricFitButton` | control | Fit words to melody dialog | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) > Fit | 2 | MG-4123 fits the words; changes nothing yet |
| `lyricFitReport` | control | Fit words to melody dialog | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) (report) | 2 | MG-4123 the stress share and the syllables left out |
| `lyricFitSave` | control | Fit words to melody dialog | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) > Save | 2 | MG-4123 keeps the fitted words as one undo step, no note changes |
| `lyricFitClose` | control | Fit words to melody dialog | Edit | Both | Edit menu > Fit words to melody (Alt+E, W) > Close | 2 | MG-4123 closes without keeping anything |
| `actionPadBassGuard` | action | Generate > Pad and bass guard | Compose | Both | Generate menu > Pad and bass guard (Alt+G, P) | 2 | MG-1544: off at first; repairs stuck pad and bass lines in new music and names each repair |
| `actionKeptPlans` | action | Generate > Kept AI plans | Compose | Both | Generate menu > Kept AI plans (Alt+G, K), or Show the plan on the notice | 2 | MG-4802: the paid answers of a Compose; makes a song from one without asking the AI again |
| `actionUseComposedSong` | action | Generate > Use the composed song | Compose | Both | Generate menu > Use the composed song (Alt+G, U), or the notice | 2 | MG-4843: puts a finished song in place that was made for another song, branch or version |
| `keptPlans` | control | Kept AI plans window | Compose | Both | Generate menu > Kept AI plans (Alt+G, K) | 2 | MG-4802: the window of the kept answers of a Compose |
| `keptPlansList` | control | Kept AI plans window | Compose | Both | Generate menu > Kept AI plans (Alt+G, K) > List | 2 | MG-4802: the answers, the newest first |
| `keptPlansReason` | control | Kept AI plans window | Compose | Both | Generate menu > Kept AI plans (Alt+G, K) > Text under the list | 2 | MG-4802: whether a song can be made from the chosen answer, and why not |
| `keptPlansMake` | control | Kept AI plans window | Compose | Both | Generate menu > Kept AI plans (Alt+G, K) > Make the song from this plan | 2 | MG-4802: makes the song without asking the AI again |
| `actionImportArchive` | action | File > Import Portable Archive as New Workspace... | Global | Both | File menu > Import Portable Archive as New Workspace | 2 | MG-354: every entry, name, size, type and hash checked before anything is written; imports into a new folder only, the open song is unchanged |
| `actionBackupStatus` | action | File > Backup Status... | Global | Both | File menu > Backup Status; backup status label tooltip | 1 | MG-348: last success, sticky failure, next scheduled backup, space |
| `backupStatusLabel` | control | Status bar (backup status) | Global | Both | Always visible with a song workspace; Tab focus reads "Backup status: ..." | 0 | MG-348: backup ok / backup failed / no backup yet |
| `exportAssistantDialog` | control | Guided export dialog | Global | Both | File menu > Guided export | 1 | MG-524 choices, destination, file plan |
| `exportSongMidi` | control | Guided export dialog | Global | Both | File menu > Guided export > Full song MIDI | 1 | MG-524 |
| `exportTrackMidi` | control | Guided export dialog | Global | Both | File menu > Guided export > One MIDI file per track | 1 | MG-524 |
| `exportStemMetadata` | control | Guided export dialog | Global | Both | File menu > Guided export > Stem metadata | 1 | MG-524 stems.json and DAW import checklist |
| `exportAudioPreviews` | control | Guided export dialog | Global | Both | File menu > Guided export > Audio previews | 1 | MG-524 song and per-track WAV |
| `exportNoProgramChanges` | control | Guided export dialog | Global | Both | File menu > Guided export > No program changes | 1 | MG-2246 MIDI without program changes; the sounds are chosen in the DAW |
| `exportLossPreview` | control | Guided export dialog | Global | Both | File menu > Guided export > Export loss preview | 1 | MG-1530: per track, what the export fills with defaults and which controllers it leaves out, before anything is written |
| `exportSplitPorts` | control | Export MIDI file dialog | Global | Both | File menu > Export MIDI file > Split across files when needed | 1 | MG-3591 one file per port when the lanes need more than 16 channels |
| `exportKeepSourceRoutes` | control | Export MIDI file dialog | Global | Both | File menu > Export MIDI file > Keep source routes | 1 | MG-3591 an imported song goes back to its ports and channels |
| `plannedMidiExportDialog` | control | Export MIDI file dialog | Global | Both | File menu > Export MIDI file | 1 | MG-3591 the two choices of the MIDI file export |
| `replaceFilesQuestion` | control | Question before Export MIDI file replaces files | Global | Both | File menu > Export MIDI file, when a file of that name exists | 2 | MG-4754: names every file that would be replaced; No is the default |
| `exportExcludeMuted` | control | Guided export dialog | Global | Both | File menu > Guided export > Leave out muted tracks | 1 | leave muted tracks out of the export (fa990f35f) |
| `exportSectionClips` | control | Guided export dialog | Global | Both | File menu > Guided export > One folder of clips per section | 1 | MG-3555 one folder of MIDI clips per section |
| `exportFolder` | control | Guided export dialog | Global | Both | File menu > Guided export > Folder | 1 | MG-524 destination parent folder |
| `exportBrowse` | control | Guided export dialog | Global | Both | File menu > Guided export > Browse | 2 | MG-524 folder picker |
| `exportName` | control | Guided export dialog | Global | Both | File menu > Guided export > Name | 1 | MG-524 file-safe export name (song title by default) |
| `exportPlan` | control | Guided export dialog | Global | Both | File menu > Guided export (file list) | 0 | MG-524 every file to be written; existing ones marked |
| `exportStatus` | control | Guided export dialog | Global | Both | File menu > Guided export (status line) | 0 | MG-524 destination, counts, result |
| `exportRun` | control | Guided export dialog | Global | Both | File menu > Guided export > Export | 1 | MG-524 commit; asks before replacing named files |
| `actionExtensions` | action | Tools > Extensions | Global | Professional | Tools menu > Extensions; command search | 2 | Opens the extensions dialog |
| `actionGenerateExtension` | action | Tools > Generate into selected track (extension) | Compose | Professional | Tools menu > Generate with extension; command search | 2 |  |
| `actionInstrumentBrowser` | action | View > Instrument browser | Arrange | Both | View menu > Instrument browser; Arrange workspace > Sound panel | 2 | MG-515 |
| `actionInstrumentPreview` | action | View > Instrument preview | Arrange | Both | View menu > Instrument preview, or Arrange workspace > Sound | 2 |  |
| `actionMakeVariations` | action | Generate > Make variations | Compose | Both | Compose workspace > Alternatives > Make alternative; command search | 2 |  |
| `actionNew` | action | File > New (Ctrl+N) | Global | Both | Header song menu > New song, or Ctrl+N | 1 | Unattached: New replaces the song as one undoable step and detaches the file path. In a song workspace it asks first (RP-178 F7-03) |
| `actionOpen` | action | File > Open (Ctrl+O) | Global | Both | Header song menu > Open, or Ctrl+O | 1 |  |
| `actionPlay` | action | Transport > Play/Pause (Space) | Global | Both | Header transport Play button or Space | 0 | Common transport |
| `actionQuit` | action | File > Quit (Ctrl+Q, MG-527) | Global | Both | File menu > Quit or Ctrl+Q; window close (Alt+F4) | 1 | Unsaved-changes dialog guards it |
| `actionRedo` | action | Edit > Redo (Ctrl+Y) | History | Both | Edit menu or Ctrl+Y from any workspace | 1 |  |
| `actionSaveRecoveryCopy` | action | Edit > Save Recovery Copy... | Global | Both | Edit menu; save status badge tooltip after a save failure | 1 | MG-350: the music shown now as a new project file outside the song folder; never overwrites |
| `actionRetrySave` | action | Edit > Retry save (enabled only after a failed save) | Global | Both | Edit menu or the save status badge tooltip after a save failure | 1 | MG-342: explicit retry; no automatic retry loop |
| `actionReducedMotion` | action | View > Reduce motion | Global | Both | View menu > Reduce motion; Settings > Appearance | 2 | MG-536: follows "Show animations in Windows" until the person chooses; all widget effects and dock animation; stored at once |
| `actionFollowPlayhead` | action | View > Follow playhead | Global | Both | View menu > Follow playhead | 2 | MG-536: shared playhead and layered rolls page along during playback; stored at once |
| `actionRollSoundCues` | action | View > Piano roll sound cues | Global | Both | View menu > Piano roll sound cues | 2 | MG-2218: short sounds for a note, a rest or a locked place as N, Shift+N or the note cursor moves; off at first, stored at once |
| `actionSwitchBranch` | action | Edit > Switch branch... (Ctrl+Alt+B) | History | Both | Edit menu or Ctrl+Alt+B; a list of the song's branches | 2 | MG-382: pending work stays with its branch; the switch itself writes nothing |
| `actionMergeFromBranch` | action | Edit > Merge from branch... | History | Both | Edit menu > Merge from branch; opens the merge dialog | 2 | MG-385: prepare writes nothing; conflicts default to keep current |
| `actionRestoreVersion` | action | Edit > Restore version... (Ctrl+Alt+R) | History | Both | Edit menu or Ctrl+Alt+R: list, preview summary, confirm | 3 | MG-386: restores as a new version; nothing deleted |
| `actionPromoteCandidate` | action | Edit > Promote candidate... | History | Both | Edit menu > Promote candidate: list, keep as named alternative or stage into the active branch | 3 | MG-388: main unchanged until accepted; candidate hash retained |
| `promoteDialog` | control | Promote candidate dialog | History | Both | Edit menu > Promote candidate | 2 | MG-5379 |
| `promoteAbout` | control | Promote candidate dialog: the candidate and why it is asked again | History | Both | Edit menu > Promote candidate | 2 | MG-5379, text only |
| `promoteChanges` | control | Promote candidate dialog: changed notes and conflicts | History | Both | Edit menu > Promote candidate | 2 | MG-5379: made again when the branch moves on |
| `promoteAsAlternative` | control | Promote candidate dialog: Keep as a named alternative | History | Both | Edit menu > Promote candidate | 3 | MG-5379 |
| `promoteIntoBranch` | control | Promote candidate dialog: Stage into the active branch | History | Both | Edit menu > Promote candidate | 3 | MG-5379 |
| `actionCandidateDecisions` | action | Edit > Candidate decisions... | History | Both | Edit menu > Candidate decisions: opens the candidate decisions window | 2 | MG-507..MG-510: decisions on compared candidates |
| `candidateDecisionsWindow` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 2 | MG-507 window holding the candidate decisions panel |
| `candidateDecisionsPanel` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 2 | MG-507 candidate decisions panel |
| `candidateDecisionsList` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 2 | MG-507 saved candidates as text rows (branch, role, source, status, content) |
| `candidateDecisionsName` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 2 | MG-507 name of the new alternative (suggested, editable) |
| `candidateDecisionsKeep` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-507 keep selected as named alternative (Alt+K); main unchanged, origin shown |
| `candidateDecisionsTracks` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 tracks to take (checkable list; none checked = every track) |
| `candidateDecisionsFromBar` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 first bar to take (0 = whole song) |
| `candidateDecisionsToBar` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 last bar to take (0 = whole song) |
| `candidateDecisionsChords` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 also take chord changes in these bars |
| `candidateDecisionsSections` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 also take section changes in these bars |
| `candidateDecisionsPreview` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 preview the exact result and every safety problem (Alt+P); nothing saved |
| `candidateDecisionsAccept` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-508 accept exactly the previewed part (Alt+A); disabled while unsafe |
| `candidateDecisionsAddPart` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-3359 add the chosen tracks and bars to the combination; nothing saved |
| `candidateDecisionsPreviewCombined` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-3359 preview all parts together with every overlap; nothing saved |
| `candidateDecisionsAcceptCombined` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-3359 accept exactly the combined preview as one version; disabled while unsafe |
| `candidateDecisionsClearParts` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-3359 empty the combination |
| `candidateDecisionsReason` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 2 | MG-509 reason for rejecting or restoring (optional) |
| `candidateDecisionsReject` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-509 reject the selected candidate (Alt+R); music kept, options shown |
| `candidateDecisionsRestore` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-509 withdraw the rejection (Alt+Z); history keeps both decisions |
| `candidateDecisionsExportMidi` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-510 export a Standard MIDI File |
| `candidateDecisionsExportWav` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-510 export a WAV preview (built-in synthesizer) |
| `candidateDecisionsExportBundle` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-510 export one bundle (MIDI, WAV, manifest) |
| `candidateDecisionsExportFolder` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-510 folder to export into (never overwritten) |
| `candidateDecisionsExportName` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-510 base name (a free name is suggested) |
| `candidateDecisionsExport` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-510 export the selected candidate (Alt+X); manifest ties files to the version; song unchanged |
| `candidateDecisionsRefresh` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-507 re-read the saved candidates (Alt+U) |
| `candidateDecisionsDetail` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 3 | MG-507 details of the last decision (origin, receipt) |
| `candidateDecisionsStatus` | control | Edit > Candidate decisions... (window) | History | Both | Edit menu > Candidate decisions | 2 | MG-507 status sentence of the last action |
| `actionRegisterPlanner` | action | Tools > Register planner... | Analyze | Both | Tools menu > Register planner; command palette "Register planner" | 2 | MG-638: whole-mix register proposal (octave moves); nothing changes until Apply |
| `actionStorageCleanup` | action | Tools > Storage and cleanup... | History | Both | Tools menu > Storage and cleanup; budget warning in the status bar after opening | 1 | MG-389: report, budget (warning only) and explicit, previewed removal of unwanted assistant candidates |
| `actionSearchHistory` | action | Edit > Search history... (Ctrl+Alt+H) | History | Both | Edit menu or Ctrl+Alt+H; opens the history search dialog | 1 | MG-387: filters every retained version; reads only |
| `actionRegenerate` | action | Generate > Regenerate selection (Ctrl+R) | Edit | Both | Select notes or bars, then Ctrl+R or context menu > Regenerate | 2 |  |
| `selectionProposalBar` | control | Status bar, while a selection proposal waits | Edit | Both | Shown at once when a proposal for the selection is made (Ctrl+R or an extension) | 0 | MG-3575 holds Accept and Discard; the song changes only on Accept |
| `acceptSelectionProposal` | control | Status bar, while a selection proposal waits | Edit | Both | Status bar > Accept proposal | 1 | MG-3575 apply the waiting proposal to the selection as one undo step |
| `discardSelectionProposal` | control | Status bar, while a selection proposal waits | Edit | Both | Status bar > Discard proposal | 1 | MG-3575 drop the waiting proposal; the song stays as it is |
| `actionSave` | action | File > Save (Ctrl+S) | Global | Both | Header save-state control, File menu or Ctrl+S | 1 | Header shows saved/saving/failed (MG-313 labels) |
| `actionSaveLayout` | action | View > Save layout | Global | Professional | View menu > Save layout | 1 | Per workspace and level |
| `menuTextSize` | control | View > Text size (MG-535) | Global | Both | View menu > Text size | 2 | Follows the Windows text size by default; per-user preference |
| `actionTextSizeFollowSystem` | control | View > Text size > Follow Windows text size | Global | Both | View menu > Text size > Follow Windows | 2 | MG-535 default; stored at once |
| `actionTextSize100` | control | View > Text size > 100 % | Global | Both | View menu > Text size > 100 % | 2 | MG-535 fixed studio text size |
| `actionTextSize125` | control | View > Text size > 125 % | Global | Both | View menu > Text size > 125 % | 2 | MG-535 fixed studio text size |
| `actionTextSize150` | control | View > Text size > 150 % | Global | Both | View menu > Text size > 150 % | 2 | MG-535 fixed studio text size |
| `actionTextSize175` | control | View > Text size > 175 % | Global | Both | View menu > Text size > 175 % | 2 | MG-535 fixed studio text size |
| `actionTextSize200` | control | View > Text size > 200 % | Global | Both | View menu > Text size > 200 % | 2 | MG-535 fixed studio text size |
| `actionTextSize225` | control | View > Text size > 225 % | Global | Both | View menu > Text size > 225 % | 2 | MG-535 fixed studio text size |
| `wizardDrumsFollowParts` | control | Composition wizard > Drums follow the other parts | Compose | Both | File > New song (wizard) > Drums follow the other parts | 1 | MG-3830: kicks land with the bass and closing fills fit the other parts; off by default |
| `wizardPrompt` | control | Composition wizard > Prompt | Compose | Both | File > New song (wizard) > Prompt | 1 | MG-535: wraps, at least 3 lines at every text size |
| `wizardComplexity` | control | Composition wizard > Complexity | Compose | Both | File > New song (wizard) > Complexity | 1 | MG-2989: moves in steps that change the song |
| `wizardComplexityRange` | control | Composition wizard > Complexity | Compose | Both | File > New song (wizard) > Complexity | 1 | MG-2989: says what the chosen step changes |
| `wizardCreativity` | control | Composition wizard > Creativity | Compose | Both | File > New song (wizard) > Creativity | 1 | MG-2989: three stops: Restate, As planned, Free lead |
| `wizardCreativityStop` | control | Composition wizard > Creativity | Compose | Both | File > New song (wizard) > Creativity | 1 | MG-2989: names the chosen stop |
| `actionNextPanel` | action | View > Next panel (F6) | Global | Both | F6 from any workspace; View menu > Next panel | 1 | MG-528 region focus cycling |
| `actionPreviousPanel` | action | View > Previous panel (Shift+F6) | Global | Both | Shift+F6 from any workspace; View menu > Previous panel | 1 | MG-528 region focus cycling |
| `actionKeyboardShortcuts` | action | Tools > Keyboard shortcuts | Global | Both | Tools menu > Keyboard shortcuts (Alt+T, K); Settings > Keyboard | 2 | MG-527 editable bindings; per-user preference, never song data |
| `actionShowTracks` | action | View > Panels > Tracks | Edit | Both | View menu > Panels > Tracks | 3 | MG-527: shows, raises and focuses `dockTracks` |
| `actionShowChords` | action | View > Panels > Chords | Edit | Professional | View menu > Panels > Chords | 3 | MG-527: shows, raises and focuses `dockChords` |
| `actionShowQuality` | action | View > Panels > Quality | Analyze | Both | View menu > Panels > Quality | 3 | MG-527: shows, raises and focuses `dockQuality` |
| `actionShowVariations` | action | View > Panels > Variations | Compose | Both | View menu > Panels > Alternatives (current label differs; see Current location) | 3 | MG-527: shows, raises and focuses `dockVariations` |
| `actionShowModels` | action | View > Panels > Models | Global | Both | View menu > Panels > Models | 3 | MG-527: shows, raises and focuses `dockModels` |
| `actionShowEvaluation` | action | View > Panels > Evaluation | Analyze | Professional | View menu > Panels > Evaluation | 3 | MG-527: shows, raises and focuses `dockEvaluation` |
| `actionShowMgl` | action | View > Panels > MGL plan | Compose | Professional | View menu > Panels > MGL plan | 3 | MG-527: shows, raises and focuses `dockMgl` |
| `actionShowGenerators` | action | View > Panels > Generators | Compose | Professional | View menu > Panels > Generators | 3 | MG-527: shows, raises and focuses `dockGenerators` |
| `actionShowComposerSession` | action | View > Panels > Composer session | Compose | Both | View menu > Panels > Composer session | 3 | MG-527: shows, raises and focuses `dockComposerSession` |
| `actionShowProviderStudio` | action | View > Panels > Provider studio | Global | Both | View menu > Panels > Provider studio | 3 | MG-527: shows, raises and focuses `dockProviderStudio` |
| `actionShowJobs` | action | View > Panels > Jobs | Global | Both | View menu > Panels > Tasks (current label differs; see Current location) | 3 | MG-527: shows, raises and focuses `dockJobs` |
| `actionShowLibrary` | action | View > Panels > Library | History | Both | View menu > Panels > Library | 3 | MG-527: shows, raises and focuses `dockLibrary` |
| `actionStop` | action | Transport > Stop (.) | Global | Both | Header transport Stop button or period key | 0 | Common transport |
| `actionReturnToStart` | action | Transport > Return to start (Ctrl+Home) | Global | Both | Transport menu or Ctrl+Home | 0 | MG-525 keyboard transport |
| `actionPreviousBar` | action | Transport > Previous bar ([) | Global | Both | Transport menu or [ | 0 | MG-525: one bar back; keeps playing |
| `actionNextBar` | action | Transport > Next bar (]) | Global | Both | Transport menu or ] | 0 | MG-525: one bar forward; keeps playing |
| `actionAnnouncePosition` | action | Transport > Announce position (Ctrl+Shift+Space) | Global | Both | Transport menu or Ctrl+Shift+Space | 0 | MG-525: announces the status once without moving focus |
| `transportStatus` | control | Status bar (permanent, right) | Global | Both | Always visible in the status bar | 0 | MG-525: state, bar and beat of total, track; never focusable; throttled announcements |
| `actionRecordArm` | action | Transport > Record arm active track | Edit | Both | Transport menu > Record arm active track; command search | 2 | MG-522: explicit arm of the piano roll's active track; locked tracks refused |
| `actionRecord` | action | Transport > Record (Ctrl+Shift+R) | Edit | Both | Transport menu > Record or Ctrl+Shift+R | 1 | MG-522: start/stop recording into the armed track; stop opens the recording review |
| `menuCountIn` | control | Transport > Count-in (MG-1573) | Edit | Both | Transport menu > Count-in | 2 | Count-in before recording; session setting, never stored in the song |
| `actionCountIn0` | action | Transport > Count-in > Count-in off | Edit | Both | Transport menu > Count-in > Count-in off | 2 | MG-1573 default: recording starts at once |
| `actionCountIn1` | action | Transport > Count-in > Count-in 1 bar | Edit | Both | Transport menu > Count-in > Count-in 1 bar | 2 | MG-1573 one bar of click before the take |
| `actionCountIn2` | action | Transport > Count-in > Count-in 2 bars | Edit | Both | Transport menu > Count-in > Count-in 2 bars | 2 | MG-1573 two bars of click before the take |
| `actionCountInDrums` | action | Transport > Count-in > Count-in drums | Edit | Both | Transport menu > Count-in > Count-in drums | 2 | MG-1573 adds kick and hi-hat to the click; external MIDI output only |
| `recordedTakeDropBox` | control | Main window (question before it closes) | Global | Both | Shown when the window closes while a recording waits for Keep or Discard | 0 | MG-4461 question before a recorded take is lost |
| `takeReviewDialog` | control | Review recording dialog (non-modal, after Stop) | Edit | Both | Shown when recording stops; Transport > Record | 0 | MG-522 raw notes, quantize preview, keep or discard |
| `takeSummary` | control | Review recording dialog | Edit | Both | Review recording (summary line) | 0 | MG-522 note count and input-lost note |
| `takeQuantizeGrid` | control | Review recording dialog | Edit | Both | Review recording > Quantize grid | 1 | MG-522: 1/4..1/32, default 1/16; preview only |
| `takeQuantizeStrength` | control | Review recording dialog | Edit | Both | Review recording > Strength | 1 | MG-522: 0..100 %, default 100; preview only |
| `takePreview` | control | Review recording dialog | Edit | Both | Review recording (preview list) | 0 | MG-522 raw and quantized starts per note |
| `takeKeep` | control | Review recording dialog | Edit | Both | Review recording > Keep recording | 1 | MG-522: one undo step or one workspace version |
| `takeKeepQuantized` | control | Review recording dialog | Edit | Both | Review recording > Keep quantized | 1 | MG-522: keeps the quantized preview as one step |
| `takeUseArmed` | control | Review recording dialog | Edit | Both | Review recording > Use the armed track; shown only when the track the recording was played for isn't in the song shown | 1 | MG-5279: gives the recording to the armed track; nothing is written before Keep |
| `takeDiscard` | control | Review recording dialog | Edit | Both | Review recording > Discard recording | 1 | MG-522: drops the recording; song unchanged |
| `actionPlayExternal` | action | Transport > Play on external MIDI device | Global | Both | Transport menu > Play on external MIDI device; command search | 2 | MG-523: sends the song to the chosen MIDI output; stops the in-app preview first |
| `actionMidiPanic` | action | Transport > MIDI panic (all notes off) | Global | Both | Transport menu > MIDI panic | 2 | MG-523: safe reset on every channel of the MIDI output |
| `midiOutputDevice` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices > MIDI output | 2 | MG-523: None or a device; choosing opens it |
| `midiOutputStatus` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices (output status line) | 1 | MG-523: off, connected, playing, disconnected or failed |
| `actionMidiDevices` | action | Transport > MIDI devices... | Global | Both | Transport menu > MIDI devices; command search | 2 | MG-521: choose the MIDI input device; nothing opens until chosen |
| `midiDevicesDialog` | control | MIDI devices dialog (non-modal) | Global | Both | Transport menu > MIDI devices | 1 | MG-521 device choice, status and activity |
| `midiInputDevice` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices > MIDI input | 2 | MG-521: None or a device; choosing opens it |
| `midiRefresh` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices > Refresh list | 2 | MG-521 re-lists devices |
| `midiInputStatus` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices (status line) | 1 | MG-521: off, connected, disconnected or failed with the reason |
| `midiInputActivity` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices (activity line) | 1 | MG-521: last received message and count; never recorded |
| `midiCheckLoopback` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices > Check loopback | 2 | MG-2554: sends test notes to the chosen output and counts what comes back on the chosen input; runs only on this click |
| `midiLoopbackReport` | control | MIDI devices dialog | Global | Both | Transport menu > MIDI devices (loopback report line) | 2 | MG-2554: notes sent, returned and lost, or the reason the check could not run |
| `actionThemeDark` | action | View > Dark theme | Global | Both | View menu > Theme > Dark; Settings > Appearance | 2 |  |
| `actionThemeHighContrast` | action | View > High contrast | Global | Both | View menu > Theme > High contrast; Settings > Appearance | 2 |  |
| `actionThemeSystem` | action | View > Follow system theme | Global | Both | View menu > Follow system theme | 1 | MG-403 default; follows Windows dark and high contrast |
| `actionThemeLight` | action | View > Light theme | Global | Both | View menu > Theme > Light; Settings > Appearance | 2 | Tokens from MG-312 |
| `actionTrackMixer` | action | View > Track mixer | Arrange | Both | View menu > Track mixer; Arrange workspace > Mixer | 2 | MG-516 |
| `actionUndo` | action | Edit > Undo (Ctrl+Z) | History | Both | Edit menu or Ctrl+Z from any workspace; History workspace lists steps | 1 | Shared undo stack across workspaces |
| `approvedSoundFonts` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | MG-514: approved SoundFonts with recorded license and approver |
| `dockChords` | dock | Right dock 'Chords' | Edit | Professional | Edit workspace > right inspector > Chords; View menu > Chords | 2 |  |
| `dockComposerSession` | dock | Right dock 'Composer session' | Compose | Both | Compose workspace > Session panel (AI-first progress view) | 1 | Studio 2.0: AI composer > Session tab (MG-399) |
| `dockComposerWorkbench` | dock | Right dock 'Composer workbench' | Compose | Both | Compose workspace (default panel); View menu > Composer workbench | 1 | Studio 2.0: AI composer > Workbench tab (MG-399) |
| `dockEvaluation` | dock | Bottom dock 'Evaluation' | Analyze | Professional | Analyze workspace > Evaluation tab; View menu > Evaluation | 2 |  |
| `dockGenerators` | dock | Right dock 'Generators' | Compose | Professional | Compose workspace > Generators; View menu > Generators; command search | 2 | Preserves the full strategy catalog |
| `dockJobs` | dock | Bottom dock 'Jobs' | Global | Both | Header task status > open task list; View menu > Tasks | 1 | Shows actual task counts and states |
| `dockLibrary` | dock | Right dock 'Library' | History | Both | History workspace > Library; File menu > Library | 2 | Rebuildable index, not a second master |
| `dockMgl` | dock | Right dock 'MGL plan' | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 2 | Unsaved editor text is distinct from the stored plan |
| `dockModels` | dock | Right dock 'Models' | Global | Both | Header provider status > Providers and models; View menu > Providers | 2 | Never opened automatically; opening it sends nothing; Studio 2.0: AI providers > Setup tab (MG-399) |
| `dockProviderStudio` | dock | Right dock 'Provider studio' | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 2 | Consent, budgets, retention; never contacts a provider by itself; Studio 2.0: AI providers > Provider studio tab (MG-399) |
| `dockQuality` | dock | Bottom dock 'Quality' | Analyze | Both | Analyze workspace (default panel); AI-first Review step | 1 | Symbolic metrics, reported separately from taste and listening |
| `dockTracks` | dock | Left dock 'Tracks' | Edit | Both | Edit and Arrange workspaces, left region (always visible in Professional); AI-first track summary | 1 | Track visibility independent of mute/solo/lock (AutoCreator section 4) |
| `dockVariations` | dock | Bottom dock 'Variations' | Compose | Both | Compose workspace > Alternatives panel | 1 |  |
| `instrumentBrowser` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 1 | MG-515 panel root |
| `instrumentBrowserDock` | dock | Instrument browser dock (bottom) | Arrange | Both | View menu > Instrument browser; Arrange workspace > Sound panel | 1 | MG-515 |
| `instrumentBrowserStatus` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 1 | MG-515 status |
| `saveBadge` | control | Status bar (permanent save status) | Global | Both | Always visible in the status bar; Tab focus reads "Save status: ..." | 0 | MG-342: no changes / unsaved changes / saving / saved (version N) / save failed |
| `branchBadge` | control | Status bar (permanent active branch) | Global | Both | Always visible for song workspaces; Tab focus reads "Active branch: ..." | 0 | MG-382: text, not colour |
| `ownProfileNote` | control | Status bar, only when the studio was started with `--profile` | Global | Both | Always visible in the status bar while the studio uses a profile of its own | 0 | MG-5234: names the profile folder and says that keys are forgotten when the studio closes; text, not colour |
| `historyAuthor` | control | History search dialog: Author (anyone, you, any agent, system) | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historyBranch` | control | History search dialog: Branch (all or one branch) | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historyDecision` | control | History search dialog: Decision kind | History | Both | Edit menu > Search history | 1 | MG-387: reject lists versions on which a proposal was rejected |
| `historyFrom` | control | History search dialog: From time (UTC, inclusive) | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historyInstrument` | control | History search dialog: Instrument (track name, program:<n> or trk:<id>) | History | Both | Edit menu > Search history | 1 | MG-387: versions whose change touched that track |
| `historyModel` | control | History search dialog: Model label | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historyProvider` | control | History search dialog: Provider profile | History | Both | Edit menu > Search history | 1 | MG-387: versions without a recorded provider never match |
| `historyResults` | control | History search dialog: Results list (newest first: time, author, provider, operation, change summary) | History | Both | Edit menu > Search history | 1 | MG-387: plain text rows |
| `historyRole` | control | History search dialog: Agent role | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historySearch` | control | History search dialog: Search button (default) | History | Both | Edit menu > Search history | 1 | MG-387: reads only |
| `historySearchDialog` | control | History search dialog: History search dialog root | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historySection` | control | History search dialog: Section (label or bar:<start bar>) | History | Both | Edit menu > Search history | 1 | MG-387: changed notes, chords or section settings in that section |
| `historyStatus` | control | History search dialog: Status text (matches, versions searched, refusals) | History | Both | Edit menu > Search history | 0 | MG-387 |
| `historyTo` | control | History search dialog: To time (UTC, inclusive) | History | Both | Edit menu > Search history | 1 | MG-387 |
| `historyUseWindow` | control | History search dialog: Limit to a time window | History | Both | Edit menu > Search history | 1 | MG-387 |
| `mergeCommit` | control | Merge dialog: Merge button | History | Both | Edit menu > Merge from branch | 2 | MG-385: the person's merge commit (refused while conflicts are unresolved) |
| `mergeConflicts` | control | Merge dialog: Conflict table (item, why, base, current, incoming, choice) | History | Both | Edit menu > Merge from branch | 1 | MG-385: text rows, keep current by default |
| `mergeDialog` | control | Merge dialog: Merge dialog root | History | Both | Edit menu > Merge from branch | 1 | MG-385 |
| `mergePrepare` | control | Merge dialog: Prepare merge button | History | Both | Edit menu > Merge from branch | 1 | MG-385: reads only |
| `mergeScope` | control | Merge dialog: Scope (whole song, active track, bar range) | History | Both | Edit menu > Merge from branch | 1 | MG-385 |
| `mergeSource` | control | Merge dialog: Merge from (branch or named version) | History | Both | Edit menu > Merge from branch | 1 | MG-385 |
| `mergeStatus` | control | Merge dialog: Status text (changes taken, conflicts left) | History | Both | Edit menu > Merge from branch | 0 | MG-385 |
| `mergeFindingsText` | control | Merge dialog: text above the findings of the merged song | History | Both | Edit menu > Merge from branch | 1 | MG-4773 |
| `mergeFindings` | control | Merge dialog: findings of the merged song, one box each | History | Both | Edit menu > Merge from branch | 2 | MG-4773: Merge stores the song when every finding is ticked |
| `mergeNewerNotes` | control | Merge dialog: newer notes the merge takes out | History | Both | Edit menu > Merge from branch | 1 | MG-4929: names them before the merge |
| `registerPlannerApply` | control | Register planner dialog: Apply proposal button (one undoable step) | Analyze | Both | Tools menu > Register planner | 2 | MG-638: person only; stale and locked changes refused |
| `registerPlannerClose` | control | Register planner dialog: Close without changing the song | Analyze | Both | Tools menu > Register planner | 1 | MG-638 |
| `registerPlannerDialog` | control | Register planner dialog: whole-mix register planner root | Analyze | Both | Tools menu > Register planner | 1 | MG-638: proposal only |
| `registerPlannerOverlaps` | control | Register planner dialog: Overlapping parts that collide (bands, notes, sections) | Analyze | Both | Tools menu > Register planner | 1 | MG-638 |
| `registerPlannerSummary` | control | Register planner dialog: Collisions before and after the proposal | Analyze | Both | Tools menu > Register planner | 1 | MG-638 |
| `registerPlannerTable` | control | Register planner dialog: Bands per track (role, lane, current, suggested, shift, status; locked parts fixed) | Analyze | Both | Tools menu > Register planner | 1 | MG-638 |
| `storageApplyBudget` | control | Storage dialog: Apply budget button | History | Both | Tools menu > Storage and cleanup | 1 | MG-389: person only |
| `storageBudget` | control | Storage dialog: Storage budget in MiB | History | Both | Tools menu > Storage and cleanup | 1 | MG-389: default 2048 MiB |
| `storageCandidates` | control | Storage dialog: Assistant candidates with eligibility and reasons (checkable when removable) | History | Both | Tools menu > Storage and cleanup | 1 | MG-389: rejected candidates marked; kept until removed here |
| `storageDialog` | control | Storage dialog: Storage and cleanup dialog root | History | Both | Tools menu > Storage and cleanup | 1 | MG-389 |
| `storageLevel` | control | Storage dialog: Budget level text (within budget, approaching, over) | History | Both | Tools menu > Storage and cleanup | 0 | MG-389: warning only |
| `storagePreview` | control | Storage dialog: Preview removal button | History | Both | Tools menu > Storage and cleanup | 1 | MG-389: reads only |
| `storageRemove` | control | Storage dialog: Remove previewed button (confirmation) | History | Both | Tools menu > Storage and cleanup | 2 | MG-389: exactly the previewed plan; cannot be undone |
| `storagePermanent` | control | Storage dialog: Statement that a removal is permanent | History | Both | Tools menu > Storage and cleanup | 0 | MG-3813: Undo and Restore version cannot bring a candidate back |
| `storageReport` | control | Storage dialog: What the history stores (kinds, versions, candidates, shared content, growth) | History | Both | Tools menu > Storage and cleanup | 0 | MG-389 |
| `storageStatus` | control | Storage dialog: Status text | History | Both | Tools menu > Storage and cleanup | 0 | MG-389 |
| `storageUse` | control | Storage dialog: What uses the space, largest first | History | Both | Tools menu > Storage and cleanup | 0 | MG-3813: every kind with its size and share, reads only |
| `storageWarnPercent` | control | Storage dialog: Warn from this percentage of the budget | History | Both | Tools menu > Storage and cleanup | 1 | MG-389: default 80 |
| `instrumentFallback` | control | Instrument preview dock | Global | Both | Shown automatically next to the instrument source when FluidSynth cannot be used | 0 | MG-514 visible fallback banner |
| `instrumentFamily` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 GM family filter |
| `instrumentPreviewDock` | dock | Bottom dock 'Instrument preview' | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `accountEmail` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `accountKey` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Credential entry; never stored in the song or exports |
| `accountNotice` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `activeAccount` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `addAnthropicProvider` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `addCustomProvider` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `addLocalProfile` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `apiKeyField` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Credential entry; never stored in the song or exports |
| `apiKeyStatus` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `backendApply` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `backendStatus` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `barEstimate` | control | Composition wizard | Compose | Both | Compose workspace > Create song > length estimate | 1 |  |
| `chordEditor` | control | Chords dock content | Edit | Professional | Edit workspace right inspector > Chords; View menu > Chords | 2 |  |
| `claudeAccounts` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioAccounts`; consolidate in the Provider studio (flag for MG-302/303); hidden in the Studio 2.0 AI providers dock (MG-399 parity test) |
| `claudeWorkspaceId` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `composerSessionPanel` | control | Composer session dock content | Compose | Both | Compose workspace > Session panel | 1 |  |
| `composerWorkbench` | control | Composer workbench dock content | Compose | Both | Compose workspace > Workbench | 1 |  |
| `compositionWizard` | control | Dialog from Generate > Compose | Compose | Both | Compose workspace > Create song (Ctrl+G) | 1 | AI-first brief form |
| `consentAllow` | control | Consent dialog (modal, before a request) | Global | Both | Appears before any provider request; also Provider studio > Consent | 0 |  |
| `consentDeny` | control | Consent dialog (modal, before a request) | Global | Both | Appears before any provider request; also Provider studio > Consent | 0 | Deny never falls back to another provider |
| `consentDialog` | control | Consent dialog (modal, before a request) | Global | Both | Appears before any provider request; also Provider studio > Consent | 0 |  |
| `consentPersistent` | control | Consent dialog (modal, before a request) | Global | Both | Appears before any provider request; also Provider studio > Consent | 0 |  |
| `consentSession` | control | Consent dialog (modal, before a request) | Global | Both | Appears before any provider request; also Provider studio > Consent | 0 |  |
| `consentSummary` | control | Consent dialog (modal, before a request) | Global | Both | Appears before any provider request; also Provider studio > Consent | 0 |  |
| `customProviderHost` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `customProviderPort` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `evaluationExportCsv` | control | Evaluation dock | Analyze | Professional | Analyze workspace > Evaluation tab > Export CSV; View menu > Evaluation | 3 |  |
| `evaluationExportJson` | control | Evaluation dock | Analyze | Professional | Analyze workspace > Evaluation tab > Export JSON; View menu > Evaluation | 3 |  |
| `evaluationPanel` | control | Evaluation dock content | Analyze | Professional | Analyze workspace > Evaluation tab; View menu > Evaluation | 2 |  |
| `evaluationPlot` | control | Evaluation dock | Analyze | Professional | Analyze workspace > Evaluation tab; View menu > Evaluation | 2 |  |
| `evaluationRefresh` | control | Evaluation dock | Analyze | Professional | Analyze workspace > Evaluation tab > Refresh; View menu > Evaluation | 3 |  |
| `originalityPanel` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 2 | MG-3808: page: near-literal screen of the song against chosen references |
| `originalityAdd` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: opens the file chooser; the file is read only |
| `originalityApproval` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: own work, or approved for this use |
| `originalityApprover` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: needed for an approved reference |
| `originalityMode` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: top line, every voice or all tracks together |
| `originalityName` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808 |
| `originalityReferences` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: the chosen references with version and approver |
| `originalityRemove` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808 |
| `originalityResult` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: read-only: outcome, places, provenance record and error rates |
| `originalityRun` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: off without a reference |
| `originalityStatus` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808: read-only |
| `originalityVersion` | control | Evaluation dock, tab Originality | Analyze | Professional | Analyze workspace > Evaluation tab > Originality; View menu > Evaluation | 3 | MG-3808 |
| `extensionDisable` | control | Extensions dialog | Global | Professional | Tools menu > Extensions; command search | 3 |  |
| `extensionEnable` | control | Extensions dialog | Global | Professional | Tools menu > Extensions; command search | 3 | Extensions disabled by default |
| `extensionMessage` | control | Extensions dialog | Global | Professional | Tools menu > Extensions; command search | 3 |  |
| `extensionRescan` | control | Extensions dialog | Global | Professional | Tools menu > Extensions; command search | 3 |  |
| `extensionsDialog` | control | Extensions dialog | Global | Professional | Tools menu > Extensions; command search | 2 |  |
| `extensionsTable` | control | Extensions dialog | Global | Professional | Tools menu > Extensions; command search | 3 |  |
| `fluidLibraryBrowse` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `fluidLibraryPath` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `generatorApply` | control | Generators dock (Alt+A) | Compose | Professional | Compose workspace > Generators; View menu > Generators > Apply (Alt+A), one undo step | 3 |  |
| `generatorBars` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Bars | 3 |  |
| `generatorBrowser` | control | Generators dock content | Compose | Professional | Compose workspace > Generators; View menu > Generators | 2 |  |
| `generatorCategory` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Category | 3 |  |
| `generatorCompare` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > A/B comparison | 3 |  |
| `generatorDetails` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Details | 3 |  |
| `generatorExport` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Export preview | 3 |  |
| `generatorIncludeDisabled` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > IncludeDisabled | 3 |  |
| `generatorKeepA` | control | Generators dock (Alt+K) | Compose | Professional | Compose workspace > Generators; View menu > Generators > Keep as A (Alt+K) | 3 |  |
| `generatorKeepB` | control | Generators dock (Alt+B) | Compose | Professional | Compose workspace > Generators; View menu > Generators > Keep as B (Alt+B) | 3 |  |
| `generatorParams` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Params | 3 |  |
| `generatorPinSeed` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > PinSeed | 3 |  |
| `generatorPreview` | control | Generators dock (Alt+P) | Compose | Professional | Compose workspace > Generators; View menu > Generators > Preview (Alt+P) | 3 | Preview never changes the song |
| `generatorAudition` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Audition | 3 | Audition plays the preview; never changes the song |
| `generatorPreviewRole` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > PreviewRole | 3 |  |
| `generatorResetParams` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > ResetParams | 3 |  |
| `generatorRole` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Role | 3 |  |
| `generatorSearch` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Search | 3 |  |
| `generatorSeed` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Seed | 3 |  |
| `generatorSeedPolicy` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > SeedPolicy | 3 |  |
| `generatorStartBar` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > StartBar | 3 |  |
| `generatorStatus` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Status | 3 |  |
| `generatorGuardNote` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Preview of a pad or bass strategy | 3 | MG-1544 says what the pad and bass guard would change and why; changes nothing |
| `generatorStop` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Preview, then Stop | 3 | MG-1544 gives up the running preview; its result is never shown |
| `generatorTable` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Table | 3 |  |
| `generatorTarget` | control | Generators dock | Compose | Professional | Compose workspace > Generators; View menu > Generators > Target | 3 |  |
| `instrumentPreviewPitch` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 audition pitch |
| `instrumentPreviewPitchButton` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 audition (shared transport) |
| `instrumentPreviewPitchName` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 note name of the audition pitch |
| `instrumentResults` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 1 | MG-515 GM programs; Enter auditions |
| `instrumentSearch` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser; command search | 1 | MG-515 search by name, family or number |
| `instrumentSetTrack` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 one undo step |
| `instrumentSource` | control | Instrument preview dock | Global | Both | Header transport > Instrument source; View menu > Instrument preview | 2 | MG-514: automatic, oscillator or FluidSynth |
| `instrumentStopPreview` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 |
| `instrumentTrack` | control | Instrument browser dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument browser | 2 | MG-515 target track |
| `jobManager` | control | Jobs dock content | Global | Both | Header task status > task list | 1 |  |
| `keyFilePath` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioKeyFilePath`; consolidate in the Provider studio (flag for MG-302/303); hidden in the Studio 2.0 AI providers dock (MG-399 parity test) |
| `keyFileStatus` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `layeredPianoRoll` | control | Studio 2.0 shell, Edit workspace > Layered roll (MG-393); not in the classic window | Edit | Both | Edit tab (default editor); replaces `pianoRoll` after parity | 1 | MG-407 raster roll; classic window unchanged. MG-530: accessible list with one item per note in view (pitch, bar and beat, length, velocity, track, states); every note operation by key, Alt+Up/Down switch track |
| `overlapPickList` | control | Not yet placed (layered roll overlay, MG-415) | Edit | Both | Opens inside the layered roll when a press hits overlapping notes; keyboard Up/Down/Enter/Escape | 1 | Hosted with `layeredPianoRoll`; not in the main window yet |
| `quantizeReasons` | control | Studio 2.0 shell, Edit workspace > Layered roll, shown with a quantize preview | Edit | Both | Edit tab > select notes > More > Move notes to the grid; the list appears with the preview | 0 | MG-1503..1575 piano roll tools (a1ca5dac3) (MG-1566): why each note of the shown quantize preview moves; hidden without a preview |
| `voiceFindings` | control | Studio 2.0 shell, Edit workspace > Layered roll, shown with voice-leading findings | Edit | Both | Edit tab > Tab from the roll to the findings list; Enter selects the finding's two notes | 1 | MG-1565: located voice-leading findings; hidden while empty |
| `noteContextMenu` | control | Studio 2.0 shell, Edit workspace > Layered roll, opened on the cursor note | Edit | Both | Edit tab > move the note cursor > Shift+F10 or the Menu key | 1 | MG-1565: Copy, Duplicate, Delete, Louder, Softer; focus returns to the roll |
| `layeredRollGlSurface` | control | Not yet placed (optional OpenGL surface of the layered roll, MG-429) | Edit | Both | Internal drawing surface behind the layered roll; chosen by the render setting (Off/Auto/On), never receives input | 0 | Off by default; software fallback is the full implementation |
| `pianoKeyboardMenu` | control | Not yet placed (layered roll keyboard context menu, MG-416) | Edit | Both | Right-click or Shift+F10 on the layered roll keyboard (Edit view); middle-C label setting | 2 | Hosted with `layeredPianoRoll`; not in the main window yet |
| `arrangementTimelineView` | control | Not yet placed (timeline view, MG-432..436) | Arrange | Both | Arrange workspace centre once the studio shell hosts it (MG-392..406) | 1 | Read-only arrangement view; MG-531 keyboard equivalents of every pointer action (keyboard.md, Arrangement timeline keys) and spoken cell status with recorded AI work, Ctrl+L arrangement listing; MG-532 locked clips dashed (noncolour cue); not docked yet |
| `timelineScrollBar` | control | Not yet placed (timeline view, MG-436) | Arrange | Both | Part of `arrangementTimelineView`; keyboard scroll and fit commands | 1 | Hosted with the timeline view |
| `sectionEditPanel` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 Section editing panel |
| `sectionEditSection` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 section choice |
| `sectionEditOperation` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 move/duplicate/resize/split, MG-1160 delete |
| `sectionEditTarget` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 move destination |
| `sectionEditValue` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 bars for resize/split |
| `sectionEditNotePolicy` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 note policy |
| `sectionEditHarmonyPolicy` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 harmony policy |
| `sectionEditPreview` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 preview |
| `sectionEditCommit` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 commit as one undo step |
| `sectionEditShortenTarget` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3778 shorten target length in bars |
| `sectionEditShortenPeak` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3778 peak section kept by the shortening |
| `sectionEditShortenPreview` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3778 lists the removed bars, sections and roles before anything changes |
| `sectionEditShortenAccept` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3778 applies exactly the shorten preview as one undo step |
| `sectionEditFillPart` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3834 drum part that gets the fill |
| `sectionEditFillVariation` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3834 variation number of the fill |
| `sectionEditFillPreview` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3834 shows a drum fill in the bar before the section, here and over the piano roll, before anything changes |
| `sectionEditFillKeep` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3834 applies exactly the previewed fill as one undo step |
| `sectionEditFillDiscard` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-3834 drops the previewed fill; the song is unchanged |
| `sectionEditSummary` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 preview summary text |
| `sectionEditStatus` | control | Studio 2.0 shell, right, Section inspector | Arrange | Professional | View menu > Panels > Section inspector | 2 | MG-437 status |
| `trackManagerPanel` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 Track manager panel |
| `trackManagerList` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 tracks in song order |
| `trackManagerUp` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 move up |
| `trackManagerDown` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 move down |
| `trackManagerRemove` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 remove with confirmation |
| `trackManagerName` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 new name |
| `trackManagerRename` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 rename |
| `trackManagerProgram` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 GM instrument number |
| `trackManagerSetProgram` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 set instrument |
| `trackManagerGroup` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 group label |
| `trackManagerSetGroup` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 set group |
| `trackManagerColor` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 custom colour (view preference) |
| `trackManagerSetColor` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 set colour |
| `trackManagerResetColor` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 palette colour |
| `trackManagerAddName` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 new track name |
| `trackManagerAddRole` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 new track role |
| `trackManagerAdd` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 add track |
| `trackManagerStatus` | control | Studio 2.0 shell, left, Track manager | Arrange | Professional | View menu > Panels > Track manager | 2 | MG-438 status |
| `harmonyLanePanel` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 Harmony lane panel |
| `harmonyLaneList` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 chords and key changes by bar and beat |
| `harmonyEditKind` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 harmony change kind |
| `harmonySymbol` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 chord symbol |
| `harmonyBar` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 bar |
| `harmonyBeat` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 beat |
| `harmonyLength` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 length in beats |
| `harmonyLock` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 chord lock |
| `harmonyKeyTonic` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 key tonic |
| `harmonyKeyScale` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 key scale |
| `harmonyPreview` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 preview |
| `harmonyCommit` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 commit as one undo step |
| `harmonySummary` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 preview summary |
| `harmonyStatus` | control | Studio 2.0 shell, bottom, Harmony lane | Arrange | Professional | View menu > Panels > Harmony lane | 2 | MG-439 status |
| `motifLanePanel` | control | Studio 2.0 shell, bottom, Motif lane | Arrange | Professional | View menu > Panels > Motif lane | 2 | MG-440 Motif lane panel (read-only) |
| `motifLaneFilter` | control | Studio 2.0 shell, bottom, Motif lane | Arrange | Professional | View menu > Panels > Motif lane | 2 | MG-440 motif filter |
| `motifLaneList` | control | Studio 2.0 shell, bottom, Motif lane | Arrange | Professional | View menu > Panels > Motif lane | 2 | MG-440 motifs and occurrences with relations |
| `motifLaneDetail` | control | Studio 2.0 shell, bottom, Motif lane | Arrange | Professional | View menu > Panels > Motif lane | 2 | MG-440 selected item details |
| `energyCurvePanel` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 Energy curve panel |
| `energyCurveChart` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 intended (dashed) vs measured (solid) chart |
| `energyCurveNote` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 measurement caveat |
| `energyCurveList` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 sections with intended and measured energy |
| `energyTargetSection` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 section to retarget |
| `energyTargetValue` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 energy target 0..1 |
| `energySetTarget` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 set target (no notes change) |
| `energyRequestGeneration` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 explicit generation request |
| `energyCurveStatus` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-441 status |
| `energySectionInspection` | control | Studio 2.0 shell, bottom, Energy curve | Arrange | Professional | View menu > Panels > Energy curve | 2 | MG-1438 selected section: measured energy per bar, bars in the mean and the busiest bar (read-only) |
| `templatePanel` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 Arrangement templates panel; not docked yet |
| `templateFilter` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 filter by name, id, alias or family; not docked yet |
| `templateFamily` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 family filter; not docked yet |
| `templateList` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 template catalog list; not docked yet |
| `templateDetail` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 sections of the selected template; not docked yet |
| `templateApplyRoles` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 silence tracks without a part; not docked yet |
| `templatePreview` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 preview of the alternative (song unchanged); not docked yet |
| `templateCreate` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 create draft alternative (branch or new file; never overwrites); not docked yet |
| `templateStatus` | control | Not yet placed (arrangement template panel, MG-442) | Arrange | Both | Arrange workspace > Templates once the studio shell hosts it (MG-392..406) | 2 | MG-442 status; not docked yet |
| `briefPanel` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 Song brief panel (prompt and musical fields); not docked yet |
| `briefPrompt` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 free-text description of the song; not docked yet |
| `briefGenre` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 genre profile or not set; not docked yet |
| `briefMood` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 mood words; not docked yet |
| `briefTempo` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 tempo in BPM or not set; not docked yet |
| `briefMeterNumerator` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 beats per bar or not set; not docked yet |
| `briefMeterDenominator` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 beat unit; not docked yet |
| `briefSeconds` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 target duration or not set; not docked yet |
| `briefLayers` | control | Song brief panel (MG-447) | Compose | Both | Compose workspace > Brief | 2 | MG-3538 number of tracks of an AI song, drums included, or not set |
| `briefTuning` | control | Song brief panel (MG-447) | Compose | Both | Compose workspace > Brief | 2 | MG-3538 low tuning of bass and guitars, or standard |
| `briefInstruments` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 instruments, one per line; not docked yet |
| `briefConstraints` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 constraints, one per line; not docked yet |
| `briefIssues` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 field problems and imitation warning; not docked yet |
| `briefPlan` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 Plan song: saves the brief first, then requests planning (nothing sent while typing); not docked yet |
| `briefStatus` | control | Not yet placed (song brief panel, MG-447) | Compose | Both | Compose workspace > Brief once the studio shell hosts it (MG-402..406) | 2 | MG-447 save and refusal status; not docked yet |
| `quickStartWizard` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 New song wizard (brief, provider, location, review) |
| `quickStartTitle` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 song title |
| `quickStartProviders` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 offline (default) or a configured provider profile; choosing sends nothing |
| `quickStartProviderNote` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 explains that requests need consent later |
| `quickStartKeyNote` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-4498 note about a key in the typed text |
| `quickStartParent` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 folder in which the song folder is created |
| `quickStartBrowse` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 browse for the parent folder |
| `quickStartFolder` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 proposed song folder path |
| `quickStartLocationNotes` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 location problems and network-share or sync-folder warnings |
| `quickStartSuggest` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-5250 a folder that isn't synced, for this song only; shown beside the sync-folder warning |
| `quickStartReview` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 summary before creation |
| `quickStartPlanNow` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 start planning after the workspace is created |
| `quickStartBack` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 previous step |
| `quickStartNext` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 next step (validates the page) |
| `quickStartCreate` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 Create song: workspace saved before any planning |
| `quickStartCancel` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 cancel; the typed draft is kept |
| `quickStartStatus` | control | File > New song... (wizard dialog, MG-448) | Compose | Both | File menu > New song... | 1 | MG-448 status and refusals |
| `promptTemplatePanel` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 Prompt template panel (original genre and arrangement starting points); not docked yet |
| `promptTemplateCategory` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 genre or arrangement filter; not docked yet |
| `promptTemplateFilter` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 filter by name, id or description; not docked yet |
| `promptTemplateList` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 template list; not docked yet |
| `promptTemplateDescription` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 description of the selected template; not docked yet |
| `promptTemplateParam_*` | control-family | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 one editor per template parameter (choice, number, short text); not docked yet |
| `promptTemplatePreview` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 exact description the template puts into the brief; not docked yet |
| `promptTemplateApply` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 Use template: fills the brief draft, sends nothing; not docked yet |
| `promptTemplateStatus` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-449 status and refusals; not docked yet |
| `promptHistoryPanel` | control | Not yet placed (prompt history panel, MG-450) | History | Both | History workspace > Prompts once the studio shell hosts it (MG-402..406) | 2 | MG-450 Prompt history panel (the musician's past requests, independent of transcripts); not docked yet |
| `promptHistorySearch` | control | Not yet placed (prompt history panel, MG-450) | History | Both | History workspace > Prompts once the studio shell hosts it (MG-402..406) | 2 | MG-450 search past requests; not docked yet |
| `promptHistoryList` | control | Not yet placed (prompt history panel, MG-450) | History | Both | History workspace > Prompts once the studio shell hosts it (MG-402..406) | 2 | MG-450 past requests, newest first; not docked yet |
| `promptHistoryReuse` | control | Not yet placed (prompt history panel, MG-450) | History | Both | History workspace > Prompts once the studio shell hosts it (MG-402..406) | 2 | MG-450 Reuse: back into the brief as a draft, nothing started; not docked yet |
| `promptHistoryDelete` | control | Not yet placed (prompt history panel, MG-450) | History | Both | History workspace > Prompts once the studio shell hosts it (MG-402..406) | 2 | MG-450 Delete words: erases the request text, song unchanged; not docked yet |
| `promptHistoryStatus` | control | Not yet placed (prompt history panel, MG-450) | History | Both | History workspace > Prompts once the studio shell hosts it (MG-402..406) | 2 | MG-450 status and copies notice; not docked yet |
| `planCardPanel` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 Plan card (structure, chords, themes, tracks, estimated duration in plain language); not docked yet |
| `planCardSource` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 which plan is shown: accepted, detached reference or preview; not docked yet |
| `planCardText` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 plan in plain language (read-only); not docked yet |
| `planCardEdit` | control | AI composer tab Plan card > Edit plan | Compose | Both | Compose workspace > AI composer > Plan card > Edit plan | 2 | MG-451/MG-452 follow-up: opens the plan editor with an unsaved draft of the shown plan |
| `panelHelpHeader` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: help strip above every panel (catalogue name and purpose) |
| `panelHelpText` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: the panel's catalogue help line |
| `panelHelpTabText` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: help line of the current tab inside a tabbed panel |
| `panelHelpButton` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: opens the panel reference for this panel (MG-605) |
| `panelHelpView` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor), with the help button | 1 | MG-2585 panel help: small view with the panel's name, help, home, Panels group and keys; Escape closes it |
| `panelHelpLine` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor), with the help button | 1 | MG-2585 panel help: one line of that view |
| `panelHelpEmpty` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: guided empty state shown when the panel has nothing to show |
| `panelHelpEmptyReason` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: why the panel is empty (no song, no notes, no stored songs) |
| `panelHelpPrimary` | control | Every panel > help strip | Global | Both | Top of every panel (dock, Studio page area or Panels tab anchor) | 1 | MG-599 panel help: the one next action of the empty state (New song..., Open..., Compose...) |
| `planCardAdvanced` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 Advanced: show the same plan as canonical MGL; not docked yet |
| `planCardMgl` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 canonical MGL of the shown plan (read-only); not docked yet |
| `planCardStored` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 show the stored plan of the current version; not docked yet |
| `planCardPreview` | control | Not yet placed (plan card panel, MG-451) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-402..406) | 2 | MG-451 preview a plan offline from the brief; nothing saved or sent; not docked yet |
| `regionLockPanel` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 Region locks panel; not docked yet |
| `regionLockList` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 locks with range, tracks, kinds and reason (lock glyph); not docked yet |
| `regionLockScope` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 what to lock (section, track, chords, notes, bars); not docked yet |
| `regionLockSection` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 section to lock; not docked yet |
| `regionLockStartBar` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 first bar; not docked yet |
| `regionLockEndBar` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 last bar (inclusive); not docked yet |
| `regionLockTrack` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 track to lock; not docked yet |
| `regionLockAspect` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-1559 what the lock protects (everything, time or edit); not docked yet |
| `regionLockReason` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 reason (required); not docked yet |
| `regionLockAdd` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 add lock (one undo step, person only); not docked yet |
| `regionLockRemove` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 remove selected lock; not docked yet |
| `regionLockStatus` | control | Not yet placed (region lock panel, MG-443) | Arrange | Both | Arrange workspace > Region locks once the studio shell hosts it (MG-392..406) | 2 | MG-443 status; not docked yet |
| `agentOverlayPanel` | control | Not yet placed (AI overlay panel, MG-444) | Arrange | Both | Arrange workspace > AI overlay once the studio shell hosts it (MG-392..406) | 2 | MG-444 AI work on tracks and sections panel; not docked yet |
| `agentOverlayGrid` | control | Not yet placed (AI overlay panel, MG-444) | Arrange | Both | Arrange workspace > AI overlay once the studio shell hosts it (MG-392..406) | 2 | MG-444 tracks x sections grid with stored statuses and exact counts (no percentages); MG-531 cells spoken with track, section and bars, arrangement listing as the grid's description; not docked yet |
| `agentOverlayDetail` | control | Not yet placed (AI overlay panel, MG-444) | Arrange | Both | Arrange workspace > AI overlay once the studio shell hosts it (MG-392..406) | 2 | MG-444 real proposal, candidate revision and branch ids of the selected cell; not docked yet |
| `agentOverlayUnscoped` | control | Not yet placed (AI overlay panel, MG-444) | Arrange | Both | Arrange workspace > AI overlay once the studio shell hosts it (MG-392..406) | 2 | MG-444 AI work without a recorded track or section; not docked yet |
| `agentOverlayRefresh` | control | Not yet placed (AI overlay panel, MG-444) | Arrange | Both | Arrange workspace > AI overlay once the studio shell hosts it (MG-392..406) | 2 | MG-444 read the stored AI work again; not docked yet |
| `agentOverlayStatus` | control | Not yet placed (AI overlay panel, MG-444) | Arrange | Both | Arrange workspace > AI overlay once the studio shell hosts it (MG-392..406) | 2 | MG-444 status; not docked yet |
| `roleCatalogPanel` | control | Studio 2.0 shell, Roles dock (role catalog panel, MG-467) | Compose | Both | View > Roles > Catalog | 2 | MG-467 the 20 role contracts with real capabilities and one stored status each (available, assigned, skipped, completed, contract only, unknown) |
| `roleCatalogSource` | control | Studio 2.0 shell, Roles dock (role catalog panel, MG-467) | Compose | Both | View > Roles > Catalog | 2 | MG-467 stored session the statuses come from (durable sessions newest first, composer session, none) |
| `roleCatalogRefresh` | control | Studio 2.0 shell, Roles dock (role catalog panel, MG-467) | Compose | Both | View > Roles > Catalog | 2 | MG-467 read the stored role work again |
| `roleCatalogList` | control | Studio 2.0 shell, Roles dock (role catalog panel, MG-467) | Compose | Both | View > Roles > Catalog | 2 | MG-467 roles with symbol, status word, token colour and exact task counts |
| `roleCatalogDetail` | control | Studio 2.0 shell, Roles dock (role catalog panel, MG-467) | Compose | Both | View > Roles > Catalog | 2 | MG-467 contract and capabilities of the selected role |
| `roleCatalogStatus` | control | Studio 2.0 shell, Roles dock (role catalog panel, MG-467) | Compose | Both | View > Roles > Catalog | 2 | MG-467 status counts or the reason statuses are unknown |
| `roleTaskCardsPanel` | control | Studio 2.0 shell, Roles dock (role task cards panel, MG-468) | Compose | Both | View > Roles > Task cards | 2 | MG-468 one card per stored task |
| `taskCardsSession` | control | Studio 2.0 shell, Roles dock (role task cards panel, MG-468) | Compose | Both | View > Roles > Task cards | 2 | MG-468 stored session whose tasks are shown |
| `taskCardsRole` | control | Studio 2.0 shell, Roles dock (role task cards panel, MG-468) | Compose | Both | View > Roles > Task cards | 2 | MG-468 role filter |
| `taskCardsRefresh` | control | Studio 2.0 shell, Roles dock (role task cards panel, MG-468) | Compose | Both | View > Roles > Task cards | 2 | MG-468 read the stored tasks again |
| `taskCardsList` | control | Studio 2.0 shell, Roles dock (role task cards panel, MG-468) | Compose | Both | View > Roles > Task cards | 2 | MG-468 assignment, region and tracks, provider and recorded model, status, budget and last result per task |
| `taskCardsStatus` | control | Studio 2.0 shell, Roles dock (role task cards panel, MG-468) | Compose | Both | View > Roles > Task cards | 2 | MG-468 shown and total card counts or the reason none are shown |
| `progressMapPanel` | control | Studio 2.0 shell, Roles dock (progress map panel, MG-469) | Arrange | Both | View > Roles > Progress map | 2 | MG-469 tracks by sections with stored task statuses |
| `progressMapSession` | control | Studio 2.0 shell, Roles dock (progress map panel, MG-469) | Arrange | Both | View > Roles > Progress map | 2 | MG-469 stored session the progress comes from |
| `progressMapRefresh` | control | Studio 2.0 shell, Roles dock (progress map panel, MG-469) | Arrange | Both | View > Roles > Progress map | 2 | MG-469 read the stored tasks again |
| `progressMapGrid` | control | Studio 2.0 shell, Roles dock (progress map panel, MG-469) | Arrange | Both | View > Roles > Progress map | 2 | MG-469 not started, queued, running, draft, approved or blocked per cell with exact counts (no percentages) |
| `progressMapDetail` | control | Studio 2.0 shell, Roles dock (progress map panel, MG-469) | Arrange | Both | View > Roles > Progress map | 2 | MG-469 tasks of the selected cell with id, status and reason |
| `progressMapStatus` | control | Studio 2.0 shell, Roles dock (progress map panel, MG-469) | Arrange | Both | View > Roles > Progress map | 2 | MG-469 cell counts per status |
| `taskEventStrip` | control | Studio 2.0 shell, Arrange page under the arrangement timeline (task event strip, MG-470) | Arrange | Both | View > Workspaces > Arrange (Tab to the strip) | 2 | MG-470 stored task bars and proposal markers on the arrangement axis; click or Enter selects the exact region |
| `provenanceBadge` | control | Not yet placed (provenance badge, MG-471) | Compose | Both | Compose workspace > Review > next to a result once the studio shell hosts it (MG-392..406) | 2 | MG-471 authorship badge (person, Claude, Qwen, local model, algorithmic, mock, replay, unknown provider, system); not docked yet |
| `timelineComparePanel` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 Compare versions panel (read only); not docked yet |
| `timelineCompareBefore` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 before version; not docked yet |
| `timelineCompareAfter` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 after version; not docked yet |
| `timelineCompareMode` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 side by side or overlay; not docked yet |
| `timelineCompareAxis` | control | Review page, History section, Timeline comparison view | History | Both | Review page, Alt+7, then the Timeline comparison view | 2 | MG-1386 draw both versions by beats or by time |
| `timelineCompareRun` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 compare (read only); not docked yet |
| `timelineCompareBeforeLabel` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 Before: version shown; not docked yet |
| `timelineCompareAfterLabel` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 After: version shown; not docked yet |
| `timelineCompareBeforeView` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 before timeline (synchronized); not docked yet |
| `timelineCompareAfterView` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 after timeline (synchronized); not docked yet |
| `timelineCompareStrip` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 difference strip over the after timeline (+/-/~ with patterns); not docked yet |
| `timelineCompareDiff` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 differences as text; not docked yet |
| `timelineCompareStatus` | control | Not yet placed (compare versions panel, MG-445) | History | Both | History workspace > Compare versions once the studio shell hosts it (MG-392..406) | 2 | MG-445 status; not docked yet |
| `planEditorPanel` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 Plan editor panel (edit before starting the task graph); not docked yet |
| `planEditorPlans` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 saved plans with status and revision count; not docked yet |
| `planEditorNew` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 new unsaved plan (default sections); not docked yet |
| `planEditorName` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan name; not docked yet |
| `planEditorPrompt` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 musical prompt (typing stores nothing); not docked yet |
| `planEditorGenre` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 genre; not docked yet |
| `planEditorMood` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 mood; not docked yet |
| `planEditorKey` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 key; not docked yet |
| `planEditorTempo` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 tempo (20-300 BPM); not docked yet |
| `planEditorMeterNumerator` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 beats per bar; not docked yet |
| `planEditorMeterDenominator` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 beat unit; not docked yet |
| `planEditorTarget` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 target duration (estimate warning); not docked yet |
| `planEditorInstruments` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 instruments; not docked yet |
| `planEditorConstraints` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 constraints, one per line; not docked yet |
| `planEditorSections` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 sections with name and bars; not docked yet |
| `planEditorAddSection` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 add section; not docked yet |
| `planEditorRemoveSection` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 remove section; not docked yet |
| `planEditorSectionUp` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 move section earlier; not docked yet |
| `planEditorSectionDown` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 move section later; not docked yet |
| `planEditorKindForm` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan form work; not docked yet |
| `planEditorKindHarmony` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan harmony work; not docked yet |
| `planEditorKindMotif` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan motif work; not docked yet |
| `planEditorKindReview` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan review work; not docked yet |
| `planEditorKindBass` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan bass work per section; not docked yet |
| `planEditorKindRhythm` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan rhythm work per section; not docked yet |
| `planEditorKindOrchestration` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan orchestration work per section; not docked yet |
| `planEditorKindExpression` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 plan expression work per section; not docked yet |
| `planEditorPreview` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 validate and preview without saving; not docked yet |
| `planEditorTaskTree` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 tasks the plan would create by region; not docked yet |
| `planEditorPreviewText` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 preview text and problems by field; not docked yet |
| `planEditorRejectReason` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 reason for rejecting; not docked yet |
| `planEditorAlternativeName` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 alternative plan name; not docked yet |
| `planEditorMode` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 session mode for start; not docked yet |
| `planEditorBranch` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 target branch for start; not docked yet |
| `planEditorSave` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 save revision (stale refused); not docked yet |
| `planEditorReject` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 reject plan (person only); not docked yet |
| `planEditorAlternative` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 create alternative (source unchanged); not docked yet |
| `planEditorStart` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 start session from the saved plan (no provider work); not docked yet |
| `planEditorStatus` | control | Not yet placed (plan editor panel, MG-452) | Compose | Both | Compose workspace > Plan once the studio shell hosts it (MG-392..406) | 2 | MG-452 status; not docked yet |
| `regionInstructionPanel` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 Region instruction panel; not docked yet |
| `regionInstructionText` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 instruction text (typing stores nothing); not docked yet |
| `regionInstructionFromBar` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 first bar; not docked yet |
| `regionInstructionToBar` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 last bar (inclusive); not docked yet |
| `regionInstructionTracks` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 tracks (none ticked = every track); not docked yet |
| `regionInstructionChosen` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 chosen notes from the editor; not docked yet |
| `regionInstructionClearNotes` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 clear chosen notes; not docked yet |
| `regionInstructionConstraints` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 constraints, one per line; not docked yet |
| `regionInstructionRole` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 role profile; not docked yet |
| `regionInstructionShowScope` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 show the exact payload scope (nothing sent); not docked yet |
| `regionInstructionScope` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 payload scope text or problems by field; not docked yet |
| `regionInstructionSave` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 save the instruction (person only); not docked yet |
| `regionInstructionSaved` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 saved instructions with song version; not docked yet |
| `regionInstructionStatus` | control | Not yet placed (region instruction panel, MG-453) | Compose | Both | Compose workspace > Region instruction once the studio shell hosts it (MG-392..406) | 2 | MG-453 status; not docked yet |
| `approvalInboxPanel` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 Approval inbox panel; not docked yet |
| `approvalInboxList` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 waiting plans, candidates and milestones by stage and scope (text rows); not docked yet |
| `approvalInboxRationale` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 reason for the decision; not docked yet |
| `approvalInboxCompareWith` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 compare with the base or another candidate; not docked yet |
| `approvalInboxApprove` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 approve selected (Alt+A; person only); not docked yet |
| `approvalInboxReject` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 reject selected (Alt+R); not docked yet |
| `approvalInboxCompare` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 compare selected candidate (Alt+C; stores nothing); not docked yet |
| `approvalInboxRefresh` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 read waiting items again (Alt+U); not docked yet |
| `approvalInboxReplace` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-1454 carry the selected stale candidate onto the newest version (Alt+P); offered or refused with reasons, recorded once; not docked yet |
| `approvalInboxPromote` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-1456 promote the selected recovered candidate to a draft branch recovered/<task key> (Alt+O); approves nothing; not docked yet |
| `approvalInboxRecovered` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-1456 list of candidates recovered after an interruption, apart from the waiting items; never approved by themselves; not docked yet |
| `approvalInboxCompareText` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 comparison text; not docked yet |
| `approvalInboxStatus` | control | Not yet placed (approval inbox panel, MG-454) | Compose | Both | Compose workspace > Review > Approval inbox once the studio shell hosts it (MG-392..406) | 2 | MG-454 status; not docked yet |
| `proposalDetailPanel` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 Proposal detail panel (read only); not docked yet |
| `proposalDetailHeader` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 role, source (mock, native or provider), profile, model label, stale state; not docked yet |
| `proposalDetailRationale` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 summary supplied with the result (never shown as reasoning); not docked yet |
| `proposalDetailChanges` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 changed notes with bar, beat, before and after; not docked yet |
| `proposalDetailMetrics` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 symbolic measures base and candidate (unknown stays unknown); not docked yet |
| `proposalDetailText` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 full detail as text; not docked yet |
| `proposalDetailStatus` | control | Not yet placed (proposal detail panel, MG-455) | Compose | Both | Compose workspace > Review > Proposal detail once the studio shell hosts it (MG-392..406) | 2 | MG-455 status; not docked yet |
| `inlineCorrectionPanel` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 Inline correction panel; not docked yet |
| `inlineCorrectionParent` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 candidate being corrected (stays unchanged); not docked yet |
| `inlineCorrectionText` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 what to fix in the region; not docked yet |
| `inlineCorrectionFromBar` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 first bar to correct; not docked yet |
| `inlineCorrectionToBar` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 last bar to correct; not docked yet |
| `inlineCorrectionTracks` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 tracks to correct; not docked yet |
| `inlineCorrectionChosen` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 chosen notes; not docked yet |
| `inlineCorrectionKind` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 offline correction kind; not docked yet |
| `inlineCorrectionAmount` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 correction amount; not docked yet |
| `inlineCorrectionRequest` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 create a corrected child candidate (person only); not docked yet |
| `inlineCorrectionLineage` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 original to corrected lineage of the task; not docked yet |
| `inlineCorrectionStatus` | control | Not yet placed (inline correction panel, MG-456) | Compose | Both | Compose workspace > Review > Correct a proposal once the studio shell hosts it (MG-392..406) | 2 | MG-456 status; not docked yet |
| `agentFindingsPanel` | control | Studio 2.0 shell, Roles dock (agent findings panel, MG-472) | Compose | Both | View > Roles > Findings | 2 | MG-472 Agent findings panel (read only) |
| `agentFindingsTable` | control | Studio 2.0 shell, Roles dock (agent findings panel, MG-472) | Compose | Both | View > Roles > Findings | 2 | MG-472 findings with severity word, role, where, explanation, source; Enter or double-click jumps to the bars and notes |
| `agentFindingsCaveats` | control | Studio 2.0 shell, Roles dock (agent findings panel, MG-472) | Compose | Both | View > Roles > Findings | 2 | MG-472 metric caveats or the stated-finding label of the current finding |
| `agentFindingsText` | control | Studio 2.0 shell, Roles dock (agent findings panel, MG-472) | Compose | Both | View > Roles > Findings | 2 | MG-472 all findings as text |
| `agentFindingsStatus` | control | Studio 2.0 shell, Roles dock (agent findings panel, MG-472) | Compose | Both | View > Roles > Findings | 2 | MG-472 status |
| `agentHandoffPanel` | control | Studio 2.0 shell, Roles dock (agent handoff panel, MG-473) | Compose | Both | View > Roles > Hand-offs | 2 | MG-473 Agent hand-off panel (read only) |
| `agentHandoffTable` | control | Studio 2.0 shell, Roles dock (agent handoff panel, MG-473) | Compose | Both | View > Roles > Hand-offs | 2 | MG-473 tasks with input version, outputs and stale words |
| `agentHandoffDetail` | control | Studio 2.0 shell, Roles dock (agent handoff panel, MG-473) | Compose | Both | View > Roles > Hand-offs | 2 | MG-473 selected task: inputs, hand-offs, outputs, edges and traces |
| `agentHandoffText` | control | Studio 2.0 shell, Roles dock (agent handoff panel, MG-473) | Compose | Both | View > Roles > Hand-offs | 2 | MG-473 all hand-offs as text |
| `agentHandoffStatus` | control | Studio 2.0 shell, Roles dock (agent handoff panel, MG-473) | Compose | Both | View > Roles > Hand-offs | 2 | MG-473 status |
| `taskConflictPanel` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 Task conflict panel |
| `taskConflictOverlaps` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 independent tasks with overlapping scopes |
| `taskConflictProposals` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 pending proposals that change the same music |
| `taskConflictCompare` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 compare the selected pair (Alt+C); stores nothing |
| `taskConflictRebaseA` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 rebase proposal A (Alt+A) |
| `taskConflictRebaseB` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 rebase proposal B (Alt+B) |
| `taskConflictRejectA` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 reject proposal A (Alt+J); person-only decision |
| `taskConflictRejectB` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 reject proposal B (Alt+E); person-only decision |
| `taskConflictResult` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 result of the last action |
| `taskConflictText` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 all conflicts as text |
| `taskConflictStatus` | control | Studio 2.0 shell, Roles dock (task conflict panel, MG-474) | Compose | Both | View > Roles > Conflicts | 2 | MG-474 status |
| `resultSummaryPanel` | control | Studio 2.0 shell, Roles dock (result summary panel, MG-475) | Compose | Both | View > Roles > Results | 2 | MG-475 Agent result summary panel (read only) |
| `resultSummaryCounts` | control | Studio 2.0 shell, Roles dock (result summary panel, MG-475) | Compose | Both | View > Roles > Results | 2 | MG-475 outputs per outcome |
| `resultSummaryTable` | control | Studio 2.0 shell, Roles dock (result summary panel, MG-475) | Compose | Both | View > Roles > Results | 2 | MG-475 outputs with outcome word, recorded reason and stored artifact |
| `resultSummaryText` | control | Studio 2.0 shell, Roles dock (result summary panel, MG-475) | Compose | Both | View > Roles > Results | 2 | MG-475 plain-text summary |
| `resultSummaryStatus` | control | Studio 2.0 shell, Roles dock (result summary panel, MG-475) | Compose | Both | View > Roles > Results | 2 | MG-475 status |
| `stageHistoryPanel` | control | Studio 2.0 shell, Roles dock (stage history panel, MG-476) | History | Both | View > Roles > Stage history | 2 | MG-476 Stage history panel (read only) |
| `stageHistoryStages` | control | Studio 2.0 shell, Roles dock (stage history panel, MG-476) | History | Both | View > Roles > Stage history | 2 | MG-476 stages with status word and recorded UTC times |
| `stageHistoryTimeline` | control | Studio 2.0 shell, Roles dock (stage history panel, MG-476) | History | Both | View > Roles > Stage history | 2 | MG-476 recorded session events, decisions and checkpoints |
| `stageHistoryText` | control | Studio 2.0 shell, Roles dock (stage history panel, MG-476) | History | Both | View > Roles > Stage history | 2 | MG-476 full stage history as text |
| `stageHistoryStatus` | control | Studio 2.0 shell, Roles dock (stage history panel, MG-476) | History | Both | View > Roles > Stage history | 2 | MG-476 status |

| `candidateBrowserPanel` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 Candidate browser panel |
| `candidateBrowserTask` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 filter by task |
| `candidateBrowserBranch` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 filter by branch |
| `candidateBrowserSection` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 filter by section |
| `candidateBrowserProvider` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 filter by provider profile |
| `candidateBrowserStatus` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 filter by status |
| `candidateBrowserTable` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 stored candidates with status in words |
| `candidateBrowserOpen` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 open the proposal detail of the selected candidate |
| `candidateBrowserRefresh` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 read the stored candidates again |
| `candidateBrowserArchive` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-1456 diverse archive of an autonomous run in the archive's own order (read only) |
| `candidateBrowserAudition` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-1456 audition the selected archive song (Alt+L); reads the version only |
| `candidateBrowserGenerate` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-1456 empty state: ask the host to generate candidates for the current selection (Alt+G); stores nothing |
| `candidateBrowserChooseUnlike` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-3853 choose unlike candidates over the shown rows (Alt+I); reads only |
| `candidateBrowserOpenDraft` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-3853 open the selected kept member as its own draft (Alt+W); switches the branch, writes nothing |
| `candidateBrowserUnlike` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-3853 unlike candidates: kept members with similarity, left-out rows with reason and code |
| `candidateBrowserUnlikeLimit` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-3853 similarity limit of the unlike choice (Alt+Y, 0.80 by default) |
| `candidateBrowserTag` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-2542 filter by tag |
| `candidateBrowserStatusText` | control | View > Compare candidates > Candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Candidates tab | 2 | MG-497 status |
| `candidateDiffPanel` | control | View > Compare candidates > Differences (Compare dock) | Compose | Both | View menu > Compare candidates > Differences tab | 2 | MG-498 Before and after note differences panel |
| `candidateDiffSummary` | control | View > Compare candidates > Differences (Compare dock) | Compose | Both | View menu > Compare candidates > Differences tab | 2 | MG-498 added, removed, changed and unchanged counts |
| `candidateDiffLegend` | control | View > Compare candidates > Differences (Compare dock) | Compose | Both | View menu > Compare candidates > Differences tab | 2 | MG-498 legend of the cues in words |
| `candidateDiffRoll` | control | View > Compare candidates > Differences (Compare dock) | Compose | Both | View menu > Compare candidates > Differences tab | 2 | MG-498 shown version with the differences drawn over it (read only) |
| `candidateDiffList` | control | View > Compare candidates > Differences (Compare dock) | Compose | Both | View menu > Compare candidates > Differences tab | 2 | MG-498 one labelled row per note difference |
| `candidateDiffStatus` | control | View > Compare candidates > Differences (Compare dock) | Compose | Both | View menu > Compare candidates > Differences tab | 2 | MG-498 status |
| `sideBySidePanel` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 Base and candidate side by side panel |
| `sideBySideBaseLabel` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 which version the upper roll shows |
| `sideBySideBaseRoll` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 base version (read only) |
| `sideBySideCandidateLabel` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 which candidate the lower roll shows |
| `sideBySideCandidateRoll` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 candidate (read only) |
| `sideBySideSelection` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 selected notes on both sides and notes without a counterpart |
| `sideBySidePromote` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 promote candidate after confirmation (the approval path decides) |
| `sideBySideStatus` | control | View > Compare candidates > Side by side (Compare dock) | Compose | Both | View menu > Compare candidates > Side by side tab | 2 | MG-499 status |
| `abAuditionPanel` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 A/B audition panel |
| `abAuditionPlay` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 play or pause the side being heard |
| `abAuditionHearA` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 hear the original at the same position |
| `abAuditionHearB` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 hear the candidate at the same position |
| `abAuditionToggle` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 switch A/B at the same position (Ctrl+T) |
| `abAuditionState` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 active side, play state and position in words |
| `abAuditionJudge` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1389 the judge reading of this pair in words (read-only, reachable by Tab) |
| `abAuditionAligned` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-500 candidate settings replaced by the original for a fair comparison |
| `abAuditionLoopFrom` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-501 first bar to loop |
| `abAuditionLoopTo` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-501 last bar to loop |
| `abAuditionLeadIn` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-501 bars of lead-in before the loop |
| `abAuditionLeadOut` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-501 bars of lead-out after the loop |
| `abAuditionLoopApply` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-501 loop the chosen bars with lead-in and lead-out |
| `abAuditionLoopClear` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-501 stop looping; nothing else changes |
| `abAuditionStartBar` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab (Alt+U) | 2 | MG-1073 both sides start at this bar's first beat |
| `abAuditionStop` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab (Alt+S) | 2 | MG-1073 releases every note, all-notes-off, back to the start bar |
| `abAuditionCancel` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab (Alt+Q or Escape) | 2 | MG-1073 cancel: stop and unload the pair |
| `abAuditionAlignment` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab (Alt+Z) | 2 | MG-1381 what a switch keeps: the same bar and beat, or the same elapsed time |
| `abAuditionAccept` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab (Ctrl+Shift+A) | 2 | MG-1382 works out the result, asks, and adds side B to the song as one version |
| `abAuditionKeys` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1382 the panel's current keys in words |
| `abAuditionOutcome` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1382 what happened to the candidate, in words |
| `fairPairPanel` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 fair pair controls: two candidates that differ in one setting only |
| `fairPairOrigin` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 seed, track, bars and method of both sides, and whether the pair is fair |
| `fairPairTrack` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 track that both sides make again |
| `fairPairWholeSong` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 the whole song, or only the bars below |
| `fairPairFrom` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 first bar to make again |
| `fairPairTo` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 last bar to make again |
| `fairPairSeed` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 seed used for both sides |
| `fairPairSetting` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 the one setting that only side B has |
| `fairPairReason` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 why a choice is greyed out for the chosen bars |
| `fairPairMake` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 make the pair offline and load it as A and B |
| `fairPairStatus` | control | View > Compare candidates > A/B (Compare dock) | Compose | Both | View menu > Compare candidates > A/B tab | 2 | MG-1384 result of the last request |

| `compareMetricsPanel` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 Compare metrics panel |
| `compareMetricsInputs` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 candidates being compared |
| `compareMetricsBaseReference` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 base version of the first candidate as reference column |
| `compareMetricsChangedOnly` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 show only metrics that differ from the reference |
| `compareMetricsFilter` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 filter metrics by id |
| `compareMetricsRun` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 measure the chosen candidates side by side (no score, nothing written) |
| `compareMetricsTable` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 raw value, units, normalized value, confidence, target fit and difference per metric and column; unknown kept unknown |
| `compareMetricsSample` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-2630 how many versions each column rests on |
| `compareMetricsSectionNote` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-1385 which metrics are shown by section |
| `compareMetricsSections` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-1385 values of the chosen metrics by section and version |
| `compareMetricsSectionDrawing` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-1385 drawing of the focused metric by section, with a gap where nothing was measured |
| `compareMetricsFindings` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 localized findings (bar, track, phrase), advisory |
| `compareMetricsProvenance` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 inputs, verified hashes, metric registry, style and fingerprint |
| `compareMetricsStatus` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 status |
| `compareMetricsStyle` | control | View > Compare candidates > Metrics (Compare dock) | Compose | Both | View menu > Compare candidates > Metrics tab | 2 | MG-502 style for the advisory target ranges (song, none or a registry style) |
| `candidateAnnotationPanel` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 Candidate annotations panel |
| `candidateAnnotationCandidate` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 candidate being annotated |
| `candidateAnnotationNote` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 the person's note about the candidate |
| `candidateAnnotationFavorite` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 mark the candidate as a favourite |
| `candidateAnnotationTags` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 tags separated by commas |
| `candidateAnnotationSave` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 save the annotation as a new version (music unchanged) |
| `candidateAnnotationClear` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 clear the annotation (earlier versions stay in history) |
| `candidateAnnotationTagFilter` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 show only candidates with a tag |
| `candidateAnnotationFavoritesOnly` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 show only favourite candidates |
| `candidateAnnotationList` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 annotated candidates of the task |
| `candidateAnnotationStatus` | control | View > Compare candidates > Notes (Compare dock) | Compose | Both | View menu > Compare candidates > Notes tab | 2 | MG-503 status |
| `preferenceFeedbackPanel` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 Preference feedback panel |
| `preferenceFirst` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 first candidate to compare |
| `preferenceSecond` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 second candidate to compare |
| `preferenceReason` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 optional reason for the choice |
| `preferenceChooseFirst` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 record a preference for the first candidate (local only) |
| `preferenceChooseSecond` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 record a preference for the second candidate (local only) |
| `preferenceNoPreference` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 record no preference between the two |
| `preferenceChoices` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 recorded choices of the task |
| `preferenceSummary` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 counts and local estimate with its provisional label; not quality |
| `preferenceReset` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 reset the task's choices after confirmation; music and candidates stay |
| `preferenceStatus` | control | View > Compare candidates > Preferences (Compare dock) | Compose | Both | View menu > Compare candidates > Preferences tab | 2 | MG-504 status |
| `revisionRequestPanel` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 Revision request panel |
| `revisionRequestParent` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 candidate to revise (stays unchanged) |
| `revisionRequestText` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 what to change, in words |
| `revisionRequestFromBar` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 first bar of the region |
| `revisionRequestToBar` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 last bar of the region |
| `revisionRequestTracks` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 tracks of the region |
| `revisionRequestRoute` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 typed offline edit or request in words to a provider |
| `revisionRequestEditKind` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 kind of typed change |
| `revisionRequestAmount` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 amount of the typed change |
| `revisionRequestProfile` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 provider profile for a request in words |
| `revisionRequestModel` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 model label shown with the result |
| `revisionRequestIncludeNote` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 include the annotation note (explicit, off by default) |
| `revisionRequestIncludeReasons` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 include preference reasons (explicit, off by default) |
| `revisionRequestPreview` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 exact payload with size and fingerprint before sending |
| `revisionRequestSubmit` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 save the request, then apply offline or send after consent |
| `revisionRequestList` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 revision requests of the task with their state |
| `revisionRequestStatus` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-505 status |
| `aiActionRegenerateSelection` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 regenerate the selected notes' bars; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionVarySelection` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 alternatives of the selection; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionReviseSelection` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 typed or worded revision of the selected notes; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionRegenerateSection` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 regenerate the section or bar range; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionVarySection` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 alternatives of the section; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionReviseSection` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 revision of the section; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionRegenerateTrack` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 regenerate the whole track; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionVaryTrack` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 alternatives of the track; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionReviseTrack` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 2 | MG-594 revision of the track; disabled entries say why; preview first, result is a candidate for approval |
| `aiActionUnavailable` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 1 | MG-594 disabled entry: AI actions need a song workspace |
| `contextAiMenu` | control | Editor context menu (layered roll, classic roll, arrangement timelines) | Edit | Both | Right click, Menu key or Shift+F10 in the editor > AI actions | 1 | MG-594 AI actions context menu |
| `contextAiActions` | control | Main window (no visible widget) | Global | Both | Installed with the window; owns the AI actions menu and toolbar | 0 | MG-594 controller object |
| `toolbarAiActions` | control | AI actions toolbar (Studio 2.0 shown; classic hidden, window toolbar menu) | Edit | Both | Toolbar, or the window's toolbar menu in the classic studio | 1 | MG-594 AI actions toolbar; placement decided by MG-584 |
| `actionAiRegenerate` | control | AI actions toolbar | Edit | Both | Ctrl+Alt+G or toolbar AI Regenerate | 1 | MG-594 regenerate the most specific target of the editor used last |
| `actionAiVary` | control | AI actions toolbar | Edit | Both | Ctrl+Alt+Y or toolbar AI Vary | 1 | MG-594 alternatives of the most specific target |
| `actionAiRevise` | control | AI actions toolbar | Edit | Both | Ctrl+Alt+E or toolbar AI Revise | 1 | MG-594 revise the most specific target |
| `contextActionDialog` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 preview dialog (non-modal) |
| `contextActionTarget` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 resolved target in words |
| `contextActionCount` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 number of alternatives (vary) |
| `contextActionSeed` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 seed (alternatives use seed + index) |
| `contextActionEditKind` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 typed edit kind (revise offline) |
| `contextActionAmount` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 typed edit amount |
| `contextActionWords` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 what the person wants, in words |
| `contextActionDensity` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-2582 steering: sparser, same or denser than the notes there now |
| `contextActionRegister` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-2582 steering: lower, same or higher register |
| `contextActionContour` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-2582 steering: same, rising, falling or arch contour |
| `contextActionRoute` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 offline engine or connected model (unavailable without a provider) |
| `contextActionRouteNote` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4844 names the route and the AI of now |
| `contextActionPreview` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 read-only preview text: counts, locked tracks, route, engine |
| `contextActionRefresh` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 preview again |
| `contextActionCreate` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 stores the request and candidates for approval; the song does not change |
| `contextActionOpenApprovals` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 opens the AI composer Approvals tab |
| `contextActionClose` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 closes the dialog |
| `contextActionStatus` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-594 outcome in words |
| `contextActionProgress` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4443 how many of the alternatives have ended; shown while a model is asked |
| `contextActionElapsed` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4443 time since the action started; shown while a model is asked |
| `contextActionCancel` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4443 ends the request and sends no further one; shown while a model is asked |
| `contextActionAnswer` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 text of an answer that is not stored; read-only; shown while such an answer waits |
| `contextActionAnswerNote` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 says what happened to the answer and why it is not stored |
| `contextActionStoreAnswer` | control-family | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 tries again to store the answer in the song; nothing is sent |
| `contextActionCopyAnswer` | control-family | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 copies the answer to the clipboard |
| `contextActionSaveAnswer` | control-family | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 saves the answer as a file; the answer stays in the window |
| `contextActionCreateOff` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 says why Create candidate is off while an answer waits |
| `actionAnswerDropBox` | control | AI action preview dialog | Edit | Both | Editor context menu or AI actions toolbar > an action | 2 | MG-4448 question before an answer that could not be stored is lost: discard or go back |
| `aiActivityButton` | control | Status bar (permanent, right) | Global | Both | Always visible in the status bar | 0 | MG-595 summary of AI work ('AI: idle', 'AI: 1 working, 2 to approve'); one click opens the AI activity view |
| `dockAiActivity` | control | AI activity dock, Studio 2.0 shell (right area; placement decided by MG-584) | Global | Both | Status bar > AI activity button | 1 | MG-595 AI activity dock, hidden until opened |
| `aiActivityView` | control | AI activity dock (right area; placement decided by MG-584) | Global | Both | Status bar > AI activity button | 1 | MG-595 what the AI is doing now, from durable records only |
| `aiActivitySummary` | control | AI activity dock (right area; placement decided by MG-584) | Global | Both | Status bar > AI activity button | 1 | MG-595 summary line |
| `aiActivityRefresh` | control | AI activity dock (right area; placement decided by MG-584) | Global | Both | Status bar > AI activity button > Refresh | 1 | MG-595 re-reads the stored records; nothing is sent |
| `aiActivityList` | control | AI activity dock (right area; placement decided by MG-584) | Global | Both | Status bar > AI activity button (list) | 1 | MG-595 working now, approvals, sessions with counted progress, actions needing attention, recorded cost; Enter opens details |
| `aiActivityHint` | control | AI activity dock (right area; placement decided by MG-584) | Global | Both | Status bar > AI activity button | 1 | MG-595 explains counted progress and Enter |
| `aiActivityTimer` | control | Main window (no visible widget) | Global | Both | Runs while the window is visible | 0 | MG-595 5-second read-only refresh |
| `aiActivityWindow` | control | AI activity window (classic studio; the Studio 2.0 shell uses the dock) | Global | Both | Status bar > AI activity button | 1 | MG-595 non-modal tool window holding the AI activity view |
| `variantRankingPanel` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 Variant ranking panel |
| `variantRankingMetric` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 metric to rank by |
| `variantRankingSense` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 more or less of the metric |
| `variantRankingWeight` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 weight of the metric criterion |
| `variantRankingAdd` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 add the metric criterion |
| `variantRankingCriteria` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 chosen metric criteria |
| `variantRankingClear` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 remove all metric criteria |
| `variantRankingPreferenceWeight` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 weight of the person's recorded choices (0 = not used) |
| `variantRankingDiversity` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 variety: similar candidates move down |
| `variantRankingUnknownLast` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 place candidates with unknown values last |
| `variantRankingRun` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 rank by the chosen criteria; approves nothing |
| `variantRankingResults` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 ranked candidates with explanations |
| `variantRankingFingerprint` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 inputs fingerprint of the ranking |
| `variantRankingStatus` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 status |
| `compareDock` | control | View > Compare candidates (Compare dock contents) | Compose | Both | View menu > Compare candidates | 1 | Follow-up of MG-511: the MG-497..506 comparison panels in one dock; A/B through the single transport |
| `compareTabs` | control | View > Compare candidates (Compare dock tabs) | Compose | Both | View menu > Compare candidates | 1 | Candidates, Differences, Side by side, A/B, Metrics, Notes, Preferences, Revision, Ranking |
| `compareOpenDecisions` | control | View > Compare candidates (Compare dock button) | Compose | Both | View menu > Compare candidates > Candidate decisions... (Alt+D) | 2 | Opens the MG-507..510 Candidate decisions window |
| `compareSideA` | control | View > Compare candidates (Compare dock) | Compose | Both | View menu > Compare candidates > Side A | 2 | MG-1073 side A = base version or another candidate of the task |
| `compareStatus` | control | View > Compare candidates (Compare dock status) | Compose | Both | View menu > Compare candidates | 1 | What was opened for the chosen candidate; nothing is changed |
| `variantRankingLow` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 lower end of a target band (0..1) |
| `variantRankingHigh` | control | View > Compare candidates > Ranking (Compare dock) | Compose | Both | View menu > Compare candidates > Ranking tab | 2 | MG-506 upper end of a target band (0..1) |
| `libraryOpen` | control | Library dock | History | Both | History workspace > Library > Open; File menu > Library | 3 |  |
| `libraryPanel` | control | Library dock content | History | Both | History workspace > Library; File menu > Library | 2 |  |
| `llmTestResult` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `loadKeyFile` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioLoadKeyFile`; consolidate in the Provider studio (flag for MG-302/303); hidden in the Studio 2.0 AI providers dock (MG-399 parity test) |
| `localLlmModel` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `localProfileHost` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `localProfilePort` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `localProfiles` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `loopbackConsentRequired` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | MG-486: ask before contacting model servers on this computer (default off) |
| `mglApply` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | Apply is one undo step and respects locks; MG-464: over hand-edited music (or music without an accepted plan) it compiles only on a second Apply |
| `mglCheck` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglComplete` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglApplyFix` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | MG-1397: applies the suggested fix of the selected problem as one undoable edit |
| `mglPreviewFix` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | MG-2708: shows what the suggested fix of the selected problem would change; changes nothing |
| `mglPlanState` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | MG-328: accepted, detached or draft plan state as text |
| `mglAside` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 2 | MG-4469: a plan text laid aside for this song, text only |
| `mglAsideUse` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | MG-4469: Use that text here |
| `mglSaveDraft` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | MG-328: saves the editor text as a workspace draft, never the accepted plan |
| `mglDiagnostics` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglEditor` | control | MGL plan dock content | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 2 |  |
| `mglFormat` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglPreview` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglPreviewButton` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 | MG-464 labelled Dry run: the generator-free preview of what a compile would change |
| `mglSeed` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglStatus` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mglText` | control | MGL plan dock | Compose | Professional | Compose workspace > Plan > Edit as MGL; View menu > MGL plan | 3 |  |
| `mixerLegend` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-516 export meaning of every control |
| `mixerMasterMeter` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-517 measured master level of the played audio |
| `mixerMeterMode` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-517 what the meters measure (logical playhead label without a device) |
| `mixerMeterReset` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 2 | MG-517 resets latched CLIP indicators |
| `mixerResetPreview` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 2 | MG-516 resets preview-only values |
| `mixerStatus` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-516 status |
| `mixerTable` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-516 strips: mute, solo, state, MIDI volume/pan (exported), trim/preview mute (preview only) |
| `mixerExclusiveSolo` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-1659 Solo only this track, one undo step |
| `mixerExclusiveSoloAction` | control | Track mixer dock, row context menu | Arrange | Both | Arrange workspace > Mixer > row context menu (Menu key, Shift+F10) | 2 | MG-1659 Solo only this track |
| `modelManager` | control | Models dock content | Global | Both | Header provider status > Providers and models; View menu > Providers | 2 |  |
| `networkMode` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `networkModeUnchosen` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | MG-4110: shown while no network mode was chosen; Claude Code still goes online until one is |
| `payloadCancel` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | Default button; nothing is sent |
| `payloadInspector` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | MG-487: exact minimized payload, digest-bound approval |
| `payloadInspectorSummary` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 |  |
| `payloadInspectorText` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | Credentials masked; read-only |
| `payloadSend` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | Sends only the shown payload |
| `payloadShareTitle` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | Re-renders the payload |
| `payloadShareTrackNames` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | Re-renders the payload |
| `pianoKeyboard` | control | Central splitter, bottom, left of the piano roll | Edit | Both | Edit workspace centre beside the roll; Tab to the strip, Up/Down choose a key, Space or Enter plays it | 1 | MG-520 key audition through the active track instrument; stops on release, focus loss, Escape |
| `pianoRoll` | control | Central splitter, bottom | Edit | Both | Edit workspace centre (default); AI-first Review opens it read-only | 1 | Becomes the layered multi-track roll in later features. MG-568 follow-up (KJ-F1/F2): the MG-530 note cursor (Ctrl+arrows), Esc, and Alt+Up/Down track switch in the classic roll |
| `pianoRollArea` | control | Central splitter, bottom | Edit | Both | Edit workspace centre (default) | 0 | MG-520 container of the keyboard strip and the piano roll |
| `planWithLocalLlm` | control | Composition wizard | Compose | Both | Compose workspace > Create song > Plan with local model option | 2 | Disabled with a reason when no approved local endpoint |
| `previewApplyProgram` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `previewMode` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `previewPlay` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `previewProgram` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `previewStop` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `previewTrack` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 |  |
| `soundDeviceCheck` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 | MG-5336: plays a short sound on the output device; only when pressed |
| `soundDeviceReport` | control | Instrument preview dock | Arrange | Both | Arrange workspace > Sound panel; View menu > Instrument preview | 2 | MG-5336 text only: what the check found |
| `providerAllowlist` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `providerCapabilities` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `providerLimitsRefused` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | MG-4692 names a typed limit that was not taken |
| `providerEndpoint` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `providerKind` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `providerMaxRequests` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioMaxRequests`; consolidate in the Provider studio (flag for MG-302/303) |
| `providerMaxTokens` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioMaxTokens`; consolidate in the Provider studio (flag for MG-302/303) |
| `providerModel` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `providerStatus` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioStatus`; consolidate in the Provider studio (flag for MG-302/303) |
| `providerStreaming` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `providerStudio` | control | Provider studio dock content | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 2 |  |
| `providerStudioInspectPayload` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-487: off by default |
| `studioCacheWritePrice` | control | Provider studio dock: cost, cache-write price | Global | Both | Header provider status > Provider studio | 3 | MG-1330: price per million tokens written to the provider cache |
| `studioCacheReadPrice` | control | Provider studio dock: cost, cache-read price | Global | Both | Header provider status > Provider studio | 3 | MG-1330: price per million tokens read from the provider cache |
| `studioSendReport` | control | Provider studio dock: outbound content, what was replaced, cut and sent | Global | Both | Header provider status > Provider studio | 3 | For each route; shown before a send |
| `studioBatchOptIn` | control | Provider studio dock: Offer the batch route | Global | Both | Header provider status > Provider studio | 3 | Off by default; the batch route is never used without it |
| `studioBatchOffer` | control | Provider studio dock: Show the batch offer | Global | Both | Header provider status > Provider studio | 3 | Shows the offer only; nothing is sent |
| `studioBatchSend` | control | Provider studio dock: Accept and send this batch | Global | Both | Header provider status > Provider studio | 3 | MG-3801: sends the accepted batch once; off until the offer is shown and allowed |
| `studioBatchCollect` | control | Provider studio dock: Get the batch results | Global | Both | Header provider status > Provider studio | 3 | MG-3801: asks once for the results of the open batch |
| `studioBatchStop` | control | Provider studio dock: Stop the batch (Alt+W) | Global | Both | Header provider status > Provider studio | 3 | MG-3847: asks once to cancel the open batch; nothing is sent again; off without an open batch |
| `studioBatchNote` | control | Provider studio dock: batch route note | Global | Both | Header provider status > Provider studio | 3 | Text only |
| `studioBatchPrivate` | control | Provider studio dock: batch route | Global | Both | Header provider status > Provider studio | 3 | MG-4341 text only: this batch holds no part of a song |
| `providerCachePrompts` | control | Provider panel: prompt caching | Global | Both | View menu > Provider | 3 | MG-1330: the provider may reuse a repeated prompt start |
| `studioClaudeKeys` | control | Provider studio dock: Claude keys... button | Global | Both | Header provider status > Provider studio > Claude keys... | 2 | Opens the Claude keys panel; sends nothing (MG-872) |
| `keysPanel` | control | Claude keys panel | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: labels, caps and spend only; key text never shown |
| `keysTable` | control | Claude keys panel: key list | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: label, active (by text), spent, remaining, cap, state |
| `keysCombined` | control | Claude keys panel: combined cap and spend | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872 |
| `keysLabel` | control | Claude keys panel: label of the key to add | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: never the key itself |
| `keysCap` | control | Claude keys panel: per-key cap in USD | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: 0.000001..200 USD |
| `keysRefresh` | control | Claude keys panel: Refresh | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: F5 |
| `keysAdd` | control | Claude keys panel: Add from clipboard | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: Ctrl+Shift+V; the clipboard text is wiped after storing |
| `keysRemove` | control | Claude keys panel: Remove | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: Delete; asks first (MG-4864); spend history kept |
| `keysRemoveBox` | control | Claude keys panel: question before a key is removed | Global | Both | Header provider status > Provider studio > Claude keys... > Remove | 3 | MG-4864: Remove the key / Keep the key; Keep is the default and Escape |
| `keysSetCap` | control | Claude keys panel: Set cap | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: Ctrl+Shift+C |
| `keysRolloverLog` | control | Claude keys panel: rollover log | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: time, from, to, reason, spent; announced rollovers only |
| `keysStatus` | control | Claude keys panel: status line | Global | Both | Header provider status > Provider studio > Claude keys... | 3 | MG-872: never echoes key text |
| `agentFiltersPanel` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 Role task filters panel (read only) |
| `agentFiltersRole` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 filter by role with counts (Space toggles) |
| `agentFiltersSection` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 filter by section with counts |
| `agentFiltersTrack` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 filter by track with counts |
| `agentFiltersStatus` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 filter by status with counts |
| `agentFiltersProvider` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 filter by provider with counts (unconfigured profiles named) |
| `agentFiltersSummary` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 Showing V of M tasks |
| `agentFiltersResults` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 visible agent tasks as text rows |
| `agentFiltersNotes` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 sessions that could not be read |
| `agentFiltersClear` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 clear every filter (Alt+L) |
| `agentFiltersRefresh` | control | Studio 2.0 shell, Roles dock (agent filters panel, MG-477) | Compose | Both | View > Roles > Filters | 2 | MG-477 read the tasks again keeping filters (Alt+U) |
| `queueControlsPanel` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 Task queue controls panel |
| `queueControlsList` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 session tasks in queue order as text rows |
| `queueControlsReason` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 optional reason for skip or retry |
| `queueControlsAcknowledge` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 acknowledge a possible second charge before retrying an uncertain task |
| `queueControlsEarlier` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 move the selected pending task earlier (Ctrl+Up; person only) |
| `queueControlsLater` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 move the selected pending task later (Ctrl+Down) |
| `queueControlsRetry` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 retry failed, interrupted or acknowledged uncertain task (Alt+Y) |
| `queueControlsSkip` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 skip a task nothing unfinished depends on (Alt+K) |
| `queueControlsRefresh` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 read the queue again (Alt+U) |
| `queueControlsPreview` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 what each control would do and why it is unavailable |
| `queueControlsStatus` | control | Studio 2.0 shell, Roles dock (task queue controls panel, MG-478) | Compose | Both | View > Roles > Queue | 2 | MG-478 status |
| `roleConfigPanel` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 Role settings for this song |
| `roleConfigRole` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 role to configure (native-only roles marked) |
| `roleConfigProvider` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 provider profile with kind, origin, model and consent need in words |
| `roleConfigModel` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 model of the chosen profile |
| `roleConfigRequests` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 provider requests per task |
| `roleConfigTokens` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 output tokens per request (0 = role default) |
| `roleConfigInputLimit` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | Input limit of the role as a multiple of its first request (0 = no limit) |
| `roleConfigInputLimitNote` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | What the input limit does |
| `roleConfigTools` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 offer the role's curated tools (propose only); MG-611 on by default for a tool-capable profile |
| `roleConfigToolsNote` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-611) | Compose | Both | View > Roles > Role settings | 2 | MG-611 cost note under the tools switch (more requests, about 2x the cost) |
| `roleConfigReason` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 reason for the change |
| `roleConfigSession` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 session for applying |
| `roleConfigBudgetLabel` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 session budget charged by applied tasks |
| `roleConfigPreview` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 what changes and what stays |
| `roleConfigSave` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 save for this song (Alt+S; consent asked when needed) |
| `roleConfigApply` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 apply to unfinished tasks through the provider handoff (Alt+A) |
| `roleConfigStatus` | control | Studio 2.0 shell, Roles dock (role settings panel, MG-479) | Compose | Both | View > Roles > Role settings | 2 | MG-479 status |
| `reviewerDashboardPanel` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 Reviewer dashboard (read only) |
| `reviewerDashboardBranch` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 song version (branch) to review |
| `reviewerDashboardBasis` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 measurement basis sentence (always shown) |
| `reviewerDashboardCounts` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 counts, each the size of the list below |
| `reviewerDashboardCoverage` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 review coverage per section in words |
| `reviewerDashboardFindings` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 unresolved measured findings and findings no longer flagged |
| `reviewerDashboardNotMeasured` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 metrics that could not be measured |
| `reviewerDashboardRefresh` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 measure again (Alt+U) |
| `reviewerDashboardStatus` | control | Studio 2.0 shell, Roles dock (reviewer dashboard panel, MG-480) | Analyze | Both | View > Roles > Review coverage | 2 | MG-480 status |
| `providerTimeout` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `qualityDashboard` | control | Quality dock content | Analyze | Both | Analyze workspace (default) | 1 |  |
| `qualityPlaying` | control | Quality dock content | Analyze | Both | Analyze workspace (default) | 1 | MG-3056 how long each part sounds, rests or plays shortened notes |
| `removeApiKey` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `removeLocalProfile` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `removeProvider` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `saveAccountToCredentialManager` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `saveAccountToKeyFile` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `saveApiKey` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `sessionApprove` | control | Composer session dock | Compose | Both | Compose workspace > Session panel > Review | 2 | Approval required for every change in guided mode |
| `sessionBudget` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 | Actual usage; unknown costs labelled unknown |
| `sessionCancel` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionDuration` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionFindings` | control | Composer session dock | Compose | Both | Compose workspace > Session panel > Review | 2 | Approval required for every change in guided mode |
| `sessionGenre` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionLog` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionStartOfferedPlan` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 | MG-4045 starts a session over the plan of the open song after a lock refused the brief |
| `sessionMaxSteps` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionPlan` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionProposals` | control | Composer session dock | Compose | Both | Compose workspace > Session panel > Review | 2 | Approval required for every change in guided mode |
| `sessionProviderCalls` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionReject` | control | Composer session dock | Compose | Both | Compose workspace > Session panel > Review | 2 | Approval required for every change in guided mode |
| `sessionResumeRun` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 | MG-611 follow-up: the person resumes an interrupted AI run from its saved records; answered turns are not sent again; lost answers are decided first |
| `sessionSeed` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionStartBrief` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionStartPlan` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionStatus` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 |  |
| `sessionUseProvider` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 | Off by default; consent dialog before any request |
| `sessionGoesTo` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 | MG-4844 the AI that the roles ask |
| `sessionUseTools` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 2 | MG-611 on by default; roles of a tool-capable provider use their musical tools; cost note in the label |
| `soundFontApprove` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `soundFontApprover` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `soundFontBrowse` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `soundFontLicense` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `soundFontPath` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | Optional FluidSynth/SoundFont with recorded approval |
| `soundFontRights` | control | Instrument preview dock, audio backend group | Global | Professional | Settings > Audio (View menu > Instrument preview > Audio backend) | 3 | MG-514: rights as recorded by the musician |
| `stopUsingKeyFile` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 |  |
| `studioAccounts` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioAllowUnpriced` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | RP-179 C12-R1: off by default; the recorded approval to send to a billable model without a price |
| `studioApplyPrices` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioCheck` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Explicit user action; the only control here that may contact a provider |
| `studioConsent` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioCost` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Estimate labelled as estimate; unknown usage labelled unknown |
| `studioCredentials` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioCurrency` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioDeleteTranscripts` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioDeleteKeptTranscripts` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4173 deletes the older transcripts kept because you said no; shown only when there are some |
| `studioTranscriptExpiryTimer` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4173 not a visible control: the hourly expiry of old transcripts (local files only) |
| `studioInputPrice` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioKeyFilePath` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioLastCheck` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioLoadKeyFile` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioMaxCost` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioMaxRequests` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioMaxTokens` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioMode` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioNewCount` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4650: the counts of this song and this window start again at 0; what was spent stays spent |
| `studioNewCountSays` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4650: what the button does, or why it can't, in words |
| `studioOutputPrice` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioPriceModel` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioRetention` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioRetentionNote` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioWaitAsAsked` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-1369: wait as long as the provider asks |
| `studioRevoke` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioRevokeAll` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioRevoked` | control | Provider studio dock: what the last withdrawal of a consent did | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Text only |
| `studioShareTitle` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioShareTracks` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `studioStatus` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioSwitchAccount` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | Primary location for this setting |
| `studioTranscriptNote` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 |  |
| `switchAccount` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Duplicate today: alias of `studioSwitchAccount`; consolidate in the Provider studio (flag for MG-302/303); hidden in the Studio 2.0 AI providers dock (MG-399 parity test) |
| `testLlmConnection` | control | Models dock | Global | Both | Header provider status > Providers and models; View menu > Providers | 3 | Only explicit user action contacts the local endpoint |
| `timeline` | control | Central splitter, top | Arrange | Professional | Arrange workspace centre (default); level switch to Professional (Ctrl+Shift+L) | 1 | Arrangement timeline above the piano roll |
| `trackMixer` | control | Track mixer dock | Arrange | Both | Arrange workspace > Mixer; View menu > Track mixer | 1 | MG-516 panel root |
| `trackMixerDock` | dock | Track mixer dock (bottom) | Arrange | Both | View menu > Track mixer; Arrange workspace > Mixer | 1 | MG-516 |
| `trackPanel` | control | Tracks dock content | Edit | Both | Edit workspace left region | 1 |  |
| `transcriptApplyButton` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 |  |
| `transcriptCloseButtons` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 |  |
| `transcriptControlsDialog` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | MG-492: keep setting, retention, metadata list and deletion; never shows transcript text |
| `transcriptDeleteAllButton` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | Asks first |
| `transcriptDeleteButton` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | Asks first; keeps music, history, candidates and audit |
| `transcriptInfoLabel` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | Encryption, portability, export exclusion and residual copies |
| `transcriptKeepCheck` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | Off by default |
| `transcriptPurgeButton` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | Asks first; deletes expired transcripts |
| `transcriptRetentionSpin` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | 1..365 days; 30 suggested |
| `transcriptStatusLabel` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 |  |
| `transcriptTable` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | Metadata only |
| `variationBrowser` | control | Variations dock content | Compose | Both | Compose workspace > Alternatives panel | 1 |  |
| `variationStatus` | control | Variations dock content | Compose | Both | Compose workspace > Alternatives panel; shown after Use selected | 1 | MG-3576 why a variant was not used (song edited since the variations were made) |
| `wbApprove` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 | Compare is read-only until approval; approval is one undo step |
| `wbAuditionCandidate` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 |  |
| `wbAuditionCurrent` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 |  |
| `wbCompare` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 |  |
| `wbCompareView` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 | Compare is read-only until approval; approval is one undo step |
| `wbDiagnostics` | control | Composer workbench, Plan tab | Compose | Professional | Compose workspace > Workbench > Plan > Load MGL; View menu > Composer workbench | 3 |  |
| `wbGenerate` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 |  |
| `wbLoadPlan` | control | Composer workbench, Plan tab | Compose | Professional | Compose workspace > Workbench > Plan > Load MGL; View menu > Composer workbench | 3 |  |
| `wbOps` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbPlanInput` | control | Composer workbench, Plan tab | Compose | Professional | Compose workspace > Workbench > Plan > Load MGL; View menu > Composer workbench | 3 |  |
| `wbPlanOutline` | control | Composer workbench, Plan tab | Compose | Both | Compose workspace > Workbench > Plan | 2 | Shows the stored plan, not unsaved editor text |
| `wbPlanView` | control | Composer workbench, Plan tab | Compose | Both | Compose workspace > Workbench > Plan | 2 | Shows the stored plan, not unsaved editor text |
| `wbRenamedParts` | control | Composer workbench, Plan tab | Compose | Both | Compose workspace > Workbench > Plan | 2 | MG-5374: names the parts that were renamed |
| `wbProposals` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals | 2 |  |
| `wbReject` | control | Composer workbench, Proposals tab | Compose | Both | Compose workspace > Workbench > Proposals (Tab from Approve) | 2 | MG-568 follow-up (KJ-F3/F4): reject the selected proposal; song unchanged; a stored candidate gets an MG-509 rejection (music kept, withdrawable in Candidate decisions) |
| `wbRemoveOp` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbRevise` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseBar` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseChords` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseMute` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseOp` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseProgram` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseSeed` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseTranspose` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbReviseVelocity` | control | Composer workbench, Proposals tab, revise group | Compose | Professional | Compose workspace > Workbench > Proposals > Revise; View menu > Composer workbench | 3 |  |
| `wbRoles` | control | Composer workbench, Tools/Roles tabs | Analyze | Professional | Analyze workspace > Tools and roles; View menu > Composer workbench | 3 | Read-only reference of musical tools and 20 role profiles |
| `wbSeed` | control | Composer workbench, Plan tab | Compose | Professional | Compose workspace > Workbench > Plan > Load MGL; View menu > Composer workbench | 3 |  |
| `wbStatus` | control | Composer workbench | Compose | Both | Compose workspace > Workbench | 1 |  |
| `wbTabs` | control | Composer workbench | Compose | Both | Compose workspace > Workbench | 1 |  |
| `wbToolFilter` | control | Composer workbench, Tools/Roles tabs | Analyze | Professional | Analyze workspace > Tools and roles; View menu > Composer workbench | 3 | Read-only reference of musical tools and 20 role profiles |
| `wbTools` | control | Composer workbench, Tools/Roles tabs | Analyze | Professional | Analyze workspace > Tools and roles; View menu > Composer workbench | 3 | Read-only reference of musical tools and 20 role profiles |
| `keyboardShortcutsDialog` | control | Keyboard shortcuts dialog (Tools menu) | Global | Both | Tools menu > Keyboard shortcuts | 2 | MG-527 dialog |
| `keymapTable` | control | Keyboard shortcuts dialog | Global | Both | Tools menu > Keyboard shortcuts | 2 | Command, scope, key and keyboard path per binding |
| `keymapEditor` | control | Keyboard shortcuts dialog | Global | Both | Tools menu > Keyboard shortcuts | 3 |  |
| `keymapAssign` | control | Keyboard shortcuts dialog | Global | Both | Tools menu > Keyboard shortcuts | 3 | Refuses reserved and conflicting keys |
| `keymapClear` | control | Keyboard shortcuts dialog | Global | Both | Tools menu > Keyboard shortcuts | 3 |  |
| `keymapReset` | control | Keyboard shortcuts dialog | Global | Both | Tools menu > Keyboard shortcuts | 3 |  |
| `keymapStatus` | control | Keyboard shortcuts dialog | Global | Both | Tools menu > Keyboard shortcuts | 2 | Text reason for every refusal |
| `actionWorkspaceCompose` | action | View > Workspaces > Create (Studio 2.0 shell) | Global | Both | Create page tab, Ctrl+1 or View menu > Workspaces | 1 | MG-393; MG-596 Create page; switching changes only what is shown |
| `actionWorkspaceEdit` | action | View > Workspaces > Edit (Studio 2.0 shell) | Global | Both | Edit tab, Ctrl+2 or View menu > Workspaces | 1 | MG-393 |
| `actionWorkspaceArrange` | action | View > Workspaces > Arrange (Studio 2.0 shell) | Global | Both | Arrange tab, Ctrl+3 or View menu > Workspaces | 1 | MG-393 |
| `actionWorkspaceAnalyze` | action | View > Workspaces > Review (Studio 2.0 shell) | Global | Both | Review page tab, Ctrl+4 or View menu > Workspaces | 1 | MG-393; MG-596 Review page (MG-600 hub; Approvals from History) |
| `actionWorkspaceHistory` | action | View > Workspaces > Review > History (Studio 2.0 shell) | Global | Both | Ctrl+5, or Review page tab then History section | 1 | MG-393; MG-596 Review > History |
| `studioShell` | control | Studio 2.0 shell central area (header above the workspace pages) | Global | Both | Always visible in the Studio 2.0 shell | 0 | MG-393 container |
| `shellHeader` | control | Studio 2.0 shell header | Global | Both | Always visible in the Studio 2.0 shell; F6 reaches it | 0 | MG-393 workspace tabs (MG-396 adds the transport) |
| `workspaceTabs` | control | Studio 2.0 shell header | Global | Both | Always visible; Tab to the bar, Left/Right switch | 0 | MG-393; MG-596 pages Create, Edit, Arrange, Review |
| `workspacePages` | control | Studio 2.0 shell central area | Global | Both | Always visible; shows the current workspace | 0 | MG-393 |
| `composePage` | control | Studio 2.0 shell, Create page beside the Compose with AI card | Compose | Both | Create tab or Ctrl+1 | 1 | MG-393 page; MG-394 Simple mode content; MG-596 the offline path |
| `editPage` | control | Studio 2.0 shell, Edit workspace | Edit | Both | Edit tab or Ctrl+2 | 1 | MG-393 |
| `editViews` | control | Studio 2.0 shell, Edit workspace | Edit | Both | Edit tab; Layered roll and Single-track roll tabs | 1 | MG-393 keeps the classic single-track roll and timeline |
| `editViewsTabBar` | control | Studio 2.0 shell, Edit workspace | Edit | Both | Edit tab; the row of the Layered roll and Single-track roll tabs | 1 | MAC-R8-025: the tab row of `editViews`, at least as tall as the resize bar beside it |
| `layeredRollArea` | control | Studio 2.0 shell, Edit workspace > Layered roll | Edit | Both | Edit tab (default editor) | 1 | MG-393 hosts `layeredPianoRoll` with `pianoKeyboard` |
| `rollResizeBar` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab, beside the editor tabs | 1 | MG-2495 resize the selected notes with clicks; hidden for the single-track roll |
| `rollStartEarlier` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > select a note > Start, left arrow; also Alt+Ctrl+Left | 1 | MG-2495 start one grid step earlier |
| `rollStartLater` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > select a note > Start, right arrow; also Alt+Ctrl+Right | 1 | MG-2495 start one grid step later |
| `rollEndEarlier` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > select a note > End, left arrow; also Alt+Shift+Left | 1 | MG-2495 end one grid step earlier |
| `rollEndLater` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > select a note > End, right arrow; also Alt+Shift+Right | 1 | MG-2495 end one grid step later |
| `rollIsolate` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > Isolate, Space opens the menu; also I, Shift+I and Esc in the roll | 1 | MG-1562 show only the tracks or the bars of the selected notes, then everything again |
| `rollIsolateTracks` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > Isolate menu | Edit | Both | Edit tab > Isolate > Only the tracks of the selected notes; also I in the roll | 2 | MG-1562 show only the tracks of the selected notes, on or off |
| `rollIsolateBars` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > Isolate menu | Edit | Both | Edit tab > Isolate > Only the bars of the selected notes; also Shift+I in the roll | 2 | MG-1562 show only the bars of the selected notes, on or off |
| `rollIsolateEnd` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > Isolate menu | Edit | Both | Edit tab > Isolate > Show everything again; also Esc in the roll | 2 | MG-1562 end the isolation and restore the view exactly |
| `rollSnap` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > Snap; hold Alt for the opposite during one drag | 1 | MG-1503..1575 piano roll tools (a1ca5dac3): drawing, moving and resizing keep to the grid |
| `rollWiden` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > All tracks (hold, or click for one edit) | 1 | MG-1503..1575 piano roll tools (a1ca5dac3): edit the notes of all visible tracks; locked tracks stay out |
| `rollMore` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row | Edit | Both | Edit tab > More | 1 | MG-1503..1575 piano roll tools (a1ca5dac3): menu of further piano roll tools |
| `rollFoldDrums` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Only used drum rows | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): fold the drum lane to the rows in use |
| `rollAddDrumRow` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Add a drum row | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): add a row to the folded drum lane |
| `rollSetVelocity` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > select notes > More > Set velocity | 3 | MG-1503..1575 piano roll tools (a1ca5dac3): set one velocity for the selected notes |
| `rollQuantize` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > select notes > More > Move notes to the grid > Straight or a swing amount | 3 | MG-1503..1575 piano roll tools (a1ca5dac3): quantize preview of the selected notes, straight or swung |
| `rollRangeLonger` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Time range one step longer; also Ctrl+Alt+Shift+Right | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): grow the selected time range by one step |
| `rollRangeShorter` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Time range one step shorter; also Ctrl+Alt+Shift+Left | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): shrink the selected time range by one step |
| `rollZoomBack` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Back one zoom step; also U in the roll | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): undo the last zoom step |
| `rollEarlierSelection` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Earlier selection; also Shift+U in the roll | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): return to the previous selection |
| `rollHearMoves` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Hear notes while dragging them | 2 | MG-1503..1575 piano roll tools (a1ca5dac3): play dragged notes with the track sound, on or off |
| `arrangePage` | control | Studio 2.0 shell, Arrange workspace | Arrange | Both | Arrange tab or Ctrl+3 | 1 | MG-393 hosts `arrangementTimelineView` |
| `analyzePage` | control | Review page, Analysis section, Summary view (MG-600 hub) | Analyze | Both | Review tab, then Alt+5 | 2 | MG-393; MG-596 x MG-600 Review hub view |
| `analyzeSummary` | control | Studio 2.0 shell, Analyze workspace | Analyze | Both | Analyze tab | 1 | Song summary at the current revision |
| `analyzeShowQuality` | control | Studio 2.0 shell, Analyze workspace | Analyze | Both | Analyze tab > Show quality | 2 | Opens the Quality panel |
| `analyzeShowEvaluation` | control | Studio 2.0 shell, Analyze workspace | Analyze | Both | Analyze tab > Show evaluation | 2 | Opens the Evaluation panel |
| `historyPage` | control | Review page, History section | History | Both | Ctrl+5, or Review tab then History | 1 | MG-393; MG-596 Review section |
| `historyRevision` | control | Studio 2.0 shell, History workspace | History | Both | History tab | 1 | Current revision and where it is saved |
| `historyUndo` | control | Studio 2.0 shell, History workspace | History | Both | History tab > Undo; also Ctrl+Z | 2 | Same command as Edit > Undo (dispatcher) |
| `historyRedo` | control | Studio 2.0 shell, History workspace | History | Both | History tab > Redo; also Ctrl+Y | 2 | Same command as Edit > Redo (dispatcher) |
| `historyList` | control | Studio 2.0 shell, History workspace | History | Both | History tab | 1 | Revisions shown this session; revision graph in later features |
| `velocityLane` | control | Studio 2.0 shell, Edit workspace under the layered roll, Professional level (velocity lane, MG-423) | Edit | Professional | Edit workspace bottom lanes in the professional level (MG-395); View menu > Workspaces > Edit, level switch | 2 | Velocity bars of the roll's notes; one undo step per gesture |
| `expressionLane` | control | Studio 2.0 shell, Edit workspace under the layered roll, Professional level (controller/expression lane, MG-424) | Edit | Professional | Edit workspace bottom lanes in the professional level (MG-395); View menu > Workspaces > Edit, level switch | 2 | Sustain, CC, pitch bend, pressure, articulation lanes |
| `simpleKeyboardGuide` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab | 0 | MG-539 keyboard guide from the live key map (Ctrl+Enter, Save key, F1) |
| `simpleState` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab | 0 | MG-394 state of the first-song flow in words |
| `simplePrompt` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab; the description field (focused on a first run; Ctrl+Enter creates) | 1 | MG-394 description in the musician's words; MG-539 keyboard start |
| `simpleStyle` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Style | 1 | Optional; From the description by default |
| `simpleTempo` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Tempo | 1 | Optional; 40-200 BPM |
| `simpleLength` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Length | 1 | Optional; 60-1,200 seconds |
| `simpleKey` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Key | 1 | Optional; major or minor keys |
| `simpleCreate` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Create song | 1 | MG-394 primary action 1; offline engine, one job |
| `simpleCancel` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab while a song is being created | 1 | Cancels the job; the song is unchanged |
| `simpleNext` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab; labelled Listen, Open in Edit or Try again | 1 | MG-394 named next action |
| `simpleAltNext` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab; labelled Open in Edit or Try listening again | 1 | MG-539 alternative next action; listening is never required |
| `simpleSave` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Save song; also Ctrl+S | 1 | MG-539 runs File > Save (attached: stores pending edits and names the version) |
| `simpleProgress` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab | 0 | Actual job state; no percentage or estimate |
| `simpleSaveState` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab | 0 | Saved version, read-only or not saved to a file |
| `simpleExportMidi` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab; Alt+X (page key compose.export) or Tab, Space | 1 | MG-1074 Export MIDI through the production MIDI writer once a song exists |
| `simpleBrief` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Brief | 1 | MG-3603 the description as an editable brief in the AI verbs panel; nothing sent |
| `simpleWrite` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > Write from brief | 1 | MG-3603 Write from the brief (preview first; offline announced when no AI) |
| `simpleExportState` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab | 0 | MG-1074 export result in words: exported file name, cancelled, or not exported with the reason |
| `simpleAdherenceCard` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab | 0 | MG-3780 items of the description the song does not meet, as `midigenesis adherence --prompt` prints them; hidden for an empty description or song |
| `developIdeaPanel` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-1075 import an idea, lock the hook, add bass and drums as a proposal, accept or reject, undo |
| `developImport` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Import MIDI idea | 1 | MG-1075 runs File > Import MIDI |
| `developEstimate` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Estimate sections and chords | 1 | MG-1602: off at the start; with the next import, guesses sections and chords the file does not name |
| `developTracks` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea; list named Tracks of the idea | 1 | MG-1075 tracks with lock state; the selected track is the hook |
| `developLockHook` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Lock hook | 1 | MG-1075 locks the selected track with the existing track lock |
| `developAccompany` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Add bass and drums | 1 | MG-1075 makes a proposal over the hook's bars; the song is unchanged until Accept |
| `developScope` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea | 0 | MG-1075 scope in words: bars, tracks changed, locked tracks kept |
| `developAccept` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Accept | 1 | MG-1075 accepts after the base check; an out-of-date proposal is refused |
| `developReject` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Reject | 1 | MG-1075 discards the proposal; the song is unchanged |
| `developUndo` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Undo; also Ctrl+Z | 1 | MG-1075 runs Edit > Undo while the accepted change is current |
| `developRepropose` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Make a new proposal | 1 | MG-1075 new proposal on the current version after an out-of-date refusal |
| `developReapply` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea > Prepare it on the current song | 1 | MG-1633 the same notes as a new proposal on the current version, offered when nothing they were made around changed; nothing is changed until Accept |
| `developScroll` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 0 | MG-1076 scroll area of the Develop an idea panel, at least one button row high, so a focused control is scrolled fully into view |
| `focusRecovery` | control | Studio 2.0 shell (window-wide focus guard) | Global | Both | Automatic when the focused control is hidden, disabled, its dialog closes, the workspace changes or its area folds | 0 | MG-1076 moves focus to the nearest default button, the next Tab control or the centre editor; never a hidden or disabled control |
| `developStatus` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea | 0 | MG-1075 result or refusal in words |
| `simpleMoreOptions` | control | Studio 2.0 shell, Compose workspace (Simple mode) | Compose | AI-first | Compose tab > More options; also Ctrl+G | 1 | Opens Generate > Compose (model planning with consent) |
| `actionToggleLevel` | action | View > Professional level (Studio 2.0 shell) | Global | Both | Header Professional button, Ctrl+Shift+L or View menu | 1 | MG-395; changes panels only, never the song |
| `actionResetLayout` | action | View > Reset layout (Studio 2.0 shell) | Global | Both | View menu > Reset layout | 2 | Default panels for the current workspace and level |
| `actionViewBack` | action | View > Go > Previous view (Studio 2.0 shell) | Edit | Both | Alt+Left or View menu > Go | 1 | MG-2211 earlier piano-roll view: same track, bars and zoom; never the song |
| `actionViewForward` | action | View > Go > Next view (Studio 2.0 shell) | Edit | Both | Alt+Right or View menu > Go | 1 | MG-2211 later piano-roll view after going back |
| `menuViewGo` | control | View > Go (Studio 2.0 shell) | Edit | Both | View menu | 1 | MG-2211 submenu of the two view history commands |
| `actionFoldLeft` | action | View > Panel areas > Fold left panels (Studio 2.0 shell) | Global | Both | Ctrl+F7 or View menu > Panel areas | 1 | MG-402; again brings back the same panels |
| `actionFoldRight` | action | View > Panel areas > Fold right panels (Studio 2.0 shell) | Global | Both | Ctrl+F8 or View menu > Panel areas | 1 | MG-402 |
| `actionFoldBottom` | action | View > Panel areas > Fold bottom panels (Studio 2.0 shell) | Global | Both | Ctrl+F9 or View menu > Panel areas | 1 | MG-402 |
| `actionFocusEditor` | action | View > Panel areas > Focus on editor (Studio 2.0 shell) | Global | Both | Ctrl+F11 or View menu > Panel areas | 1 | MG-402; folds all three areas, again restores them |
| `menuPanelAreas` | control | View > Panel areas (Studio 2.0 shell) | Global | Both | View menu | 1 | MG-402 submenu of the fold commands |
| `editSplitter` | control | Studio 2.0 shell, Edit workspace > Layered roll | Edit | Both | Edit tab; drag the dividers | 1 | MG-402 strip, roll and lanes; roll never collapses; sizes per level |
| `headerSaveIcon` | control | Studio 2.0 shell header, beside the save state | Global | Both | Always visible in the Studio 2.0 shell | 0 | MG-403 icon of the save state; the word stays beside it |
| `actionOpenEditorWindow` | action | View > Undocked views > Editor window (Studio 2.0 shell) | Edit | Both | View menu > Undocked views; command palette | 2 | MG-405 another view of the song in its own window (second monitor); at most two |
| `actionOpenAnalysisWindow` | action | View > Undocked views > Analysis window (Studio 2.0 shell) | Analyze | Both | View menu > Undocked views; command palette | 2 | MG-405 at most two |
| `menuUndockedViews` | control | View > Undocked views (Studio 2.0 shell) | Global | Both | View menu | 1 | MG-405 submenu |
| `auxEditorWindow` | control | Separate window (Studio 2.0 shell) | Edit | Both | View menu > Undocked views > Editor window | 2 | MG-405 layered roll and keyboard editing the one song; closing stops nothing |
| `auxAnalysisWindow` | control | Separate window (Studio 2.0 shell) | Analyze | Both | View menu > Undocked views > Analysis window | 2 | MG-405 summary of the current revision |
| `auxAnalysisSummary` | control | Analysis window (Studio 2.0 shell) | Analyze | Both | View menu > Undocked views > Analysis window | 2 | MG-405 follows every published revision |
| `transportRow` | control | Studio 2.0 shell header, under the workspace tabs | Global | Both | Always visible in the Studio 2.0 shell | 0 | MG-402 row of the global transport (`globalTransport`) |
| `rollRow` | control | Studio 2.0 shell, Edit workspace > Layered roll | Edit | Both | Edit tab | 1 | MG-402 hosts `pianoKeyboard` and `layeredPianoRoll` in the splitter |
| `actionShowTrackManager` | action | View > Panels > Track manager (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-395 |
| `actionShowSectionEdit` | action | View > Panels > Section inspector (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-395 |
| `actionShowHarmonyLane` | action | View > Panels > Harmony lane (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-395 |
| `actionShowMotifLane` | action | View > Panels > Motif lane (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-395 |
| `actionShowEnergyCurve` | action | View > Panels > Energy curve (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-395 |
| `dockTrackManager` | dock | Studio 2.0 shell, left (Edit and Arrange, Professional level) | Arrange | Professional | View menu > Panels > Track manager; level switch | 2 | MG-395 hosts `trackManagerPanel` |
| `dockSectionEdit` | dock | Studio 2.0 shell, right (Edit and Arrange, Professional level) | Arrange | Professional | View menu > Panels > Section inspector; level switch | 2 | MG-395 hosts `sectionEditPanel` |
| `dockHarmonyLane` | dock | Studio 2.0 shell, bottom (Arrange, Professional level) | Arrange | Professional | View menu > Panels > Harmony lane; level switch | 2 | MG-395 hosts `harmonyLanePanel` |
| `dockMotifLane` | dock | Studio 2.0 shell, bottom (Arrange, Professional level) | Arrange | Professional | View menu > Panels > Motif lane; level switch | 2 | MG-395 hosts `motifLanePanel` |
| `dockEnergyCurve` | dock | Studio 2.0 shell, bottom (Arrange, Professional level) | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-395 hosts `energyCurvePanel` |
| `energyCurveAudioSplit` | control | Energy curve dock, splitter between the MIDI curve and the audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 MIDI proxies left, audio level beside them |
| `audioLevelView` | control | Energy curve dock, beside the Energy curve panel | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 audio level of this render, not listener energy |
| `audioLevelCaption` | control | Energy curve dock, audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 caption |
| `audioLevelMeasure` | control | Energy curve dock, audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 the only command that renders (FluidSynth, approved SoundFont) |
| `audioLevelSettings` | control | Energy curve dock, audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 SoundFont name, hash and render settings |
| `audioLevelStatus` | control | Energy curve dock, audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 status, out-of-date marker and refusals |
| `audioLevelCurve` | control | Energy curve dock, audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 dBFS per bar |
| `audioLevelList` | control | Energy curve dock, audio level view | Arrange | Professional | View menu > Panels > Energy curve; level switch | 2 | MG-1658 bar and level as text |
| `energyCandidateBox` | control | Energy candidate window (tool window, opened by the Energy curve panel) | Arrange | Professional | View menu > Panels > Energy curve > Request generation for a section above its measured energy; level switch | 3 | MG-1679 offline candidate toward the energy target |
| `energyCandidateSummary` | control | Energy candidate window | Arrange | Professional | View menu > Panels > Energy curve > Request generation for a section above its measured energy; level switch | 3 | MG-1679 section, energy now, in the candidate and the target |
| `energyCandidateStatus` | control | Energy candidate window | Arrange | Professional | View menu > Panels > Energy curve > Request generation for a section above its measured energy; level switch | 3 | MG-1679 refusals and stale-candidate text |
| `energyCandidateAccept` | control | Energy candidate window | Arrange | Professional | View menu > Panels > Energy curve > Request generation for a section above its measured energy; level switch | 3 | MG-1679 apply as one undo step |
| `energyCandidateDiscard` | control | Energy candidate window | Arrange | Professional | View menu > Panels > Energy curve > Request generation for a section above its measured energy; level switch | 3 | MG-1679 nothing changes |
| `levelToggle` | control | Studio 2.0 shell header | Global | Both | Always visible in the header; Ctrl+Shift+L | 1 | MG-395 Professional level button |
| `editTimeline` | control | Studio 2.0 shell, Edit workspace above the layered roll (Professional level) | Edit | Professional | Edit tab at the Professional level; level switch | 2 | Second read-only `arrangementTimelineView` sharing selection and playhead |
| `actionTransportLoop` | action | Transport > Loop (Studio 2.0 shell) | Global | Both | Header Loop button, Ctrl+L or Transport menu | 1 | MG-396 selected bars or whole song; again turns it off |
| `globalTransport` | control | Studio 2.0 shell header | Global | Both | Always visible in every workspace | 0 | MG-396 one transport bar for all workspaces |
| `transportToStart` | control | Studio 2.0 shell header transport | Global | Both | Header; Tab to the button | 1 | Same command as Transport > Return to start |
| `transportPlay` | control | Studio 2.0 shell header transport | Global | Both | Header; Space | 1 | Same command as Transport > Play/Pause |
| `transportStop` | control | Studio 2.0 shell header transport | Global | Both | Header; period | 1 | Same command as Transport > Stop |
| `transportLoop` | control | Studio 2.0 shell header transport | Global | Both | Header; Ctrl+L | 1 | Same command as Transport > Loop |
| `transportSeek` | control | Studio 2.0 shell header transport | Global | Both | Header; Tab to the slider, arrow and page keys | 1 | Seeks the loaded song only |
| `transportPosition` | control | Studio 2.0 shell header transport | Global | Both | Always visible | 0 | bar.beat.tick at the playhead |
| `transportTempo` | control | Studio 2.0 shell header transport | Global | Both | Always visible | 0 | Tempo at the playhead (read-only) |
| `transportKey` | control | Studio 2.0 shell header transport | Global | Both | Always visible | 0 | Key at the playhead (read-only) |
| `transportMeter` | control | Studio 2.0 shell header transport | Global | Both | Always visible | 0 | Meter at the playhead (read-only) |
| `transportState` | control | Studio 2.0 shell header transport | Global | Both | Always visible | 0 | Playing, Paused or Stopped; notes stale audio |
| `projectHeader` | control | Studio 2.0 shell header, row above the workspace tabs | Global | Both | Always visible in every workspace | 0 | MG-397 song, branch, revision, save state, drafts, providers; derived, stores nothing |
| `headerSong` | control | Studio 2.0 project header | Global | Both | Always visible | 0 | Song title (elided at 40 characters; full title in tooltip and spoken name) |
| `headerBranch` | control | Studio 2.0 project header | Global | Both | Always visible | 0 | Branch with "accepted" or "draft" as text |
| `headerRevision` | control | Studio 2.0 project header | Global | Both | Always visible | 0 | Last committed revision; never an unsaved state |
| `headerSaveState` | control | Studio 2.0 project header | Global | Both | Always visible | 0 | Saved - revision N / Not saved / Saving... / Save failed / Read-only; Saved only after a commit |
| `headerRetrySave` | control | Studio 2.0 project header | Global | Both | Shown only while saving has failed; also Edit > Retry save | 1 | Same command as Edit > Retry save |
| `headerDrafts` | control | Studio 2.0 project header | Global | Both | Always visible | 0 | MG-343 draft checkpoints (time or failure); never a version |
| `headerProviders` | control | Studio 2.0 project header | Global | Both | Always visible | 0 | Offline or provider kinds in use and provider jobs running; contacts nothing |
| `actionShowInspector` | action | View > Panels > Context inspector (Studio 2.0 shell) | Edit | Both | View menu > Panels | 2 | MG-398 |
| `dockInspector` | dock | Studio 2.0 shell, right (Edit and Arrange, Professional level) | Edit | Professional | View menu > Panels > Context inspector; level switch | 2 | MG-398 hosts `contextInspector` |
| `contextInspector` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector; level switch | 2 | Follows the shared selection (notes, range, active track); holds no selection of its own |
| `inspectorTitle` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 2 | What is inspected |
| `inspectorProperties` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 2 | Properties with lock state as text |
| `inspectorLocks` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 2 | Track, note, chord, section and region locks with reasons |
| `inspectorVelocity` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Velocity 1-127 for the selected notes |
| `inspectorVelocityApply` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | One version per Apply; refused on locked material |
| `inspectorTranspose` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Semitones -24..+24 |
| `inspectorTransposeApply` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | One version per Apply; refused on locked material |
| `inspectorLockNotes` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Lock change by the person |
| `inspectorUnlockNotes` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Lock change by the person |
| `inspectorTrackName` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector; Enter applies | 3 | MG-438 name rules |
| `inspectorRenameApply` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Same operation as the track manager rename |
| `inspectorInstrument` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | General MIDI program 0-127 |
| `inspectorInstrumentApply` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Same operation as the track manager instrument |
| `inspectorLockTrack` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Lock change by the person |
| `inspectorUnlockTrack` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 3 | Lock change by the person |
| `inspectorStatus` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 2 | Result or refusal reason of the last edit |
| `inspectorKeyCheck` | control | Studio 2.0 Inspector dock (Professional Edit and Arrange) | Edit | Professional | View menu > Panels > Context inspector | 2 | MG-3782 declared key next to the notes-only estimated key per song and section, with a MISMATCH flag; undefined for a section with no pitched note |
| `dockProviders` | dock | Studio 2.0 shell, right (Compose, Professional level) | Global | Both | View menu > Panels > Models or Provider studio; header provider status | 2 | MG-399 AI providers: Setup (Models) and Provider studio tabs; never contacts a provider by itself |
| `providersTabs` | control | Studio 2.0 AI providers dock | Global | Both | View menu > Panels > Models or Provider studio | 2 | MG-399 tabs Setup and Provider studio (the existing widgets) |
| `dockComposer` | dock | Studio 2.0 shell, right (Compose, Professional level) | Compose | Both | View menu > Panels > Composer session; View menu > Composer workbench | 2 | MG-399 AI composer: Session and Workbench tabs |
| `composerTabs` | control | Studio 2.0 AI composer dock | Compose | Both | View menu > Panels > Composer session; View menu > Composer workbench | 2 | MG-399 tabs Session and Workbench (the existing widgets) |
| `offlineFallbackPanel` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab | 2 | MG-462 offline continuation of failed provider work, chosen only by the person |
| `offlineFallbackIntro` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab | 2 | MG-462 explanation: only when you choose; nothing is sent; candidates kept |
| `offlineFallbackList` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab | 2 | MG-462 failed provider work (task or paused request, provider, what happened; blocked in text) |
| `offlineFallbackDetails` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab | 2 | MG-462 what continuing offline does for the selected row |
| `offlineFallbackContinue` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab; Alt+C in the tab | 3 | MG-462 moves the selected work to the offline provider; nothing sent |
| `offlineFallbackHandoff` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab; Alt+D in the tab | 3 | MG-1289 opens the handoff for the selected item's song session, every role, offline first; finished tasks kept |
| `offlineFallbackNotNow` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab; Alt+O in the tab | 3 | MG-462 keeps the provider; writes nothing |
| `offlineFallbackRefresh` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab | 3 | MG-462 re-reads the failed provider work |
| `offlineFallbackStatus` | control | Studio 2.0 AI composer dock, tab Offline fallback | Compose | Both | View menu > Panels > Composer session, then the Offline fallback tab | 2 | MG-462 outcome of the last choice as text |
| `costTokenPanel` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab | 2 | MG-463 read-only view of the song's provider ledger (attempts, caps, totals) |
| `costPeriodBox` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab; Alt+P in the tab | 3 | MG-463 budget period (session budget label; renewed periods listed) |
| `costRefresh` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab; Alt+R in the tab | 3 | MG-463 re-reads the ledger; writes nothing |
| `costNote` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab | 2 | MG-463 costs are estimates; unknown is not zero |
| `factoryPanel` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab | 2 | MG-3661 the Song factory tab (one runner and records with the factory commands) |
| `factoryRunDir` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab | 2 | MG-3661 run folder shared by the Run and Songs pages; Alt+D |
| `factoryRunDirBrowse` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab | 3 | MG-3661 chooses the run folder; Alt+W |
| `factoryTabs` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab | 2 | MG-3661 Briefs, Sheets, Run and Songs pages |
| `factoryProfile` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 pool profile (as `factory pool --profile`) |
| `factoryCount` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 number of briefs |
| `factorySeed` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 pool seed; a non-number is refused with cli.usage |
| `factoryBuild` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 makes and checks the pool; writes nothing |
| `factoryImport` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 imports a pool file and checks it |
| `factoryOpenPool` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 opens the pool JSON read only |
| `factoryCheck` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 re-checks the pool |
| `factoryPoolState` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 2 | MG-3661 pool state, spoken politely |
| `factoryPoolTable` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 the briefs of the pool |
| `factoryPoolProblems` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 each check problem with its code |
| `factorySavePool` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Briefs page | 3 | MG-3661 saves a clean pool only; never overwrites (factory.exists) |
| `factorySheets` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Sheets page | 3 | MG-3661 the Sheets page |
| `factoryBriefPick` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Sheets page | 3 | MG-3661 chooses the brief whose outbound text is shown |
| `factoryPrompt` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Sheets page | 3 | MG-3661 the exact outbound text (system and user) of the chosen brief |
| `factoryVariant` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Sheets page | 3 | MG-3661 prompt manifest sha256 and variant id |
| `factoryRunPage` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 the Run page over the factory runner (MG-3656) |
| `factoryRunMissing` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 shown only when no runner is linked into the panel |
| `factoryArmFile` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 arm file (mg.factory.arm/1) |
| `factoryChooseArm` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 chooses the arm file |
| `factoryArmFacts` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 arm facts, read only |
| `factoryPoolFile` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 pool file (cells or MG-3653 brief pool) |
| `factoryChoosePool` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 chooses the pool file |
| `factoryJobs` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 parallel sends (1..16) |
| `factoryCap` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 cap on cells for this run |
| `factoryPilot` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 pilot size; the rest waits for release |
| `factoryPlan` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 makes the plan (as `factory plan`); nothing is sent; Alt+M |
| `factoryPrivateNote` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-4341 text only: a song batch sends no part of the open song |
| `privateLine` | control | Every place that starts an AI (AI verbs, New song with AI, brief, Regenerate, Vary, Revise, Composer session, revision request, Generate > Compose) | Compose | Both | The panel or dialog itself, above its button | 2 | MG-4341 text only: whether the song has private parts, before anything is sent |
| `importPrivateBox` | control | Import MIDI into a song with private parts (question) | Edit | Both | File > Import MIDI | 2 | MG-4340 asks whether the imported music is private too |
| `importPrivateButton` | control | Import MIDI into a song with private parts (question) | Edit | Both | File > Import MIDI > Import as private | 2 | MG-4340 imports the music as private as a whole |
| `factoryPlanTable` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 each cell with its request sha256 |
| `factoryCellRequest` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 the exact request text of the selected cell |
| `factoryPlanSha` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 plan sha256 to approve |
| `factoryApprove` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 approves the shown plan once (owner decision 201; as `factory consent`); Alt+W |
| `factoryFive` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 five-hour usage reading, typed in |
| `factoryWeekly` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 weekly usage reading, typed in |
| `factoryUseReadings` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 records the usage reading (as `factory usage`); Alt+U |
| `factoryReading` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 the recorded reading and its age |
| `factoryStart` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 starts the batch with the same runner as `factory run`; Alt+B |
| `factoryPause` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 writes PAUSE (as `factory pause`); Alt+S |
| `factoryResume` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 continues (as `factory resume`); Alt+C |
| `factoryStop` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 writes STOP (as `factory stop`); Alt+O |
| `factoryRunState` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 run state and completion line, spoken politely |
| `factoryRunOpenNetworkMode` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-4279: shown when "Local only" refused the request; opens the network mode list, changes nothing |
| `factoryCells` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 per-cell state, code, next action, tokens and cost when recorded |
| `factoryRerun` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Run page | 3 | MG-3661 reruns the selected held, failed, refused or uncertain cell on request only (as `factory rerun`); Alt+I |
| `factorySongs` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 song folders of the run folder |
| `factorySongsState` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 songs page state |
| `factoryRefreshSongs` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 re-reads the song folders |
| `factoryOpenFolder` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 opens the chosen song folder |
| `factoryAuthor` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 author recorded with notes and decisions |
| `factoryNotes` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 the song notes, read only |
| `factoryListen` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 listening note text |
| `factoryListenWhere` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 where the listening happened |
| `factoryAddListen` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 adds the listening note (as `factory notes`) |
| `factoryDecisionRule` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 decision rule |
| `factoryDecisionValue` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 decision value |
| `factoryDecisionReason` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 decision reason |
| `factoryAddDecision` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 records the decision |
| `factoryRebuildChart` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 chart file to rebuild from |
| `factoryRebuildDialect` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 chart dialect |
| `factoryRebuildMidi` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 MIDI file to write |
| `factoryRebuildReason` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 rebuild reason |
| `factoryRebuild` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 rebuilds the MIDI (as `factory rebuild`) |
| `factoryPicks` | control | Studio 2.0 AI composer dock, tab Song factory | Compose | Both | View menu > Panels > Composer session, then the Song factory tab, Songs page | 3 | MG-3661 the play-first picks of the run |
| `factoryAskView` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 1 | MG-3665 the batch view: plan, one approval, pilot, Release |
| `factoryAskPlan` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 1 | MG-3665 the plan: count, kind, pilot and plan sha256 |
| `factoryAskStatus` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 1 | MG-3665 batch state, spoken politely |
| `factoryAskOpenNetworkMode` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 1 | MG-4279: shown when "Local only" refused the request; opens the network mode list, changes nothing |
| `factoryAskSongs` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 1 | MG-3665 each song outcome as it arrives |
| `factoryAskApprove` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 2 | MG-3665 approves the plan once; Alt+A |
| `factoryAskRelease` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 2 | MG-3665 releases the rest after the pilot; Alt+E |
| `factoryAskPause` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 2 | MG-3665 pauses the batch; Alt+P |
| `factoryAskStop` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 2 | MG-3665 stops the batch; Alt+T |
| `factoryAskOpen` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 2 | MG-3665 opens the selected song as a new song; Alt+O |
| `factoryAskClose` | control | Make a batch of songs dialog (Create sentence asking for N songs) | Compose | Both | Type "make N <kind> songs" as the Create sentence on the Compose page | 2 | MG-3665 closes; before Approve nothing is sent; Alt+C |
| `showBatchButton` | control-family | Status bar button | Global | Both | Shown in the status bar while a batch of songs goes on or waits without its window | 1 | MG-4850: brings the batch window back; shows how many songs have ended |
| `stopBatchButton` | control-family | Status bar button | Global | Both | Shown in the status bar while a batch of songs goes on without its window | 1 | MG-4850: stops the batch after the songs that have already started |
| `showRunPageBatchButton` | control-family | Status bar button | Global | Both | Shown in the status bar while a batch of songs of the Run page goes on or waits out of sight | 1 | MG-4850: brings the Run page back |
| `stopRunPageBatchButton` | control-family | Status bar button | Global | Both | Shown in the status bar while a batch of songs of the Run page goes on out of sight | 1 | MG-4850: stops that batch after the songs that have already started |
| `factoryBatchCloseBox` | control | Question before the batch window or the studio closes while songs are being made | Global | Both | Shown by closing the batch window, the Run page's window or the studio during a batch | 1 | MG-4850: Stop after the current song / Keep going (the window only) / Back; Back is the default and Escape |
| `factoryBatchWaitsBox` | control | Question before the studio closes while a batch isn't finished | Global | Both | Shown by closing the studio while a batch waits | 1 | MG-4850: Close the studio / Back; Back is the default and Escape |
| `heldBatchNoticeButton` | control | Status bar button | Global | Both | Shown in the status bar at the start after Windows ended the session during a batch of songs | 1 | MG-4850: opens the message about the batch that isn't finished |
| `factoryBatchNoticeBox` | control | Message about a batch of songs that isn't finished | Global | Both | Status bar > A batch of songs isn't finished | 1 | MG-4850: what is left, its folder and the way to go on; Don't show again / Back; sends nothing |
| `aiNewSongWindow` | control | New song with AI window (Create with an AI chosen and no song open) | Compose | Both | Compose page > Create with an AI chosen and no song open | 1 | MG-3660 an in-memory song until the AI reply is applied |
| `aiNewSongStatus` | control | New song with AI window (Create with an AI chosen and no song open) | Compose | Both | Compose page > Create with an AI chosen and no song open | 1 | MG-3660 status of the new song, spoken politely |
| `aiNewSongPlace` | control | New song with AI window (Create with an AI chosen and no song open) | Compose | Both | Compose page > Create with an AI chosen and no song open | 1 | MG-5250 the folder the song will be saved in, its warning, or why it can't be used |
| `aiNewSongSave` | control | New song with AI window (Create with an AI chosen and no song open) | Compose | Both | Compose page > Create with an AI chosen and no song open | 1 | MG-5250 saves a song that could not be saved, once more; sends nothing |
| `aiNewSongClose` | control | New song with AI window (Create with an AI chosen and no song open) | Compose | Both | Compose page > Create with an AI chosen and no song open | 2 | MG-3660 closes without saving a song |
| `simpleOfflineInstead` | control | Compose page, after a chosen AI could not be used | Compose | Both | Compose page > Create, when the chosen AI cannot be used | 2 | MG-3660 offline only on the person's choice (no silent fallback) |
| `costCapTable` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab; Alt+L in the tab | 2 | MG-463 limits, used, held and left per session and role budget |
| `costAttemptTable` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab; Alt+A in the tab | 2 | MG-463 every recorded attempt with reported or estimated tokens and estimated or unknown cost |
| `costTotals` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab | 2 | MG-463 totals; lower bound when costs are unknown |
| `costOverruns` | control | Studio 2.0 AI composer dock, tab Cost and tokens | Compose | Both | View menu > Panels > Composer session, then the Cost and tokens tab | 2 | MG-4017: how often and by how much calls used more than was estimated for them |
| `aiSongSteps` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 2 | MG-592 the five steps as text (done, current step, to do) |
| `aiSongStatus` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 2 | MG-592 what happened and what to do next; the fallback announcement |
| `aiSongOpenNetworkMode` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 2 | MG-4279: shown when "Local only" refused the request; opens the network mode list, changes nothing |
| `aiSongLayers` | control | Studio 2.0 AI composer dock, tab Compose with AI (steps 1 and 2) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-3538 number of tracks of the AI song, the same value as in the Brief tab; limits and cost are shown beside it before anything is sent |
| `aiSongLayersInfo` | control | Studio 2.0 AI composer dock, tab Compose with AI (steps 1 and 2) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-3538 answer tokens, limit of the connection and cost estimate of the plan with the chosen layers |
| `aiSongPrimary` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-592 the step's action (Ask AI for a plan, Approve plan and generate, Show the changes) |
| `aiSongNewPlan` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review when the plan has no notes, a section without notes or one pitch class) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1982 asks the AI for a new plan instead of the flagged one; nothing is asked until it is pressed |
| `aiSongRetry` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only after a rate-limited plan request) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1316 sends the rate-limited plan request once more, only when the person presses it; nothing is resent by itself |
| `aiSongOffline` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only after an announced fallback) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-592 the built-in offline plan, only after the announcement |
| `aiSongCancel` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-592 cancels the running step; nothing is resent |
| `aiSongRefused` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only after a refused plan, or a failed plan request whose text the song keeps) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-624 opens the kept refused plan and its reasons for local repair; nothing is resent |
| `aiSongPlanValueChoices` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review when the plan differs from the brief) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1280 the per-field plan value choices, one per field where the plan differs from the brief |
| `planValueChoice_tempo` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review when the plan differs from the brief) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1280 use the plan's tempo instead of the brief's (off by default; both values in the text) |
| `planValueChoice_meter` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review when the plan differs from the brief) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1280 use the plan's metre instead of the brief's (off by default; both values in the text) |
| `planValueChoice_key` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review when the plan's key differs from the brief's) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-3988 use the plan's key instead of the brief's (off by default; both values in the text) |
| `aiSongReviewLine` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 2 | MG-3985 text: which plan Approve uses, or why it can't; MG-3988 whose tempo, metre and key count |
| `aiSongUnusedLine` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at plan review when the Plan editor holds changes that the song will not use) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 2 | MG-3987 text: names these changes |
| `aiSongPlanSections` | control | Studio 2.0 AI composer dock, tab Compose with AI (shown only at generate and approve with an approved plan) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-3775 read-only list: each section of the approved plan with its bars and where it stands (plan not approved, waiting for your approval, needs attention, approved, not finished, no section work); also after reopening the song |
| `refusedPlanDialog` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-624 the refused plan's MGL text kept as a local draft next to its refusal reasons |
| `refusedPlanIntro` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-5293 says whether the plan was refused or its request ended without a usable plan |
| `refusedPlanReasons` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-624 refusal reasons with the line numbers they point into |
| `refusedPlanText` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-624 editable refused plan text (MGL) |
| `refusedPlanResult` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-624 result of checking the edited text locally |
| `refusedPlanCheck` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-624 checks the edited text locally (no provider request) |
| `refusedPlanClose` | control | Refused plan dialog (opened from Show refused plan in the Compose with AI tab) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab, then Show refused plan | 3 | MG-624 closes the dialog; the draft stays in the song |
| `composerHostPlaceholder` | control | Studio 2.0 AI composer dock, workspace tabs (Plan editor, Regions, Approvals, Proposal, Correction, Variants, Run policy, Run controls, Next step) | Compose | Both | View menu > Panels > Composer session, then the tab | 2 | MG-465 text shown until a song workspace is open; the tab's panel is created then |
| `actionShowNotifications` | action | View > Panels > Notifications (Studio 2.0 shell) | Global | Both | View menu > Panels | 2 | MG-400 |
| `dockNotifications` | dock | Studio 2.0 shell, bottom (tabbed with Jobs; Compose and History, Professional level) | History | Both | View menu > Panels > Notifications; level switch | 2 | MG-400 hosts `notificationsPanel` |
| `menuRoles` | control | View > Roles (Studio 2.0 shell) | Global | Both | View menu | 1 | MG-481 submenu opening the Roles dock at one view |
| `actionShowRoleFilters` | action | View > Roles > Filters (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at filters |
| `actionShowCompare` | action | View > Compare candidates (Studio 2.0 shell) | Global | Both | View menu > Compare candidates (Alt+V, C) | 1 | Follow-up of MG-511: opens the Compare dock and re-reads the stored candidates |
| `actionNewSong` | action | File > New song... (Studio 2.0 shell) | Global | Both | File menu > New song... (Alt+F, W) | 1 | Follow-up of MG-448: opens the quick-start wizard when no song is open; the song workspace is saved before any planning |
| `actionStartScreen` | action | File > Start screen... (Studio 2.0 shell) | Global | Both | File menu > Start screen... (Alt+F, R); shown on launch when no song is open | 1 | MG-586: Compose with AI (recommended), Compose offline, Open recent, connection state |
| `startScreen` | control | Start screen over the Studio 2.0 window (MG-586) | Global | Both | On launch with no song open, or File menu > Start screen... | 0 | Window-modal; Escape closes and records nothing |
| `startComposeAi` | control | Start screen (MG-586) | Compose | AI-first | Start screen; default focus; Enter or Alt+A | 1 | Runs the registered connection flow (MG-587/589 seam); nothing is contacted before acceptance (MG-585) |
| `startComposeOffline` | control | Start screen (MG-586) | Compose | Both | Start screen; Tab then Enter, or Alt+O | 1 | Composes offline; the offline choice is announced (MG-585) |
| `startRecentList` | control | Start screen (MG-586) | Global | Both | Start screen > Open recent (Alt+R); Enter opens | 1 | Up to 8 recent songs; missing ones are marked and cannot be opened |
| `startOpenRecent` | control | Start screen (MG-586) | Global | Both | Start screen > Open | 2 | Opens the selected recent song |
| `startDontShow` | control | Start screen (MG-586) | Global | Both | Start screen > Don't show this again (Alt+D) | 1 | Per-user; File > Start screen... still opens it |
| `startClose` | control | Start screen (MG-586) | Global | Both | Start screen > Close, or Escape | 1 | Closes without choosing anything |
| `startTour` | control | Start screen (MG-603) | Global | Both | Start screen > Start a short tour (Alt+T); shown once, while the tour was never answered | 1 | MG-603: closes the start screen without recording a choice and opens the guided tour; closing the screen otherwise records "declined" |
| `actionGuidedTour` | action | Help > Guided tour... (Studio 2.0 shell) | Global | Both | Help menu > Guided tour... (Alt+H, G) | 1 | MG-603: starts the describe-only tour at step 1 in any state |
| `guidedTour` | control | Guided tour window (MG-603) | Global | Both | Help menu > Guided tour..., or Start screen > Start a short tour | 1 | Non-modal; describes seven places and changes nothing; Escape skips |
| `guidedTourPosition` | control | Guided tour (MG-603) | Global | Both | Guided tour window | 0 | "Step N of 7" in words |
| `guidedTourTitle` | control | Guided tour (MG-603) | Global | Both | Guided tour window | 0 | The place the step describes |
| `guidedTourText` | control | Guided tour (MG-603) | Global | Both | Guided tour window | 0 | What the place is for |
| `guidedTourKeys` | control | Guided tour (MG-603) | Global | Both | Guided tour window | 0 | The key or command that reaches the place |
| `guidedTourBack` | control | Guided tour (MG-603) | Global | Both | Guided tour > Back (Alt+B) | 1 | Disabled on step 1 |
| `guidedTourNext` | control | Guided tour (MG-603) | Global | Both | Guided tour > Next (Alt+X, Enter), Finish on step 7 (Alt+I) | 1 | Default button; Finish records "completed" |
| `guidedTourSkip` | control | Guided tour (MG-603) | Global | Both | Guided tour > Skip tour (Alt+S), or Escape | 1 | Records "skipped"; never offered again by itself |
| `startConnectionState` | control | Start screen (MG-586) | Global | Both | Start screen | 0 | Connection state in words (not connected, connecting, connected, offline) |
| `startAnnouncement` | control | Start screen (MG-586) | Global | Both | Start screen after a failed or unavailable connection | 0 | The announced offline fallback with its reason and how to retry |
| `dockCompare` | dock | Studio 2.0 shell, right (Review page, professional level) | Analyze | Both | Review page at the professional level, or View menu > Compare candidates | 1 | Hosts `compareDock`; MG-596 placed on Review |
| `actionShowRoleCatalog` | action | View > Roles > Catalog (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at catalog |
| `actionShowRoleTaskCards` | action | View > Roles > Task cards (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at task cards |
| `actionShowProgressMap` | action | View > Roles > Progress map (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at progress map |
| `actionShowRoleQueue` | action | View > Roles > Queue (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at queue |
| `actionShowRoleSettings` | action | View > Roles > Role settings (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at role settings |
| `actionShowReviewCoverage` | action | View > Roles > Review coverage (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at review coverage |
| `actionShowRoleFindings` | action | View > Roles > Findings (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at findings |
| `actionShowRoleHandoffs` | action | View > Roles > Hand-offs (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at hand-offs |
| `actionShowRoleConflicts` | action | View > Roles > Conflicts (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at conflicts |
| `actionShowRoleResults` | action | View > Roles > Results (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at results |
| `actionShowStageHistory` | action | View > Roles > Stage history (Studio 2.0 shell) | Global | Both | View menu > Roles | 2 | MG-481 opens the Roles dock at stage history |
| `dockRoles` | dock | Studio 2.0 shell, right (tabbed with Chords; Compose, Professional level) | Compose | Both | View menu > Roles; level switch | 2 | MG-481 hosts `roleViewsHost` |
| `roleViewsHost` | control | Studio 2.0 shell, Roles dock | Compose | Both | View menu > Roles | 2 | MG-481 role views of the open song workspace (MG-472..480 panels as tabs) |
| `roleViewsSession` | control | Studio 2.0 shell, Roles dock | Compose | Both | View menu > Roles | 2 | MG-481 session whose role work is shown |
| `roleViewsTabs` | control | Studio 2.0 shell, Roles dock | Compose | Both | View menu > Roles | 2 | MG-481 role views as tabs |
| `roleViewsStatus` | control | Studio 2.0 shell, Roles dock | Compose | Both | View menu > Roles | 2 | MG-481 status in words |
| `notificationsPanel` | control | Studio 2.0 Notifications dock | History | Both | View menu > Panels > Notifications | 2 | History, details and job counts |
| `jobSummary` | control | Studio 2.0 Notifications dock | History | Both | View menu > Panels > Notifications | 2 | Actual job counts; no percentage or estimate |
| `notificationsOpenJobs` | control | Studio 2.0 Notifications dock | History | Both | View menu > Panels > Notifications | 2 | Opens the Jobs panel |
| `notificationList` | control | Studio 2.0 Notifications dock | History | Both | View menu > Panels > Notifications | 2 | Notices newest first, coalesced |
| `notificationDetails` | control | Studio 2.0 Notifications dock | History | Both | View menu > Panels > Notifications; Tab to the details | 2 | What happened, what is safe, what is not saved, details |
| `notificationBanner` | control | Studio 2.0 shell header, under the project header | Global | Both | Shown only for an unresolved warning or error | 0 | MG-400 nonmodal; announced without moving focus |
| `notificationTitle` | control | Studio 2.0 notification banner | Global | Both | Shown with the banner | 0 |  |
| `notificationBody` | control | Studio 2.0 notification banner | Global | Both | Shown with the banner | 0 | MG-313 fields |
| `notificationAction` | control | Studio 2.0 notification banner | Global | Both | Shown with the banner | 1 | The notice's actions, e.g. Retry save (same command as Edit > Retry save) |
| `notificationDetailsButton` | control | Studio 2.0 notification banner | Global | Both | Shown with the banner | 1 | Opens View > Panels > Notifications on this notice |
| `notificationDismiss` | control | Studio 2.0 notification banner | Global | Both | Shown with the banner | 1 | Marks the notice resolved; kept in the history |
| `actionCommandPalette` | action | Tools > Command palette... | Global | Both | Ctrl+K or Tools menu | 1 | MG-401 both shells |
| `commandPalette` | control | Command palette popup | Global | Both | Ctrl+K | 1 | MG-401 every window command; unavailable ones listed with a reason, never run |
| `commandPaletteQuery` | control | Command palette popup | Global | Both | Ctrl+K, then type | 1 | Names, music terms and menu paths |
| `commandPaletteResults` | control | Command palette popup | Global | Both | Ctrl+K, arrow keys, Enter | 1 | Rows with menu path, keys and availability |
| `commandPaletteStatus` | control | Command palette popup | Global | Both | Ctrl+K | 1 | Match count or why a command is unavailable |
| `generatorParam_*` | control-family | Generators dock (one widget per strategy parameter) | Compose | Professional | Compose workspace > Generators; View menu > Generators > Parameters | 3 | Dynamic family |
| `dialog:open-project` | dialog | File > Open file dialog | Global | Both | Header song menu > Open, or Ctrl+O | 1 | Opens .mgproj (import-compatible v1) |
| `dialog:save-project` | dialog | File > Save file dialog | Global | Both | Ctrl+S on a new song | 1 |  |
| `dialog:export-folder` | dialog | Export folder choosers | Global | Both | File menu > Export | 2 |  |
| `dialog:unsaved-changes` | dialog | Message box on close | Global | Both | Shown when the window closes with unsaved work | 0 | Copy replaced by MG-313 recovery language |
| `closeSaveFailedBox` | control | Message box on close when the final save of a song workspace failed | Global | Both | Shown when the window closes while saving fails | 0 | RP-178 F2-01: names the reason; the window closes only on Close anyway (discard) |
| `closeRetrySaveButton` | control | Retry save button of the failed-save close prompt | Global | Both | Shown in the failed-save close prompt | 0 | RP-178 F2-01 |
| `closeRecoveryCopyButton` | control | Save a recovery copy... button of the failed-save close prompt | Global | Both | Shown in the failed-save close prompt | 0 | RP-178 F2-01: same as Edit > Save Recovery Copy...; the prompt is shown again afterwards |
| `closeDiscardButton` | control | Close anyway (discard) button of the failed-save close prompt | Global | Both | Shown in the failed-save close prompt | 0 | RP-178 F2-01: the only answer that closes while saving fails |
| `newSongInWorkspaceBox` | control | Message box of File > New in a song workspace | Global | Both | Shown by File > New (Ctrl+N) when a song workspace is open | 1 | RP-178 F7-03: New song... / Empty this song / Cancel; nothing changes without an answer |
| `importPreviewDialog` | control | Import preview dialog of File > Import MIDI | Global | Both | Shown by File > Import MIDI after the file is read | 1 | MG-2995: lists the parts and their roles; nothing changes before Import |
| `importPreviewTable` | control | Import preview dialog | Global | Both | File > Import MIDI (table) | 1 | MG-2995: track, name, notes and role of each part |
| `importPreviewLead` | control | Import preview dialog | Global | Both | File > Import MIDI > Lead track | 1 | MG-2995: choose the lead part; the shown roles follow |
| `importPreviewSuggestion` | control | Import preview dialog | Global | Both | File > Import MIDI (hint line) | 1 | MG-2995: suggests a lead when the file marks none |
| `importPreviewImport` | control | Import button of the import preview dialog | Global | Both | File > Import MIDI > Import | 1 | MG-2995: opens the song with the shown roles |
| `importUnsavedBox` | control | Message box of File > Import MIDI when the song has unsaved changes | Global | Both | Shown by File > Import MIDI on an unsaved legacy song | 1 | MG-1075: Save / Discard / Cancel; nothing changes without an answer |
| `newSongUnsavedBox` | control | Message box of File > New when the song has unsaved changes | Global | Both | Shown by File > New on an unsaved song outside a song workspace | 1 | MG-1672: Save / Discard / Cancel; Save default, Escape cancels; nothing changes without an answer |
| `importDamagedBox` | control | Message box of File > Import MIDI when the file is damaged | Global | Both | Shown by File > Import MIDI on a damaged file with readable notes | 1 | MG-1604: lists the losses; Open what can be read / Cancel (default); nothing changes without an answer |
| `importDamagedOpenButton` | control | Open what can be read button of that message box | Global | Both | Shown in the message box of a damaged MIDI file | 1 | MG-1604: opens the notes that could be read |
| `songTextReport` | control | Message box after opening a song text with lines that could not be read | Global | Both | Shown by File > Open or File > Import MIDI on a .txt song text | 1 | MG-3545: names each line with its number; the song is already open, the text file is not changed |
| `newEmptyThisSongButton` | control | Empty this song button of the File > New prompt | Global | Both | Shown in the File > New prompt of a song workspace | 1 | RP-178 F7-03: records an empty song as a new version; Undo brings the song back |
| `dialog:recovery` | dialog | Message box on start when a journal exists | History | Both | Shown on start; later the recovery browser in History | 0 | MG-311 recovery wireframe |
| `dialog:about` | dialog | Help > About message box | Global | Both | Help menu > About | 2 |  |
| `variantAcknowledge` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 | MG-457: N variants of one task with seed and limits; job saved before work; candidates stay proposals |
| `variantCancel` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantContinue` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantCount` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantEngine` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantGenerate` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantGenerationPanel` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantJobs` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantLimits` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantMaxRequests` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantMaxSeconds` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantMaxTokens` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantResults` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantSummary` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 | MG-1073 distinct count |
| `variantUseOffline` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants (Alt+U) | 2 | MG-1073 explicit switch to the offline engine |
| `variantSeed` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantStatus` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantTask` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantTracks` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants | 2 |  |
| `variantTrySeed` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants (Alt+Y) | 2 | MG-1614 one new variant with an unused seed for a selected duplicate row |
| `variantContextArm` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants (Alt+X) | 2 | MG-3852 the offline engine reads the music around the bars (context arm) |
| `variantContextSection` | control | Generate variants panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Generate variants (Alt+T) | 2 | MG-3852 a chosen section read as a whole on its side (0 = none) |
| `policyAcceptance` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 | MG-458: guided/collaborative/autonomous policy and milestones with explicit permission statements; applies to future tasks only |
| `policyApply` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyAutonomous` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyBoundaries` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyCollaborative` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyCurrent` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyGuided` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyMaxCost` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyMaxMinutes` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyMaxRequests` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyMilestones` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policyStatus` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `policySuggestMilestones` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `runPolicyPanel` | control | Session policy panel (standalone composer control; studio placement MG-466) | Compose | Both | Compose workspace > AI composer > Session policy | 2 |  |
| `sessionControlsBar` | control | Session controls bar (standalone composer control; studio placement MG-466) | Global | Both | Header > Session controls | 1 | MG-459: start, pause, resume, cancel, save and close with actual task counts; nothing runs after reopening until Resume |
| `sessionPromote` | control | AI composer > Run controls > Promote draft... | Compose | Both | View menu > Composer workbench > Run controls tab > Promote draft... (Alt+M) | 2 | Follow-up of MG-369: the person's explicit promotion of an autonomous or collaborative session's draft into main (one merge version, confirmation first) |
| `sessionCounts` | control | Session controls bar (standalone composer control; studio placement MG-466) | Global | Both | Header > Session controls | 1 |  |
| `sessionPause` | control | Session controls bar (standalone composer control; studio placement MG-466) | Global | Both | Header > Session controls | 1 |  |
| `sessionResume` | control | Session controls bar (standalone composer control; studio placement MG-466) | Global | Both | Header > Session controls | 1 |  |
| `sessionSaveClose` | control | Session controls bar (standalone composer control; studio placement MG-466) | Global | Both | Header > Session controls | 1 |  |
| `sessionStart` | control | Session controls bar (standalone composer control; studio placement MG-466) | Global | Both | Header > Session controls | 1 |  |
| `nextActionBlocked` | control | Next step card (standalone composer control; studio placement MG-466) | Compose | AI-first | Compose workspace > AI composer > Next step | 0 | MG-460: next step and waiting reasons derived from the task graph; actual counts, no estimate |
| `nextActionCard` | control | Next step card (standalone composer control; studio placement MG-466) | Compose | AI-first | Compose workspace > AI composer > Next step | 0 |  |
| `nextActionCounts` | control | Next step card (standalone composer control; studio placement MG-466) | Compose | AI-first | Compose workspace > AI composer > Next step | 0 |  |
| `nextActionHeadline` | control | Next step card (standalone composer control; studio placement MG-466) | Compose | AI-first | Compose workspace > AI composer > Next step | 0 |  |
| `handoffApply` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 | MG-461: move unfinished tasks to another provider or offline with the structured context preview; consent and budget rechecked on Hand off; done tasks never resent |
| `handoffBudget` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffClose` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffConsent` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffContext` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffRole` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffStatus` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffTarget` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `handoffTasks` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `providerHandoffDialog` | control | Hand off unfinished work dialog (standalone composer control; studio placement MG-466) | Global | Professional | Composer > Resume overview > Hand off; command search | 2 |  |
| `menu:file` | menu | Menu bar | Global | Both | Menu bar or Alt+F | 1 |  |
| `menu:edit` | menu | Menu bar | Global | Both | Menu bar or Alt+E | 1 |  |
| `menu:generate` | menu | Menu bar | Compose | Both | Menu bar or Alt+G | 1 | Entries also in the Compose workspace |
| `menu:tools` | menu | Menu bar | Global | Both | Menu bar or Alt+T | 1 |  |
| `menu:transport` | menu | Menu bar | Global | Both | Menu bar or Alt+N (MG-527; was Alt+T, shared with Tools); header transport | 1 |  |
| `menu:view` | menu | Menu bar | Global | Both | Menu bar or Alt+V | 1 | Lists every panel: the AI-first route to Professional panels |
| `menu:help` | menu | Menu bar | Global | Both | Menu bar or Alt+H | 1 |  |
| `aiConnectionStatus` | control | Status bar (permanent AI connection status, Studio 2.0) | Global | Both | Always visible in the status bar | 0 | MG-590: AI offline / connecting / connected <provider, model> / paused / error, as text |
| `aiConnectionStatusText` | control | Status bar, AI connection status | Global | Both | Always visible; Tab focus reads the status text | 0 | MG-590: accessible description equals the text; never colour only |
| `aiConnectionRetry` | control | Status bar, AI connection status | Global | Both | Shown only while working offline after a provider failure; Tab or click | 1 | MG-590: checks the same provider once; never resends a request or switches provider |
| `aiConnectionWiring` | control | Main window (Studio 2.0 shell) | Global | Both | Not a visible control: feeds the AI connection status from real provider requests | 0 | MG-590: provider factory outcome observer, Retry check |
| `aiSettingsButton` | control | Status bar (Studio 2.0), next to the AI connection status | Global | Both | Always visible in the status bar; Tab or click | 1 | MG-591: opens the AI settings window |
| `aiSettingsWindow` | control | Separate non-modal window | Global | Both | Status bar > AI settings | 1 | MG-591: hosts the AI settings page; one per studio window |
| `aiSettingsPage` | control | AI settings window (status bar > AI settings) | Global | Both | Status bar > AI settings | 1 | MG-591: Claude key, local model, what is sent and to whom |
| `aiSettingsClaude` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings | 1 | MG-591: replace, test and remove the key (Windows Credential Manager) |
| `aiKeyState` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings | 1 | MG-591: whether a key is stored; never the key |
| `aiKeyInput` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: password field for a new key; cleared after every action |
| `aiKeyStatus` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings; Tab reads the last outcome | 1 | MG-591: outcome of replace, test or remove (redacted) |
| `aiSettingsLocal` | control | AI settings window, local model group | Global | Both | Status bar > AI settings | 1 | MG-591: local server address, model, context length; detect and remove |
| `aiLocalEndpoint` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, Alt+A | 1 | MG-591: loopback address only |
| `aiLocalModel` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, Alt+M | 1 | MG-591: model id as reported by the local server |
| `aiLocalContext` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, Alt+C | 1 | MG-591: context length in tokens (unknown = 0) |
| `aiLocalStatus` | control | AI settings window, local model group | Global | Both | Status bar > AI settings; Tab reads the last outcome | 1 | MG-591: detection result and local connection outcomes |
| `aiSettingsPrivacy` | control | AI settings window, what is sent and to whom group | Global | Both | Status bar > AI settings | 1 | MG-591: generated from the payload policy |
| `cliRouteSettings` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: the Claude Code section; shown only when the studio offers the route |
| `cliRouteGroup` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: groups the route settings |
| `cliRouteChosen` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: opt-in check box; never on by default, never set by detecting a program |
| `cliRouteSetup` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-1303: what Claude Code will start, before it is turned on |
| `cliRouteTurnOn` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-1303: turns on Claude Code as shown above it |
| `cliRouteProgram` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: path of the claude program the person chose |
| `cliRouteFind` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: Find Claude Code; asks only `--version`, sends nothing |
| `cliRouteModel` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: model passed to the CLI (default: its newest Opus alias) |
| `cliRouteEffort` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: effort passed to the CLI |
| `cliRoutePauseLimit` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: 5-hour pause limit, 1..95 percent (default 95) |
| `cliRouteCallCap` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: optional personal call cap (0 = none); changes are logged |
| `cliRouteSizeLimit` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: request size limit, at most 400,000 bytes |
| `cliRouteProofRun` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: proof run (none, D, B, E, C) drawing on the 24-send budget |
| `cliRouteApply` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: saves the route settings |
| `cliRouteWithdraw` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: withdraws every project consent for the route |
| `cliRouteAnnouncement` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: announces the route, CLI version and model |
| `cliRouteStatus` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-3588: result of the last settings action |
| `cliRouteStartNew` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-4833: shown only while the settings file can't be read or is gone; two presses start with new settings, the old file is kept |
| `cliRouteOpenNetworkMode` | control | AI settings window, Claude Code (subscription) section | Global | Both | Status bar > AI settings | 1 | MG-4279: shown when "Local only" refused the request; opens the network mode list, changes nothing |
| `cliSendPreview` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: the send preview; nothing starts until Send |
| `cliPreviewNetworkMode` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-4110: shown when no network mode was chosen, so this send goes online |
| `cliPreviewRoute` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: route, CLI version and model of this send |
| `cliPreviewTextHeader` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: byte count and SHA-256 of the outbound text |
| `cliPreviewText` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: the exact outbound text, read-only |
| `cliPreviewFiveHour` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: 5-hour usage reading entered by the person |
| `cliPreviewWeekly` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: weekly usage reading entered by the person |
| `cliPreviewUseReadings` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: records both readings with their time and source |
| `cliPreviewReading` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: shows the readings, their source and age |
| `cliPreviewCallsLeft` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: personal and proof calls left |
| `cliPreviewStatus` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: guard result or send outcome with its code |
| `cliPreviewOpenNetworkMode` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-4279: shown when "Local only" refused the request; opens the network mode list, changes nothing |
| `cliPreviewSend` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: sends after consent and the guard check |
| `cliPreviewStop` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: stops a running send (the attempt still counts) |
| `cliPreviewCancel` | control | Send preview window, opened by each Claude Code send | Global | Both | AI menu verb > Send | 2 | MG-3588: closes without sending (default button) |
| `aiPrivacySummary` | control | AI settings window, what is sent and to whom group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: read-only summary text (recipient, sent, not sent, limits, retention) |
| `aiConnectAi` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-2576: the same connection flow as File > Connect AI... (asks before it looks for a local model on this computer) |
| `aiKeyReplace` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: stores the pasted key after the shape check |
| `aiKeyUseStored` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | Uses the key that is stored on this computer |
| `aiKeyTest` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: checks the stored key through the MG-587 key check; says "untested" without one |
| `aiKeyRemove` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: deletes the credential and confirms it is gone |
| `aiKeyFileStop` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-4823: stops using the chosen key file; the file itself is not deleted |
| `aiClaudePinnedModel` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-587 fix 2026-12-03: pinned Claude model id for Connect; empty = newest Opus; invalid ids refused |
| `aiLocalDetect` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591/MG-589: looks for LM Studio on 127.0.0.1 only |
| `aiLocalUseDetected` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, after a detection | 1 | MG-591/MG-589: "Use local model <name>"; nothing is sent |
| `aiLocalSave` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: saves address, model and context length |
| `aiLocalRemove` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, then Tab | 1 | MG-591: removes the local connection and its token |
| `actionSwitchStudioPanels` | action | View > Studio or Panels tab (Studio 2.0 shell) | Global | Both | Ctrl+Tab, the Studio and Panels tabs or View menu | 1 | MG-597 view switch; song, selection and transport unchanged |
| `studioPanelsTabs` | control | Studio 2.0 header, left of the page tabs | Global | Both | Always visible; Tab to the bar, Left/Right switch, Ctrl+Tab | 0 | MG-597 top-level tabs Studio and Panels |
| `topLevelStack` | control | Studio 2.0 shell centre | Global | Both | Studio and Panels tabs | 0 | MG-597 holds the Studio pages and the Panels tab |
| `panelsTab` | control | Panels tab | Global | Both | Panels tab or Ctrl+Tab | 1 | MG-597 every catalogued panel by task |
| `panelsSplitter` | control | Panels tab | Global | Both | Panels tab | 1 | MG-597 list and open panel |
| `panelsTree` | control | Panels tab, left | Global | Both | Panels tab (focus starts here) | 1 | MG-597 eight groups from the IA catalogue, purpose as description |
| `panelsTitle` | control | Panels tab, top of the open panel | Global | Both | Panels tab, pick a panel | 2 | MG-597 catalogue name |
| `panelsPurpose` | control | Panels tab, top of the open panel | Global | Both | Panels tab, pick a panel | 2 | MG-597 "What it is for" from the catalogue |
| `panelsIntro` | control | Panels tab, top | Global | Both | Panels tab with no panel open | 1 | MG-597 how the tab works; hidden while a panel is open |
| `panelsHelpHeader` | control | Panels tab, top of the open panel | Global | Both | Panels tab, pick a panel whose content has no help header | 2 | MG-597 MG-599 PanelHelpHeader for the anchor (docks bring their own) |
| `panelsShowOnPage` | control | Panels tab, under the help line | Global | Both | Panels tab, then Tab | 2 | MG-597 puts the panel back on its page and goes there |
| `panelsStack` | control | Panels tab, main area | Global | Both | Panels tab | 1 | MG-597 empty text or the open panel |
| `panelsEmpty` | control | Panels tab, main area | Global | Both | Panels tab with no panel open | 1 | MG-597 says how moving works; sends nothing |
| `panelsHost` | control | Panels tab, main area | Global | Both | Panels tab, pick a panel | 2 | MG-597 the moved panel (same widget, same state) |
| `panelsPlaceholder` | control | A dock whose panel is in the Panels tab | Global | Both | Shown in the dock while its panel is in the Panels tab | 1 | MG-597 says where the panel is |
| `panelsShowHere` | control | A dock whose panel is in the Panels tab | Global | Both | In the dock's placeholder | 1 | MG-597 brings the panel back into its dock |
| `createPage` | control | Studio 2.0 shell, Create page (Compose workspace) | Compose | Both | Create tab or Ctrl+1 | 0 | MG-596: Compose with AI card first, the offline compose page beside it |
| `createAiCard` | control | Create page, left of the offline form | Compose | AI-first | Create tab or Ctrl+1 | 0 | MG-596: the AI song flow comes first; showing it contacts nothing |
| `createAiTitle` | control | Create page, Compose with AI card | Compose | AI-first | Create tab or Ctrl+1 | 0 | MG-596: "Compose with AI (recommended)" |
| `createAiConnection` | control | Create page, Compose with AI card | Compose | AI-first | Create tab or Ctrl+1 | 0 | MG-596: the connection state in words (MG-586 wording) |
| `createComposeWithAi` | control | Create page, Compose with AI card | Compose | AI-first | Create tab, then Tab | 1 | MG-596: opens the MG-592 flow in the AI composer (same entry as the start screen); asks before anything is sent |
| `reviewPage` | control | Studio 2.0 shell, Review page (Analyze and History workspaces) | Analyze | Both | Review tab, Ctrl+4 or Ctrl+5 | 1 | MG-596 (owner decision 2026-12-02): one Review page |
| `reviewScroll` | control | Review page, around the MG-600 Review hub | Analyze | Both | Review tab or Ctrl+4 | 1 | MG-596: the hub scrolls instead of widening the window past 1280x720 |
| `dockRegionLocks` | dock | Studio 2.0 shell, right (Edit page, professional level) | Edit | Professional | Edit page at the professional level (level switch, Ctrl+Shift+L) | 2 | MG-596 hosts the MG-443 region lock panel; locks only by the person |
| `dockArrangementTemplates` | dock | Studio 2.0 shell, right (Arrange page, professional level) | Arrange | Professional | Arrange page at the professional level (level switch, Ctrl+Shift+L) | 2 | MG-596 hosts the MG-442 arrangement template panel |
| `dockAgentOverlay` | dock | Studio 2.0 shell, bottom (Arrange page, professional level) | Arrange | Professional | Arrange page at the professional level (level switch, Ctrl+Shift+L) | 2 | MG-596 hosts the MG-444 AI work overlay panel (recorded work only) |
| `reviewHub` | control | Review page content (MG-600; joins the MG-596 Review page) | Global | Both | Review page; Ctrl+5 opens its History section | 1 | MG-600: seven sections; views are the studio's own panels moved in |
| `reviewSections` | control | Review hub, left list of sections | Global | Both | Alt+1..Alt+7 or arrow keys | 1 | MG-600: Approvals, Proposals, Compare, Alternatives, Analysis, AI findings, History |
| `reviewPages` | control | Review hub, section pages | Global | Both | Shown with its section | 1 | MG-600 |
| `reviewPage_*` | control-family | Review hub, one page per section | Global | Both | Alt+1..Alt+7 | 1 | MG-600 dynamic family: purpose, action bar and views of a section |
| `reviewActions_*` | control-family | Review hub, action bar of a section | Global | Both | Alt+<section> moves focus here; letter keys run actions | 1 | MG-600 dynamic family |
| `reviewAction_*` | control-family | Review hub, one button per review action | Global | Both | Alt+<section>, then the letter in brackets | 2 | MG-600 dynamic family: runs the window's own command, shows a view or acts on the approval inbox |
| `reviewViews_*` | control-family | Review hub, views of a section (tabs) | Global | Both | Alt+<section>, then a view action | 2 | MG-600 dynamic family |
| `reviewView_*` | control-family | Review hub, container of one hosted view | Global | Both | Alt+<section>, then a view action | 2 | MG-600 dynamic family: the panel itself, moved in (never a copy) |
| `reviewPlaceholder_*` | control-family | Review hub, shown when a view is elsewhere or not available | Global | Both | Shown in the view's place | 2 | MG-600 dynamic family: says where the view is, in words |
| `reviewShowHere_*` | control-family | Review hub, Show here button of a placeholder | Global | Both | Tab to it in the view's place | 2 | MG-600 dynamic family: brings the view back with its state |
| `actionSettings` | action | Tools menu > Settings... | Global | Both | Ctrl+, or Alt+T, I | 1 | MG-601: opens the one Settings window |
| `settingsWindow` | control | Settings window (non-modal) | Global | Both | Tools > Settings... (Ctrl+,); status bar AI settings opens Settings > AI | 1 | MG-601: AI, Audio and MIDI, Appearance, Keyboard, Advanced |
| `newSongFolderPage` | control | Settings window (non-modal) | Global | Both | Settings > Advanced > Folder for new songs | 2 | MG-5250 where new songs are saved |
| `newSongFolderPath` | control | Settings window (non-modal) | Global | Both | Settings > Advanced > Folder for new songs | 2 | MG-5250 the folder in use |
| `newSongFolderNote` | control | Settings window (non-modal) | Global | Both | Settings > Advanced > Folder for new songs | 2 | MG-5250 sync-folder warning, a refused choice, or why the folder can't be used |
| `newSongFolderChoose` | control | Settings window (non-modal) | Global | Both | Settings > Advanced > Folder for new songs | 2 | MG-5250 choose another folder |
| `newSongFolderSuggest` | control | Settings window (non-modal) | Global | Both | Settings > Advanced > Folder for new songs | 2 | MG-5250 use the suggested folder that isn't synced |
| `newSongFolderDefault` | control | Settings window (non-modal) | Global | Both | Settings > Advanced > Folder for new songs | 2 | MG-5250 back to Documents\MidiGenesis |
| `settingsSearch` | control | Settings window, search field | Global | Both | Ctrl+F in the Settings window | 1 | MG-601: finds every setting by label, description, section or keyword |
| `settingsResults` | control | Settings window, search results | Global | Both | Shown while searching; Enter opens the first | 2 | MG-601 |
| `settingsSections` | control | Settings window, section list | Global | Both | Arrow keys in the list | 1 | MG-601 |
| `settingsOpenRoleSettings` | control | Settings > AI, role settings entry | Global | Both | Settings > AI, then Tab | 2 | MG-601: shows the role settings of the open song (consent and budgets) |
| `settingsOpenSoundSettings` | control | Settings > Audio and MIDI, SoundFont and FluidSynth entry | Global | Both | Settings > Audio and MIDI, then Tab | 2 | MG-601: shows the instrument preview sound settings |
| `settingsSection_*` | control-family | Settings window, one page per section | Global | Both | Section list | 1 | MG-601 dynamic family |
| `settingsEntry_*` | control-family | Settings window, one row per settings entry | Global | Both | Section list, then Tab; or search | 2 | MG-601 dynamic family: each catalogue Settings item has exactly one entry |
| `settingsControl_*` | control-family | Settings window, control bound to a window command | Global | Both | Section list, then Tab; or search and Enter | 2 | MG-601 dynamic family: check box, radio button or button running the same command as its menu entry |
| `actionComposeWithAi` | action | File > Compose with AI (Studio 2.0 shell) | Compose | AI-first | File menu > Compose with AI (Alt+F, P); command palette | 1 | Round 4 integration of MG-592: opens the AI composer on its Compose with AI tab; the step comes from the saved work, nothing is sent |
| `actionConnectAi` | action | File > Connect AI... (Studio 2.0 shell) | Global | Both | File menu > Connect AI... (Alt+F, E); command palette | 1 | Round 4 integration of MG-586: the start screen's connection flow (asks before it looks for a local model on this computer, then a found model or Connect Claude); a failure is announced and the studio composes offline |
| `localLookQuestion` | control | Question before the look for a local model | Global | Both | Compose with AI or File > Connect AI... | 1 | MG-2576: nothing is contacted, not even this computer, before the answer |
| `localLookAllow` | control | Question before the look for a local model | Global | Both | Compose with AI or File > Connect AI..., question shown | 1 | MG-2576: looks for a model server on 127.0.0.1 only; never the default |
| `localLookDeny` | control | Question before the look for a local model | Global | Both | Compose with AI or File > Connect AI..., question shown; default button (Enter), Escape | 1 | MG-2576: no look; goes on to Connect Claude |
| `savedModelRetiredQuestion` | control | Saved Claude model that is retired | Global | Both | Shown when the studio opens and the saved Claude model is retired or its date has passed | 1 | MG-2576: offers the newest usable Opus when the kept list has one; No is the default; nothing is sent |
| `savedModelNotSaved` | control | Saved Claude model that is retired | Global | Both | Shown after Yes when the settings file could not be written | 1 | MG-2576: names the model that is still saved |
| `studioAiConnection` | control | Main window (Studio 2.0 shell) | Global | Both | Not a visible control: the AI connection behind Compose with AI, the AI composer and the AI actions | 0 | Round 4 integration: the configured Claude or local model through the provider chain with consent, budget and audit; MG-587 key check for Retry and Test key |
| `localModelOfferDialog` | control | Dialog over the start screen or the studio window | Global | Both | Compose with AI or File > Connect AI..., when a model is running on this computer | 1 | Round 4 integration of MG-589: offered only after you chose AI; loopback only |
| `localModelOfferText` | control | Local model found dialog | Global | Both | Compose with AI, local model found | 1 | Model name, loaded context and output limit in words |
| `localModelOfferMode` | control | Local model found dialog | Global | Both | Compose with AI, local model found while the network mode is Offline or not chosen | 1 | MG-4279: says that using the model sets the network mode to "Local only", under which Claude Code is not used |
| `localModelOfferUse` | control | Local model found dialog | Global | Both | Compose with AI, local model found; default button (Enter) | 1 | "Use local model <name>": stores the connection with the derived parameters; nothing is sent |
| `localModelOfferBoth` | control | Local model found dialog | Global | Both | Compose with AI, local model found while Claude Code is turned on | 1 | MG-4279: the second answer, the local model and Claude Code (Approved remote); no answer is the default |
| `localModelOfferClaude` | control | Local model found dialog | Global | Both | Compose with AI, local model found; Alt+C | 1 | Opens Connect Claude instead |
| `localModelOfferCancel` | control | Local model found dialog | Global | Both | Compose with AI, local model found; Escape | 1 | Closes without connecting |
| `connectClaudeDialog` | control | Connect Claude dialog (start screen, File > Connect AI...) | Global | Both | Compose with AI or File > Connect AI..., when no local model is used | 1 | MG-587: one key field, the consent statement and Connect; newest Opus chosen automatically |
| `connectClaudeKey` | control | Connect Claude dialog | Global | Both | Connect Claude, Alt+K | 1 | MG-587: password field; the key is never shown again |
| `connectClaudeConsent` | control | Connect Claude dialog | Global | Both | Connect Claude | 1 | MG-587: what connecting allows, in words |
| `connectClaudeStatus` | control | Connect Claude dialog | Global | Both | Connect Claude; Tab reads the outcome | 1 | MG-587: checking, connected model or the typed error (redacted) |
| `connectClaudeConnect` | control | Connect Claude dialog | Global | Both | Connect Claude, Alt+C (never the default button) | 1 | MG-587: checks the key with the model list, then stores it and records consent |
| `connectClaudeCustody` | control | Connect Claude dialog | Global | Both | Connect Claude, after the key could not be kept safely | 1 | Shown only then: groups the question and its three choices |
| `connectClaudeCustodyQuestion` | control | Connect Claude dialog | Global | Both | Connect Claude, after the key could not be kept safely | 1 | Asks what to do when the key could not be kept safely; Cancel keeps nothing |
| `connectClaudeSessionOnly` | control | Connect Claude dialog | Global | Both | Connect Claude, after the key could not be kept safely, Alt+K | 1 | Keeps the key for this session only |
| `connectClaudeWorkOffline` | control | Connect Claude dialog | Global | Both | Connect Claude, after the key could not be kept safely, Alt+W | 1 | Keeps no key and contacts no AI provider |
| `connectClaudeUseLocal` | control | Connect Claude dialog | Global | Both | Connect Claude, after the key could not be kept safely, Alt+L | 1 | Keeps no key and opens the AI settings for a model on this computer |
| `connectClaudeClose` | control | Connect Claude dialog | Global | Both | Connect Claude; Escape (Stop while checking) | 1 | MG-587: cancels a running check first |
| `connectClaudeOpenAiSettings` | control | Connect Claude dialog | Global | Both | Connect Claude after a not-ready local detection, Alt+S | 2 | MG-828: opens the AI settings to fix the local model; the journey is withdrawn, nothing contacted |
| `connectClaudeComposeOffline` | control | Connect Claude dialog | Global | Both | Connect Claude after a not-ready local detection, Alt+F | 2 | MG-828: composes offline (announced); the journey is withdrawn, nothing contacted |
| `connectClaudeUseOffered` | control | Connect Claude dialog | Global | Both | Connect Claude, after a key without Opus access | 2 | MG-587: second explicit confirm for the best available model |
| `connectClaudeAdvanced` | control | Connect Claude dialog | Global | Both | Connect Claude, Alt+V after connecting | 2 | MG-588: shows every derived parameter with its source |
| `providerParametersPanel` | control | Connect Claude dialog, Advanced parameters | Global | Both | Connect Claude > Advanced parameters | 2 | MG-588: derived parameters, sources and overrides |
| `paramsRow_*` | control-family | Advanced parameters (one value cell per parameter) | Global | Both | Connect Claude > Advanced parameters | 2 | Dynamic family (MG-588) |
| `paramsSource_*` | control-family | Advanced parameters (one source cell per parameter) | Global | Both | Connect Claude > Advanced parameters | 2 | Dynamic family (MG-588): where each value came from |
| `paramsEdit_*` | control-family | Advanced parameters (one editor per overridable parameter) | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | Dynamic family (MG-588) |
| `paramsEdit_effort` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-588: effort override (empty = the model's own default) |
| `paramsEdit_structured_output` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-588: structured output override |
| `paramsEdit_tool_use` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-588: tool use override |
| `paramsRetirement` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-1362: the model's state and scheduled retirement date (UTC) from the saved provider metadata, with a changed date pointed out; read-only, selectable text |
| `paramsApply` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-588: validates and saves the overrides |
| `paramsReset` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-588: back to the automatic values |
| `paramsMessage` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters | 2 | MG-588: outcome of apply or reset, in words |
| `paramsLimitScope` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters | 2 | MG-4735: what the limits count, in words; read-only |
| `paramsNewCount` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters, then Tab | 2 | MG-4650: the counts of this song and this window start again at 0; what was spent stays spent |
| `paramsNewCountSays` | control | Advanced parameters | Global | Both | Connect Claude > Advanced parameters | 2 | MG-4650: what the button does, or why it can't, in words |
| `aiSongFlow` | control | AI composer, Compose with AI tab | Compose | AI-first | File > Compose with AI, or Compose with AI on the start screen | 1 | MG-592: the guided brief, plan, review, generate and approve steps; plans through the studio's AI connection |
| `aiVerbPanel` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 the AI verbs panel (Ask, Section edit, Global change, Create) |
| `aiVerbBackend` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 which AI the request goes to |
| `aiVerbKind` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 choice of verb |
| `aiVerbScope` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 the scope the request covers, beside the sentence |
| `aiVerbOccurrence` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 section occurrence of the scope |
| `aiVerbLanes` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 lane codes of a section edit |
| `aiVerbBarFrom` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 first bar of the scope |
| `aiVerbBarTo` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 last bar of the scope |
| `aiVerbSentence` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 the person's sentence, sent verbatim |
| `aiVerbFields` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 permitted fields of a global change |
| `aiVerbPrepare` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 builds the request and shows it before any send |
| `aiVerbQuestion` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 the one question asked before sending |
| `aiVerbChoices` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 answers to the question |
| `aiVerbAnswer` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 answers the question; nothing is sent |
| `aiVerbOutbound` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 the exact text that will be sent |
| `aiVerbSend` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 sends the shown text once |
| `aiVerbCancelSend` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 cancels a running send; nothing is written |
| `aiVerbAnswerText` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 the Ask answer with links to bars |
| `aiVerbWaiting` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4958 answers that wait for other branches |
| `aiVerbStatus` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 what happened, with the outcome code |
| `aiVerbOpenNetworkMode` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4279: shown when "Local only" refused the request; opens the network mode list, changes nothing |
| `aiVerbDifference` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3781 what an applied but unverified edit changed |
| `aiVerbReplyPlace` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3939 where the full text of a reply that was not used is; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiVerbReplyShow` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3939 shows or hides the full reply that was not used; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiVerbReplyCopy` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3939 copies the full reply that was not used; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiVerbReplyDelete` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3939 deletes the reply that was not used and its file, after a question; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiVerbReplyText` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3939 the full reply that was not used, read-only; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiAnswerSave` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 saves the AI's answer as a file that the person chooses; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiAnswerPutAside` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-5284 puts a stored answer aside: it isn't offered again, and its file stays until the person deletes it |
| `aiVerbPreview` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 preview of a kept result before Apply |
| `aiVerbPreviewText` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 changes per lane, boundary state, conflicts and unmet clauses |
| `aiVerbAcceptConflicts` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 accept boundary conflicts before Apply |
| `aiVerbApply` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 applies the kept result to the song |
| `aiVerbCancelResult` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3589 discards the kept result |
| `proofEPanel` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 proof E: sentence to song through an editable brief |
| `proofERoute` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 which AI the sends go to, or the announced offline route |
| `proofESentence` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 the sentence the brief is read from |
| `proofEBrief` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 the local brief, 0 calls, nothing sent |
| `proofEAiBrief` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 prepares the AI brief request, shown before any send |
| `proofEWrite` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Write from the brief: the writer request preview, or the announced offline song |
| `proofEOutbound` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 the exact text that will be sent |
| `proofESend` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 sends the shown text once |
| `proofEStop` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 stops a running send; nothing is resent |
| `proofECloseSend` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 M1 the person closes a send with no known outcome; never resent |
| `proofEResult` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 chart check and the brief comparison beside Apply |
| `proofEApply` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 the person's Apply of the kept song to the main line |
| `proofECancel` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 discards the result; the main line is unchanged |
| `proofEReplyFolder` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4046 opens the folder of the saved reply; shown only when a reply is saved |
| `briefEditor` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 the brief: Band, Feel, Form and Sound, marks as text |
| `briefProfile` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Band: the genre profile |
| `briefLanes` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Band: lanes with roles and ranges |
| `briefLocks` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Band: locked lanes the writer leaves empty |
| `briefEditorTempo` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Feel: tempo |
| `briefMetre` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Feel: metre map |
| `briefKey` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Feel: key |
| `briefSections` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Form: sections and bars |
| `briefKit` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-3603 Sound: the kit |
| `candidateFlowPanel` | control | Studio 2.0 AI composer dock, tab Kept candidates | Compose | Both | View menu > Panels > Composer session, then the Kept candidates tab | 2 | MG-3590 kept candidates of the song |
| `candidateFlowTable` | control | Studio 2.0 AI composer dock, tab Kept candidates | Compose | Both | View menu > Panels > Composer session, then the Kept candidates tab | 2 | MG-3590 candidates with source, tool, scope and state |
| `candidateFlowPreview` | control | Studio 2.0 AI composer dock, tab Kept candidates | Compose | Both | View menu > Panels > Composer session, then the Kept candidates tab | 2 | MG-3590 what Apply would change |
| `candidateFlowStatus` | control | Studio 2.0 AI composer dock, tab Kept candidates | Compose | Both | View menu > Panels > Composer session, then the Kept candidates tab | 2 | MG-3590 outcome of Apply, Discard or Undo apply |
| `statusBarFit` | control | Status bar (both shells) | Global | Both | Not a visible control: switches status-bar controls to short texts when the bar is crowded | 0 | MG-536 follow-up: full texts stay in the tooltip and the accessible description or name |
| `levelPresenter` | control | Main window (Studio 2.0 shell) | Global | Both | Not a visible control: applies the Simple or Professional level (header switch, Ctrl+Shift+L) | 0 | MG-602: view only; Professional items hidden at Simple keep their state |
| `experimentMonitor` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): the monitor window |
| `monitorFilter` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): filters the run queue by title |
| `monitorStateFilter` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): filters the run queue by state |
| `monitorRefresh` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): reads the experiment folder again |
| `monitorCancel` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): asks a queued or running run to stop |
| `monitorRollback` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): rolls a title back to a kept revision |
| `monitorStatus` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): status line |
| `monitorQueue` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): run queue |
| `monitorTabs` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): title detail tabs |
| `monitorSummary` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): title summary |
| `monitorRevisions` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): revision tree |
| `monitorDiff` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): protected diff of a revision |
| `monitorScores` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): score explanations |
| `monitorEvidence` | control | Experiment monitor window (`--monitor FOLDER`) | History | Both | Start the studio with --monitor and an experiment folder | 1 | MG-3635 (F26): evidence of a revision |
| `actionShowAlbum` | action | View > Panels > Album (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-1414: shows, raises and focuses `dockAlbum` |
| `dockAlbum` | dock | Studio 2.0 shell, bottom (Arrange, Professional level) | Arrange | Professional | View menu > Panels > Album; level switch | 2 | MG-1414 hosts `albumPanel` |
| `actionShowBoundaryCadences` | action | View > Panels > Boundary cadences (Studio 2.0 shell) | Arrange | Both | View menu > Panels | 2 | MG-3030: shows, raises and focuses `dockBoundaryCadences` |
| `dockBoundaryCadences` | dock | Studio 2.0 shell, bottom (Arrange, Professional level) | Arrange | Professional | View menu > Panels > Boundary cadences; level switch | 2 | MG-3030 hosts `boundaryCadencePanel`, tabbed with the Harmony lane |
| `actionShowPunchJoins` | action | View > Panels > Punch joins (Studio 2.0 shell) | Edit | Both | View menu > Panels | 2 | MG-3030: shows, raises and focuses `dockPunchJoins` |
| `dockPunchJoins` | dock | Studio 2.0 shell, right (Edit, Professional level) | Edit | Professional | View menu > Panels > Punch joins; level switch | 2 | MG-3030 hosts `punchJoinPanel`, tabbed with the Section inspector |
| `albumPanel` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 2 | MG-1414 the album panel over the studio album commands |
| `albumTrackList` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 2 | MG-1414 the album's tracks in order with key, tempo and whether each has music |
| `albumTitle` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 album title for Create |
| `actionShowFindingAudition` | action | View > Panels > Finding audition (Studio 2.0 shell) | Edit | Both | Ctrl+Alt+F; View menu > Panels | 1 | MG-3794: shows, raises and focuses `dockFindingAudition` |
| `dockFindingAudition` | dock | Studio 2.0 shell, right (Edit, Professional level) | Edit | Professional | View menu > Panels > Finding audition (Ctrl+Alt+F); level switch | 1 | MG-3794 hosts `findingAuditionPanel` |
| `findingAuditionPanel` | control | Studio 2.0 shell, Finding audition dock (MG-3794) | Edit | Both | View menu > Panels > Finding audition (Ctrl+Alt+F) | 1 | MG-3779 a finding heard before and after its repair |
| `findingAuditionList` | control | Studio 2.0 shell, Finding audition dock (MG-3794) | Edit | Both | View menu > Panels > Finding audition (Ctrl+Alt+F) | 1 | MG-3779 the findings of the song shown now |
| `findingAuditionButton` | control | Studio 2.0 shell, Finding audition dock (MG-3794) | Edit | Both | View menu > Panels > Finding audition (Ctrl+Alt+F) | 1 | MG-3779 loads the song and its repaired copy at the bars of the finding |
| `findingAuditionResult` | control | Studio 2.0 shell, Finding audition dock (MG-3794) | Edit | Both | View menu > Panels > Finding audition (Ctrl+Alt+F) | 1 | MG-3779 what is loaded, or why nothing was |
| `albumKeys` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 album keys for Create |
| `albumTrackMgl` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 MGL plan of the track to add |
| `albumTrackId` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 id of the track to add |
| `albumExportFolder` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 existing empty folder for Export |
| `albumCreate` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 creates the album (as `studio album create`) |
| `albumAddTrack` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 adds a track (as `studio album add-track`) |
| `albumOrder` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 proposes or stores the track order (as `studio album order`) |
| `albumCheck` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 checks the album (as `studio album check`); guards, not quality |
| `albumExport` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 3 | MG-1414 exports the album bundle (as `studio album export`) |
| `albumStatus` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 2 | MG-1414 result or refusal of the last album command |
| `boundaryCadencePanel` | control | Studio 2.0 shell, Boundary cadences dock (MG-3030) | Arrange | Both | View menu > Panels > Boundary cadences | 2 | MG-1420 section-end cadence labels (closing, open, unknown); MG-3030 hosts it in `dockBoundaryCadences` |
| `boundaryCadenceList` | control | Studio 2.0 shell, Boundary cadences dock (MG-3030) | Arrange | Both | View menu > Panels > Boundary cadences | 2 | MG-1420 section ends with their label |
| `boundaryCadenceDetail` | control | Studio 2.0 shell, Boundary cadences dock (MG-3030) | Arrange | Both | View menu > Panels > Boundary cadences | 2 | MG-1420 details of the selected boundary |
| `punchJoinPanel` | control | Studio 2.0 shell, Punch joins dock (MG-3030) | Edit | Both | View menu > Panels > Punch joins | 2 | MG-1420 pitches and leaps at both joins of the punch scope; MG-3030 hosts it in `dockPunchJoins` |
| `punchJoinText` | control | Studio 2.0 shell, Punch joins dock (MG-3030) | Edit | Both | View menu > Panels > Punch joins | 2 | MG-1420 the join report text |
| `albumLoopPanel` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 2 | MG-1596 autonomous album loop: runs offline, live view equals `studio auto album-status` |
| `albumLoopBrief` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 3 | MG-1596 album brief file |
| `albumLoopRun` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 3 | MG-1596 runs the album loop offline; nothing is sent |
| `albumLoopCurve` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 2 | MG-1596 anytime curve from the stored records |
| `albumLoopDecisions` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 2 | MG-1596 decision log from the stored records |
| `albumLoopFaults` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 2 | MG-1596 fault counts from the stored records |
| `albumLoopStatus` | control | Studio 2.0 shell, Roles dock, tab Album loop (MG-1596) | Compose | Both | View > Roles > Album loop | 2 | MG-1596 run state |
| `aiSongRoleChoices` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1589 the 20 role checkboxes; approval runs the chosen roles |
| `aiSongRolesTitle` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-3985 heading of the role checkboxes; says when the roles are those of the approval, or when the approval names none |
| `aiSongRolesGoTo` | control | Studio 2.0 AI composer dock, tab Compose with AI | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-4844 the AI that the roles ask |
| `roleChoice_` | control | Studio 2.0 AI composer dock, tab Compose with AI (one per role, `roleChoice_<role>`) | Compose | Both | View menu > Panels > Composer session, then the Compose with AI tab | 3 | MG-1589 one role's checkbox |
| `sessionToolTurns` | control | Composer session dock | Compose | Both | Compose workspace > Session panel | 3 | MG-1593 provider turns per role while role tools are on; tools off makes one turn per role |
| `recoveryConfirmDiscard` | control | Discard recovery journal confirmation > Discard | Global | Both | Recovery prompt > Discard... | 2 | MG-1632: the only control that deletes the journal |
| `recoveryConfirmKeep` | control | Discard recovery journal confirmation > Keep | Global | Both | Recovery prompt > Discard...; Enter, Escape or the close button | 2 | MG-1632: the default; keeps the journal |
| `archiveImportProgress` | control | Archive import progress window: step, percentage and Cancel | Global | Both | File > Import portable archive as new workspace | 2 | MG-3814: Cancel, Escape and the close button stop the import; nothing is created |
| `storageStatusLabel` | control | Status bar (free space and last saved) | Global | Both | Visible with a song workspace; Tab focus reads "Storage: ..." | 0 | MG-2808: free space, last saved time and version; low-space warning once per crossing |
| `autosaveStatusLabel` | control | Status bar (classic autosave) | Global | Both | Shown in the status bar when an autosave of a classic song fails; once per streak of failures | 0 | MG-3913: a failed classic autosave is shown once per streak of failures |
| `autosaveTooLargeNotice` | control | Notice window "Autosave is off for this song" (classic autosave) | Global | Both | Shown when the autosave of a classic song stops because the song is too large; once until an autosave works again | 0 | MG-4922: says that changes are not protected; it blocks nothing and closes with OK, Escape or the close button |
| `lockWarningBox` | control | Locked material warning before a tempo, metre or key change | Global | Both | Shown by a tempo, metre or key edit that reaches locked sections, regions or tracks | 2 | MG-2213: lists each affected lock; Cancel is the default and Escape |
| `lockWarningChange` | control | Locked material warning > Change anyway | Global | Both | Lock warning > Change anyway (Alt+A) | 2 | MG-2213: applies the change; locks stay as they are |
| `mgFocusRing` | control | Drawn around the control that has keyboard focus (every window) | Global | Both | Shown automatically when focus moves by keyboard (Tab, Shift+Tab, F6); not a control of its own; it gets no focus and no clicks | 0 | MG-2557: keyboard focus ring (a QFocusFrame, no accessible name of its own) |
| `aiAnswerBox` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 the answer as it came, where it is and how to save it; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiAnswerDropBox` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 question before an answer that only the window holds is lost: save as a file, discard or go back; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiAnswerPrivate` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 whether the answer holds private parts, before it is saved as a file; MG-5292 the same in the tabs Session and Compose with AI for an answer that the song could not store |
| `aiRequestRunsBox` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 question before the window closes while a paid request runs |
| `aiVerbCopyNotice` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 says before Send whether the open song keeps a copy of the request and the answer |
| `proofECopyNotice` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 the same line for the brief part of the panel |
| `proofEBriefAnswerBox` | control-family | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 the answer that filled in the brief |
| `proofEAnswerBox*` | control-family | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-4260 one box for each answer of a Write that no file holds in full |
| `aiPinnedModelStatus` | control | AI settings window, Claude API key group | Global | Both | Status bar > AI settings | 1 | MG-4318 the pinned model and whether it is used |
| `aiPrivacyNoticeTimer` | control | AI settings window, what is sent and to whom group | Global | Both | Status bar > AI settings | 1 | MG-3942 not a visible control: looks whether the notice is still current |
| `aiPrivacyRefresh` | control | AI settings window, what is sent and to whom group | Global | Both | Status bar > AI settings | 1 | MG-3942 reads the notice again from the current settings |
| `aiPrivacyStale` | control | AI settings window, what is sent and to whom group | Global | Both | Status bar > AI settings | 1 | MG-3942 says that the notice is out of date |
| `albumBoundaryList` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 2 | MG-3946 the section boundaries of the selected track; selecting one plays its range |
| `albumLoopNotes` | control | Studio 2.0 shell, Album dock (MG-1414) | Arrange | Both | View menu > Panels > Album | 2 | MG-4262 missing songs and warnings of the album loop |
| `candidateEditWindow` | control | Separate window of a kept candidate (composer workbench) | Compose | Both | Compose workspace > Workbench > Kept candidates > Edit as child | 2 | MG-4145 piano roll of a kept candidate; the changes are kept as a child |
| `candidateEditStatus` | control | Separate window of a kept candidate (composer workbench) | Compose | Both | Compose workspace > Workbench > Kept candidates > Edit as child | 2 | MG-4145 whether the child was kept, with the reason |
| `developAnswer` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-4151 answers the chosen bars at a later bar as a proposal |
| `developAnswerFrom` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-4151 first bar that the answer repeats |
| `developAnswerTo` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-4151 last bar that the answer repeats |
| `developAnswerAt` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-4151 bar where the answer starts |
| `developAnswerInterval` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-4151 how far the answer is moved up or down, in semitones |
| `developAnswerReport` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab, under the first-song page | 1 | MG-4151 relation report of the answer |
| `developEditReport` | control | Studio 2.0 shell, Compose workspace, Develop an idea | Compose | Both | Compose tab > Develop an idea | 0 | MG-3022 what the last accept changed, in words |
| `payloadExcludedTitle` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | MG-3941 heading of the bars left out of the request |
| `payloadExcludedBars` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | MG-3941 the bars left out of the request, with the reason |
| `payloadExcludedText` | control | Payload inspector dialog (modal, before a request when enabled) | Global | Both | Appears before a provider request when 'Show the payload before sending' is on; Provider studio > Transcripts and sharing | 0 | MG-3941 what the left out bars mean for the request |
| `promptTemplateScreening` | control | Not yet placed (prompt template panel, MG-449) | Compose | Both | Compose workspace > Brief > Templates once the studio shell hosts it (MG-402..406) | 2 | MG-3944 screening result of the selected template; not docked yet |
| `providerReasoningVerdict` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-3943 whether the last call used the reasoning setting |
| `studioPricesNote` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4318 says that typed prices are not used before Apply prices |
| `studioLimitsLost` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4379 names saved limits that cannot be read |
| `studioLimitScope` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4735: what the limits count, in words; read-only |
| `studioLimitsRefused` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4692 names typed limits that were not taken |
| `studioConfirmLimits` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4379 takes the limits shown here; until then nothing is sent |
| `studioPayloadLost` | control | Provider studio dock | Global | Both | Header provider status > Provider studio; View menu > Provider studio | 3 | MG-4379 the saved payload choice cannot be read, so the payload is shown |
| `resumeChoice` | control | Composer session, question before Resume | Compose | Both | Header > Session controls > Resume | 1 | MG-3940 the items that will continue from the saved records |
| `revisionRequestModelChange` | control | View > Compare candidates > Revision (Compare dock) | Compose | Both | View menu > Compare candidates > Revision tab | 2 | MG-3945 says that the model of the role changed since the candidate was made |
| `sessionAnswerDropBox` | control | Main window (question before it closes or opens another song) | Global | Both | Shown when the window closes while the composer session holds AI work | 0 | MG-4399 question before an AI answer or a rejection (MG-2900) that could not be saved is lost |
| `sessionRequestRunsBox` | control | Main window (question before it closes or opens another song) | Global | Both | Shown when the window closes while the composer session holds AI work | 0 | MG-4399 question before the window closes while a request of the session runs |
| `transcriptDeleteRecordsButton` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | MG-4207 deletes the records of AI exchanges; asks first |
| `transcriptEmptyLabel` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | MG-4207 why the list is empty |
| `transcriptRecordsLabel` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | MG-4207 how many records of AI exchanges the song holds |
| `transcriptOutsideLabel` | control | Transcripts dialog (Tools > Transcripts, workspace projects) | Global | Professional | Tools menu > Transcripts; command search | 3 | MG-5040 records outside the song that Delete all records leaves |
| `workspaceTranscriptExpiryTimer` | control | Main window (no visible widget) | Global | Both | Runs while the window is open | 0 | MG-4207 not a visible control: removes expired song transcripts every hour |
| `aiLocalGrammarServer` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, then Tab | 1 | the person says that the local server accepts a GBNF grammar; the program does not test it |
| `aiLocalGrammarPlans` | control | AI settings window, local model group | Global | Both | Status bar > AI settings, then Tab | 1 | the local model may only write plans that follow the MGL grammar; a model that takes no grammar is refused |
| `aiVerbModelNote` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-1329 says that another model than the asked one wrote the answer; hidden otherwise |
| `proofEModelNote` | control | Studio 2.0 AI composer dock, tab AI verbs | Compose | Both | View menu > Panels > Composer session, then the AI verbs tab | 2 | MG-1329 the same line for the brief part of the panel |
| `approvalInboxEdit` | control | Approval inbox panel | Compose | Both | Compose workspace > Review > Approval inbox | 2 | MG-2468 opens a copy of the selected candidate for changes before the decision (Alt+I) |
| `approvalInboxDiscard` | control | Approval inbox panel | Compose | Both | Compose workspace > Review > Approval inbox | 2 | MG-2468 discards the selected edit; the candidate of the role still waits (Alt+Y) |
| `approvalInboxEditDialog` | control | Edit candidate dialog | Compose | Both | Compose workspace > Review > Approval inbox > Edit candidate | 3 | MG-2468 the candidate copy; the open song is not changed |
| `approvalInboxEditDocument` | control | Edit candidate dialog (no visible widget) | Compose | Both | Compose workspace > Review > Approval inbox > Edit candidate | 3 | MG-2468 not a visible control: the document of the copy |
| `approvalInboxEditRoll` | control | Edit candidate dialog | Compose | Both | Compose workspace > Review > Approval inbox > Edit candidate | 3 | MG-2468 piano roll of the candidate copy |
| `approvalInboxEditButtons` | control | Edit candidate dialog | Compose | Both | Compose workspace > Review > Approval inbox > Edit candidate | 3 | MG-2468 Save and Cancel |
| `keptEditBox` | control | Question about edits that were not saved | Global | Both | Shown when a song with unsaved edits of an earlier session is opened | 0 | names the edits and offers four ways to go on |
| `keptPutBackButton` | control | Question about edits that were not saved | Global | Both | Shown when a song with unsaved edits of an earlier session is opened | 0 | puts the edits back; the default |
| `keptSaveFileButton` | control | Question about edits that were not saved | Global | Both | Shown when a song with unsaved edits of an earlier session is opened | 0 | saves the edited song as a file |
| `keptLaterButton` | control | Question about edits that were not saved | Global | Both | Shown when a song with unsaved edits of an earlier session is opened | 0 | keeps the edits and asks again when the song is opened the next time |
| `keptDiscardButton` | control | Question about edits that were not saved | Global | Both | Shown when a song with unsaved edits of an earlier session is opened | 0 | asks once more before it discards |
| `keptEditDiscardBox` | control | Question before unsaved edits are discarded | Global | Both | Edits that were not saved > Discard... | 1 | says that the edits are in no version and that this cannot be undone |
| `keptConfirmDiscardButton` | control | Question before unsaved edits are discarded | Global | Both | Edits that were not saved > Discard... | 1 | the only control that discards the edits |
| `keptConfirmKeepButton` | control | Question before unsaved edits are discarded | Global | Both | Edits that were not saved > Discard... | 1 | the default; keeps the edits |
| `rollKeepDragDirection` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > Keep the first drag direction | 2 | MG-1564 a dragged note keeps the direction it was moved in first, on or off |
| `rollVoiceFindings` | control | Studio 2.0 shell, Edit workspace > Layered roll, right end of the editor tab row > More menu | Edit | Both | Edit tab > More > List voice-leading findings | 2 | shows the list of voice-leading findings, on or off |
| `openApiCallsBox` | control | Message box when a song opens and earlier Claude API requests have no closed record | Global | Both | Shown once the song has finished opening (every song-opening step), before the AI panels accept input | 0 | MG-4716: names the requests whose record wasn't closed, by group; OK only; nothing is sent again |
| `textOnlyHereBox` | control | Message box when a typed text has no song or could not be stored with it | Global | Both | Shown when the song closes or another song opens | 0 | MG-4942: names the file the text went into, or asks about it |
| `cliKeptReplies` | control | Claude Code replies dialog | Global | Both | Tools menu > Claude Code replies; command search | 2 | MG-4903 |
| `cliKeptRepliesNote` | control | Claude Code replies dialog: note | Global | Both | Tools menu > Claude Code replies; command search | 2 | MG-4903, text only |
| `cliKeptRepliesList` | control | Claude Code replies dialog: kept answers, newest first | Global | Both | Tools menu > Claude Code replies; command search | 2 | MG-4903 |
| `cliKeptRepliesPlace` | control | Claude Code replies dialog: where the answers are kept | Global | Both | Tools menu > Claude Code replies; command search | 2 | MG-4903, text only |
| `cliKeptRepliesText` | control | Claude Code replies dialog: text of the chosen answer | Global | Both | Tools menu > Claude Code replies; command search | 3 | MG-4903 |
| `cliKeptRepliesCopy` | control | Claude Code replies dialog: Copy | Global | Both | Tools menu > Claude Code replies; command search | 3 | MG-4903 copies the chosen answer |
