# Panel reference (MG-605)

Generated from [ia-catalogue.json](../../../../../../resources/ux/ia-catalogue.json) by `mg_repo_check panel-reference --write`;
do not edit by hand. CTest `docs.panel_reference` fails when an entry is missing, extra or out of date.
One entry for every page, window area, panel (dock or dock tab) and window of the studio: what it does, when
you need it, where it lives on the Studio tab pages and in the Panels tab, and its keys. "Today" is the state
the catalogue records; "Moved by" names the Round 4 feature that places it. Design:
[information-architecture.md](../../../../../../docs/lab/engineering/rounds/round4/ux/information-architecture.md).

## Studio pages

| Page | Key | Purpose |
|---|---|---|
| Create | Ctrl+1 | AI song flow first (brief, plan, run, progress), with the offline path beside it. |
| Edit | Ctrl+2 | Notes and chords: layered piano roll, tracks, inspector, locks, AI actions on a selection. |
| Arrange | Ctrl+3 | Sections, tracks, instruments, mixer, lanes and templates on the timeline. |
| Review | Ctrl+4 | Decide: approvals, compare, quality, alternatives, AI findings and history. |

## Panels tab

Every panel has one anchor group in the Panels tab.

| Group | Purpose | Panels |
|---|---|---|
| Create and AI composer | Brief, plan, run and advanced creation tools. | [MGL plan](#ref-dock-dockmgl), [Generators](#ref-dock-dockgenerators), [AI composer](#ref-dock-dockcomposer), [Composer session](#ref-tab-dockcomposer-session), [Compose with AI steps](#ref-tab-dockcomposer-ai-song), [Brief](#ref-tab-dockcomposer-brief), [Templates](#ref-tab-dockcomposer-templates), [Prompt history](#ref-tab-dockcomposer-history), [Plan card](#ref-tab-dockcomposer-plan-card), [Plan editor](#ref-tab-dockcomposer-plan-editor), [Region instructions](#ref-tab-dockcomposer-regions), [Inline correction](#ref-tab-dockcomposer-correction), [Run policy](#ref-tab-dockcomposer-run-policy), [Run controls](#ref-tab-dockcomposer-run-controls), [Next step](#ref-tab-dockcomposer-next-step), [Offline fallback](#ref-tab-dockcomposer-offline-fallback), [AI verbs](#ref-tab-dockcomposer-ai-verbs), [Kept candidates](#ref-tab-dockcomposer-kept-candidates), [Song factory](#ref-tab-dockcomposer-song-factory) |
| Edit | Note, chord and track editing panels. | [Tracks](#ref-dock-docktracks), [Chords](#ref-dock-dockchords), [Punch joins](#ref-dock-dockpunchjoins), [Context inspector](#ref-dock-dockinspector), [Finding audition](#ref-dock-dockfindingaudition), [Region locks](#ref-panel-regionlockpanel) |
| Arrange and sound | Sections, tracks, lanes, instruments and mixing. | [Sound (instrument preview)](#ref-dock-instrumentpreviewdock), [Instrument browser](#ref-dock-instrumentbrowserdock), [Track mixer](#ref-dock-trackmixerdock), [Energy curve](#ref-dock-dockenergycurve), [Harmony lane](#ref-dock-dockharmonylane), [Motif lane](#ref-dock-dockmotiflane), [Album](#ref-dock-dockalbum), [Boundary cadences](#ref-dock-dockboundarycadences), [Section inspector](#ref-dock-docksectionedit), [Track manager](#ref-dock-docktrackmanager), [Arrangement templates](#ref-panel-arrangementtemplatepanel) |
| Review and compare | Proposals, candidates, quality and alternatives. | [Quality](#ref-dock-dockquality), [Alternatives (Variations)](#ref-dock-dockvariations), [Evaluation](#ref-dock-dockevaluation), [Compare candidates](#ref-dock-dockcompare), [Composer workbench](#ref-tab-dockcomposer-workbench), [Approvals](#ref-tab-dockcomposer-approvals), [Proposal details](#ref-tab-dockcomposer-proposal), [Variant generation](#ref-tab-dockcomposer-variants), [Candidates](#ref-tab-dockcompare-browser), [Differences](#ref-tab-dockcompare-diff), [Side by side](#ref-tab-dockcompare-side-by-side), [A/B listening](#ref-tab-dockcompare-ab), [Metric comparison](#ref-tab-dockcompare-metrics), [Candidate notes](#ref-tab-dockcompare-notes), [Preferences](#ref-tab-dockcompare-preferences), [Revision requests](#ref-tab-dockcompare-revision), [Ranking](#ref-tab-dockcompare-ranking), [Timeline comparison](#ref-panel-timelinecomparepanel) |
| AI roles | What each AI role is doing and did. | [Roles](#ref-dock-dockroles), [Role catalogue](#ref-tab-dockroles-catalog), [Task cards](#ref-tab-dockroles-cards), [Progress map](#ref-tab-dockroles-progress), [Filters](#ref-tab-dockroles-filters), [Role settings](#ref-tab-dockroles-settings), [Review coverage](#ref-tab-dockroles-coverage), [Queue](#ref-tab-dockroles-queue), [Findings](#ref-tab-dockroles-findings), [Hand-offs](#ref-tab-dockroles-handoffs), [Conflicts](#ref-tab-dockroles-conflicts), [Results](#ref-tab-dockroles-results), [Stage history](#ref-tab-dockroles-stages), [Album loop](#ref-tab-dockroles-album-loop), [AI work overlay](#ref-panel-agentoverlaypanel) |
| AI setup and cost | Providers, consent, budgets and cost. | [AI providers](#ref-dock-dockproviders), [AI setup (Models)](#ref-tab-dockproviders-setup), [Provider studio](#ref-tab-dockproviders-providerstudio), [Cost and tokens](#ref-tab-dockcomposer-cost-tokens) |
| Song, files and history | Library, backups and versions. | [Library](#ref-dock-docklibrary) |
| Status and tasks | Background jobs and notifications. | [Jobs](#ref-dock-dockjobs), [AI activity](#ref-dock-dockaiactivity), [Notifications](#ref-dock-docknotifications) |

## Start

<a id="ref-page-start"></a>
### Start screen

- **Id:** `page:start` (page)
- **What it does:** First screen: compose with AI (recommended), compose offline, open a recent song; shows the connection state.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The start screen; region: screen
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Shown at start; Enter picks the focused choice
- **Help line:** Start here: compose with AI, compose offline, or open a recent song. Nothing connects until you choose AI and agree.
- **Today:** Start screen shown on launch when no song is open, and File > Start screen... (MG-586)
- **Moved by:** MG-586

<a id="ref-dock-docklibrary"></a>
### Library

- **Id:** `dock:dockLibrary` (panel (dock))
- **What it does:** Songs stored on this computer: open, search, delete.
- **When you need it:** Sometimes; task: song; for new user, composer
- **On the Studio tab:** The start screen; region: recent songs
- **In the Panels tab:** Group Song, files and history
- **Keys:** On the start screen, Tab to the list
- **Help line:** Your songs on this computer. Open one to continue; deleting asks first.
- **Today:** Shown on the Review > History page (both levels) (MG-596)
- **Moved by:** MG-586

<a id="ref-dialog-qfiledialog-choose-a-backup-folder"></a>
### Choose a backup folder

- **Id:** `dialog:QFileDialog:Choose a backup folder` (window or dialog)
- **What it does:** Pick the backup to restore.
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, R
- **Help line:** Pick the backup folder to restore from.
- **Today:** File > Restore Backup
- **Moved by:** MG-586

<a id="ref-dialog-importpreviewdialog"></a>
### Import preview

- **Id:** `dialog:ImportPreviewDialog` (window or dialog)
- **What it does:** See the role of each part and choose the lead before the import.
- **When you need it:** Sometimes; task: song; for composer, new user
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, P
- **Help line:** Check what each part is and choose the lead. Nothing changes until you accept.
- **Today:** File > Import MIDI...
- **Moved by:** MG-586

<a id="ref-dialog-qfiledialog-import-midi"></a>
### Import MIDI file

- **Id:** `dialog:QFileDialog:Import MIDI` (window or dialog)
- **What it does:** Pick the MIDI file to import.
- **When you need it:** Sometimes; task: song; for composer, new user
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, P
- **Help line:** Pick the MIDI file to bring in.
- **Today:** File > Import MIDI...
- **Moved by:** MG-586

<a id="ref-dialog-qfiledialog-choose-a-portable-archive"></a>
### Choose a portable archive

- **Id:** `dialog:QFileDialog:Choose a portable archive` (window or dialog)
- **What it does:** Pick an archive to import.
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, I
- **Help line:** Pick the archive file to import.
- **Today:** File > Import Portable Archive
- **Moved by:** MG-586

<a id="ref-dialog-qfiledialog-folder-for-the-new-song"></a>
### Folder for the new song

- **Id:** `dialog:QFileDialog:Folder for the new song` (window or dialog)
- **What it does:** Folder of a new song workspace.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The start screen; region: compose offline
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, W
- **Help line:** Choose where the new song is kept.
- **Today:** New song wizard
- **Moved by:** MG-586

<a id="ref-dialog-qfiledialog-new-song-workspace-folder"></a>
### New song workspace folder

- **Id:** `dialog:QFileDialog:New song workspace folder` (window or dialog)
- **What it does:** Target folder for a restored or imported song.
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, R or Alt+F, I
- **Help line:** Choose the folder for the restored or imported song.
- **Today:** Restore backup / import archive
- **Moved by:** MG-586

<a id="ref-dialog-qfiledialog-open-project"></a>
### Open project

- **Id:** `dialog:QFileDialog:Open project` (window or dialog)
- **What it does:** Pick a song file to open.
- **When you need it:** Every session; task: song; for new user, composer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+O
- **Help line:** Pick the song to open.
- **Today:** File > Open
- **Moved by:** MG-586

<a id="ref-dialog-qinputdialog-restore-backup"></a>
### Restore backup (choose the copy)

- **Id:** `dialog:QInputDialog:Restore backup` (window or dialog)
- **What it does:** Pick a copy made before a file upgrade, or choose a backup folder (MG-1394).
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, R
- **Help line:** Shown only when the song has copies from before a file upgrade; the first row chooses a backup folder.
- **Today:** File > Restore Backup as New Workspace...
- **Moved by:** MG-586

<a id="ref-dialog-qmessagebox-delete-composition"></a>
### Delete composition

- **Id:** `dialog:QMessageBox:Delete composition` (window or dialog)
- **What it does:** Confirm deleting a song from the library.
- **When you need it:** Rarely; task: song; for new user, composer
- **On the Studio tab:** The start screen; region: recent songs
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Delete on a selected song
- **Help line:** Confirms that you want to delete this song from the library.
- **Today:** Library > Delete
- **Moved by:** MG-586

<a id="ref-dialog-qmessagebox-import-portable-archive"></a>
### Import portable archive (result)

- **Id:** `dialog:QMessageBox:Import portable archive` (window or dialog)
- **What it does:** Archive imported or refused.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, I
- **Help line:** Tells you whether the archive was imported, or why not.
- **Today:** File > Import Portable Archive
- **Moved by:** MG-586

<a id="ref-dialog-qmessagebox-recover"></a>
### Recover

- **Id:** `dialog:QMessageBox:Recover` (window or dialog)
- **What it does:** Offer recovery of interrupted work at start.
- **When you need it:** Rarely; task: song; for new user, composer
- **On the Studio tab:** The start screen; region: recovery
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Shown at start
- **Help line:** Work was interrupted last time. Recover it, or look at it first; nothing is sent again by itself.
- **Today:** At start after an interruption
- **Moved by:** MG-586

<a id="ref-dialog-qmessagebox-restore-backup"></a>
### Restore backup (result)

- **Id:** `dialog:QMessageBox:Restore backup` (window or dialog)
- **What it does:** Backup restored or refused.
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The start screen; region: open
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, R
- **Help line:** Tells you whether the backup was restored, or why not.
- **Today:** File > Restore Backup
- **Moved by:** MG-586

<a id="ref-dialog-qmessagebox-settings-file-damaged"></a>
### Settings file damaged

- **Id:** `dialog:QMessageBox:Settings file damaged` (window or dialog)
- **What it does:** Tell at start that the settings file could not be read.
- **When you need it:** Rarely; task: song; for new user, composer
- **On the Studio tab:** The start screen; region: recovery
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Shown at start
- **Help line:** The settings file could not be read. The message says what became of it.
- **Today:** At start when the settings file is damaged
- **Moved by:** MG-586

<a id="ref-dialog-quickstartwizard"></a>
### New song wizard

- **Id:** `dialog:QuickStartWizard` (window or dialog)
- **What it does:** Steps to create a song workspace; offline by default.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The start screen; region: compose offline
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, W
- **Help line:** Create a new song in a few steps. It is saved before anything is generated.
- **Today:** File > New song
- **Moved by:** MG-586

## Create

<a id="ref-page-compose"></a>
### Create page (today Compose workspace)

- **Id:** `page:compose` (page)
- **What it does:** Describe a song and create it; the AI-first first-song flow (MG-394) grows into the AI song flow.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1)
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1
- **Help line:** Describe the song you want and create it with AI, or offline. Progress shows real task states only.
- **Today:** Create page (Ctrl+1): Compose with AI card first (it opens the AI composer), the offline form beside it (MG-596)
- **Moved by:** MG-592

<a id="ref-dock-dockcomposer"></a>
### AI composer

- **Id:** `dock:dockComposer` (panel (dock))
- **What it does:** Brief, plan, session, proposals and run controls of AI composition (MG-399, MG-465).
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1)
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1
- **Help line:** Everything for composing with AI: describe the song, review the plan, run and follow the work.
- **Today:** Shown on the Create page at the professional level, and at both levels by the Create page card Compose with AI (MG-596)
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-session"></a>
### Composer session

- **Id:** `tab:dockComposer/session` (panel (tab inside a dock))
- **What it does:** In-memory role session from a brief with staged changes to approve (older composer surface); the musical tools switch lets roles use tools (MG-611).
- **When you need it:** Sometimes; task: create; for composer, reviewer
- **On the Studio tab:** The Create page (Ctrl+1); region: session
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then Session
- **Help line:** Run the AI roles on a brief without a song workspace. With tools on, roles may use musical tools (about 2x the cost). Changes apply only when you approve them.
- **Today:** AI composer > Session (classic: dock)
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-ai-song"></a>
### Compose with AI steps

- **Id:** `tab:dockComposer/ai_song` (panel (tab inside a dock))
- **What it does:** The guided AI song steps and their status; Continue offline when AI is not available.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1)
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1
- **Help line:** Follow the steps: brief, AI plan, review, generate, approve. If AI is not available you can continue offline.
- **Today:** AI composer > Compose with AI
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-brief"></a>
### Brief

- **Id:** `tab:dockComposer/brief` (panel (tab inside a dock))
- **What it does:** Write the song brief (prompt and musical settings); store it and plan.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: brief
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1
- **Help line:** Describe the song: style, mood, length, instruments. The brief is saved before anything is planned or sent.
- **Today:** AI composer > Brief
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-templates"></a>
### Templates

- **Id:** `tab:dockComposer/templates` (panel (tab inside a dock))
- **What it does:** Start a brief from a template.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The Create page (Ctrl+1); region: brief
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then Templates
- **Help line:** Start a brief from a ready-made template. Replacing a brief you wrote asks first.
- **Today:** AI composer > Templates
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-history"></a>
### Prompt history

- **Id:** `tab:dockComposer/history` (panel (tab inside a dock))
- **What it does:** Earlier briefs and requests of this song; reuse or delete.
- **When you need it:** Sometimes; task: create; for composer
- **On the Studio tab:** The Create page (Ctrl+1); region: brief
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then History
- **Help line:** Earlier briefs and requests for this song. Reuse one as a starting point; deleting asks first.
- **Today:** AI composer > History
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-plan-card"></a>
### Plan card

- **Id:** `tab:dockComposer/plan_card` (panel (tab inside a dock))
- **What it does:** Summary of the song plan from the brief; edit plan.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: plan
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then Plan
- **Help line:** A short summary of the planned song: sections, tracks and roles. Open it in the plan editor to change it.
- **Today:** AI composer > Plan card
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-plan-editor"></a>
### Plan editor

- **Id:** `tab:dockComposer/plan_editor` (panel (tab inside a dock))
- **What it does:** Edit the plan draft in detail and save it.
- **When you need it:** Sometimes; task: create; for composer
- **On the Studio tab:** The Create page (Ctrl+1); region: plan
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then Edit plan
- **Help line:** Change the plan in detail before work starts. The plan is stored only when you save it.
- **Today:** AI composer > Plan editor
- **Moved by:** MG-593

<a id="ref-tab-dockcomposer-run-policy"></a>
### Run policy

- **Id:** `tab:dockComposer/run_policy` (panel (tab inside a dock))
- **What it does:** Mode (guided, collaborative, autonomous), budget and limits of a session.
- **When you need it:** Sometimes; task: create; for composer, reviewer
- **On the Studio tab:** The Create page (Ctrl+1); region: run settings
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then Run settings
- **Help line:** Choose how the AI works: guided, collaborative or autonomous on a draft, and its budget.
- **Today:** AI composer > Run policy
- **Moved by:** MG-592

<a id="ref-tab-dockcomposer-run-controls"></a>
### Run controls

- **Id:** `tab:dockComposer/run_controls` (panel (tab inside a dock))
- **What it does:** Start, pause, resume and cancel a session; promote a draft.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1, then Start
- **Help line:** Start, pause, resume or cancel the AI work. A draft joins the song only when you promote it.
- **Today:** AI composer > Run controls
- **Moved by:** MG-595

<a id="ref-tab-dockcomposer-next-step"></a>
### Next step

- **Id:** `tab:dockComposer/next_step` (panel (tab inside a dock))
- **What it does:** The one next action of the session.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+1
- **Help line:** Tells you what to do next in the AI work, for example review two proposals.
- **Today:** AI composer > Next step
- **Moved by:** MG-595

<a id="ref-tab-dockcomposer-offline-fallback"></a>
### Offline fallback

- **Id:** `tab:dockComposer/offline_fallback` (panel (tab inside a dock))
- **What it does:** Continue failed provider work offline, chosen by the person.
- **When you need it:** Sometimes; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: fallback notice
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Shown on the Create page when needed
- **Help line:** When the AI cannot continue, you can carry on offline. The studio says so; it never switches by itself.
- **Today:** AI composer > Offline fallback
- **Moved by:** MG-590

<a id="ref-tab-dockcomposer-ai-verbs"></a>
### AI verbs

- **Id:** `tab:dockComposer/ai_verbs` (panel (tab inside a dock))
- **What it does:** Ask about, edit part of, change or create a song with the chosen AI; the person sees what is sent and applies every result.
- **When you need it:** Every session; task: create; for new user, composer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: ai verbs
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Prepare send, then Send; Apply or Cancel the result
- **Help line:** Write one sentence, choose what the AI should do and which bars, check the text that will be sent, then send it once. Nothing changes until you apply the result.
- **Today:** AI composer > AI verbs
- **Moved by:** MG-596

<a id="ref-tab-dockcomposer-kept-candidates"></a>
### Kept candidates

- **Id:** `tab:dockComposer/kept_candidates` (panel (tab inside a dock))
- **What it does:** Every kept candidate of the song with its source and state; apply after seeing the changes, discard, or undo an applied one.
- **When you need it:** Sometimes; task: create; for new user, composer, reviewer; a primary task
- **On the Studio tab:** The Create page (Ctrl+1); region: ai verbs
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Select a row, then Apply, Discard or Undo apply
- **Help line:** Results from the AI and tools wait here. Apply shows what changes first; Undo apply returns the song to the version before.
- **Today:** AI composer > Kept candidates
- **Moved by:** MG-596

<a id="ref-tab-dockcomposer-song-factory"></a>
### Song factory

- **Id:** `tab:dockComposer/song_factory` (panel (tab inside a dock))
- **What it does:** Make and check brief pools, read each brief's outbound text, plan, approve and run a batch of songs, and review the song folders.
- **When you need it:** Rarely; task: create; for composer, reviewer
- **On the Studio tab:** The Create page (Ctrl+1); region: ai verbs
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Alt+M makes the plan, Alt+W approves it, Alt+B starts, Alt+S pauses, Alt+O stops
- **Help line:** Runs many songs from a pool of briefs with the same runner as the factory commands. Nothing is sent until you approve the plan you read.
- **Today:** AI composer > Song factory
- **Moved by:** MG-596

<a id="ref-tab-dockroles-progress"></a>
### Progress map

- **Id:** `tab:dockRoles/progress` (panel (tab inside a dock))
- **What it does:** Track by section map of task states.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Which part of the song each task works on and its real state. No invented progress.
- **Today:** Roles > Progress map
- **Moved by:** MG-595

<a id="ref-tab-dockroles-queue"></a>
### Queue

- **Id:** `tab:dockRoles/queue` (panel (tab inside a dock))
- **What it does:** Queued tasks of the session; reorder, hold.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Tasks waiting to run. Hold or reorder them.
- **Today:** Roles > Queue
- **Moved by:** MG-595

<a id="ref-dialog-compositionwizard"></a>
### New composition

- **Id:** `dialog:CompositionWizard` (window or dialog)
- **What it does:** Every composition setting, optional planning with a configured local model.
- **When you need it:** Sometimes; task: create; for composer, producer
- **On the Studio tab:** The Create page (Ctrl+1); region: more options
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+G
- **Help line:** Set every composition option before generating.
- **Today:** Generate > Compose
- **Moved by:** MG-592

<a id="ref-dialog-factoryaskview"></a>
### Make a batch of songs

- **Id:** `dialog:FactoryAskView` (window or dialog)
- **What it does:** Plan N songs of one kind from a Create sentence, approve the plan once, make the pilot songs, then release the rest; pause, stop and open songs.
- **When you need it:** Rarely; task: create; for composer, producer
- **On the Studio tab:** The Create page (Ctrl+1); region: ai verbs
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+A approves, Alt+E releases, Alt+P pauses, Alt+T stops, Alt+O opens a song
- **Help line:** Nothing is sent until you approve the plan shown here; the pilot songs come first and the rest wait for Release.
- **Today:** Compose page > Create sentence such as make 12 funk songs, with Claude Code chosen
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-save-the-ai-s-answer"></a>
### Save the AI's answer

- **Id:** `dialog:QFileDialog:Save the AI's answer` (window or dialog)
- **What it does:** Save a paid AI answer that is only in the window as a text file.
- **When you need it:** Rarely; task: create; for new user, composer
- **On the Studio tab:** The Create page (Ctrl+1); region: ai verbs
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Tab to Save as a file... in the answer box, then Enter
- **Help line:** Choose where to save the full text of the answer. The song does not change.
- **Today:** AI composer > the answer box > Save as a file
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-run-folder"></a>
### Run folder

- **Id:** `dialog:QFileDialog:Run folder` (window or dialog)
- **What it does:** Choose the run folder of the Song factory.
- **When you need it:** Rarely; task: create; for composer, reviewer
- **On the Studio tab:** The Create page (Ctrl+1); region: ai verbs
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+W in the Song factory tab
- **Help line:** The folder that holds one batch run and its songs.
- **Today:** AI composer > Song factory
- **Moved by:** MG-596

<a id="ref-dialog-qmessagebox-cancel-run"></a>
### Cancel run

- **Id:** `dialog:QMessageBox:Cancel run` (window or dialog)
- **What it does:** Confirm cancelling an AI run.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1, then Cancel
- **Help line:** Confirms that you want to stop the AI work. Finished results are kept.
- **Today:** Run controls > Cancel
- **Moved by:** MG-595

<a id="ref-dialog-qmessagebox-delete-this-request"></a>
### Delete this request?

- **Id:** `dialog:QMessageBox:Delete this request?` (window or dialog)
- **What it does:** Confirm deleting a stored brief or request.
- **When you need it:** Rarely; task: create; for composer
- **On the Studio tab:** The Create page (Ctrl+1); region: brief
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Delete on a selected request
- **Help line:** Confirms deleting a stored request. The music it produced stays.
- **Today:** Prompt history > Delete
- **Moved by:** MG-592

<a id="ref-dialog-qmessagebox-promote-draft"></a>
### Promote draft

- **Id:** `dialog:QMessageBox:Promote draft` (window or dialog)
- **What it does:** Confirm promoting an AI draft into the song.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1, then Promote
- **Help line:** Confirms bringing the AI draft into the song as one new version. The draft is kept.
- **Today:** Run controls > Promote
- **Moved by:** MG-595

<a id="ref-dialog-qmessagebox-replace-the-brief"></a>
### Replace the brief?

- **Id:** `dialog:QMessageBox:Replace the brief?` (window or dialog)
- **What it does:** Confirm replacing the brief with a template.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The Create page (Ctrl+1); region: brief
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1, Templates
- **Help line:** Confirms replacing what you wrote with the template.
- **Today:** Templates > Apply
- **Moved by:** MG-592

<a id="ref-dialog-qmessagebox-start-a-new-composer-session"></a>
### Start a new composer session

- **Id:** `dialog:QMessageBox:Start a new composer session` (window or dialog)
- **What it does:** Confirm replacing the in-memory session.
- **When you need it:** Sometimes; task: create; for composer
- **On the Studio tab:** The Create page (Ctrl+1); region: session
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1, Session
- **Help line:** Confirms starting a new session; staged changes you did not approve are dropped.
- **Today:** Composer session > New
- **Moved by:** MG-592

<a id="ref-dialog-resumechoicedialog"></a>
### Resume this run?

- **Id:** `dialog:ResumeChoiceDialog` (window or dialog)
- **What it does:** Show what continues before a stopped AI run is resumed.
- **When you need it:** Sometimes; task: create; for new user, composer
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1, then Resume
- **Help line:** Shows which parts are finished and which continue from the saved records. Not now changes nothing.
- **Today:** Run controls > Resume
- **Moved by:** MG-595

<a id="ref-dialog-providerhandoffdialog"></a>
### Provider hand-off

- **Id:** `dialog:ProviderHandoffDialog` (window or dialog)
- **What it does:** Move unfinished role tasks to another provider or to offline work, with consent and budget shown first.
- **When you need it:** Rarely; task: create; for composer, reviewer
- **On the Studio tab:** The Create page (Ctrl+1); region: progress
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1, then Hand off
- **Help line:** Move unfinished AI tasks to another provider or offline. You see what moves first; done tasks are never re-sent.
- **Today:** Built (MG-461), not opened from a menu
- **Moved by:** MG-592

## Edit

<a id="ref-page-edit"></a>
### Edit page

- **Id:** `page:edit` (page)
- **What it does:** Layered piano roll with the active track, velocity lanes and the single-track roll.
- **When you need it:** Every session; task: edit; for new user, composer, producer; a primary task
- **On the Studio tab:** The Edit page (Ctrl+2)
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+2
- **Help line:** Change notes and chords directly. Only the active track can be edited; locked notes never change.
- **Today:** Edit page (Ctrl+2) (MG-596)
- **Moved by:** MG-596

<a id="ref-area-classiccentral"></a>
### Classic timeline and single-track roll

- **Id:** `area:classicCentral` (window area)
- **What it does:** Central area of the classic studio.
- **When you need it:** Sometimes; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2)
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+2 (Edit > Single-track roll)
- **Help line:** The single-track roll and timeline of the classic studio, kept as a view on the Edit page.
- **Today:** Edit page > Single-track roll tab (Studio 2.0); classic window centre (classic)
- **Moved by:** MG-596

<a id="ref-dock-docktracks"></a>
### Tracks

- **Id:** `dock:dockTracks` (panel (dock))
- **What it does:** List of tracks with visibility, mute, solo and lock; picks the active track.
- **When you need it:** Every session; task: edit; for new user, composer, producer; a primary task
- **On the Studio tab:** The Edit page (Ctrl+2); region: left
- **In the Panels tab:** Group Edit
- **Keys:** Ctrl+2, then F6 to the track list
- **Help line:** Pick the track to edit and show, hide, mute, solo or lock tracks.
- **Today:** Shown on the Edit page (both levels); Arrange page (both levels) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-dockchords"></a>
### Chords

- **Id:** `dock:dockChords` (panel (dock))
- **What it does:** Edit the chord progression of the song.
- **When you need it:** Sometimes; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: right
- **In the Panels tab:** Group Edit
- **Keys:** Ctrl+2, then F6
- **Help line:** See and change the chords of the song. Locked chords are not changed.
- **Today:** Shown on the Edit page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-dockpunchjoins"></a>
### Punch joins

- **Id:** `dock:dockPunchJoins` (panel (dock))
- **What it does:** The pitches and leaps at the in and out joins of a range on one track.
- **When you need it:** Rarely; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: right
- **In the Panels tab:** Group Edit
- **Keys:** Ctrl+2, then F6
- **Help line:** Select a range on one track to see how it joins the notes before and after it. The song is not changed.
- **Today:** Shown on the Edit page (professional level) (MG-3030)
- **Moved by:** MG-596

<a id="ref-dock-dockinspector"></a>
### Context inspector

- **Id:** `dock:dockInspector` (panel (dock))
- **What it does:** Properties of the selected track, bars, notes or chord.
- **When you need it:** Sometimes; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: right
- **In the Panels tab:** Group Edit
- **Keys:** Ctrl+2, then F6
- **Help line:** Shows and edits the properties of what you selected: track, bars, notes or chord.
- **Today:** Shown on the Edit page (professional level); Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-tab-dockcomposer-regions"></a>
### Region instructions

- **Id:** `tab:dockComposer/regions` (panel (tab inside a dock))
- **What it does:** Instructions for a bar range or section.
- **When you need it:** Sometimes; task: edit; for composer
- **On the Studio tab:** The Edit page (Ctrl+2); region: right
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Select bars, then the AI action menu
- **Help line:** Tell the AI what to do in selected bars, for example 'busier drums here'.
- **Today:** AI composer > Regions
- **Moved by:** MG-594

<a id="ref-tab-dockcomposer-correction"></a>
### Inline correction

- **Id:** `tab:dockComposer/correction` (panel (tab inside a dock))
- **What it does:** Ask for a correction of a selected passage.
- **When you need it:** Sometimes; task: edit; for composer
- **On the Studio tab:** The Edit page (Ctrl+2); region: right
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Select notes, then the AI action menu
- **Help line:** Ask the AI to fix or change the selected passage. The result comes back as a proposal.
- **Today:** AI composer > Correction
- **Moved by:** MG-594

<a id="ref-panel-regionlockpanel"></a>
### Region locks

- **Id:** `panel:RegionLockPanel` (panel)
- **What it does:** List, add and remove locks over bars, tracks, chords or notes, with a reason.
- **When you need it:** Sometimes; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: right
- **In the Panels tab:** Group Edit
- **Keys:** Select bars, then Lock
- **Help line:** Protect bars, tracks, chords or notes from changes, with a reason. Only you can add or remove a lock.
- **Today:** Hosted in its own panel on the Edit page, right (professional level), tabbed with Chords (MG-596)
- **Moved by:** MG-596

<a id="ref-dialog-qinputdialog-add-a-drum-row"></a>
### Add a drum row

- **Id:** `dialog:QInputDialog:Add a drum row` (window or dialog)
- **What it does:** Show one more drum row while only the used rows are shown.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: selection actions
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Tab to More in the roll's tab row, then Enter
- **Help line:** Pick a General MIDI drum to add as a row of the drum lanes.
- **Today:** Layered roll > More > Add a drum row...
- **Moved by:** MG-596

<a id="ref-dialog-qinputdialog-set-velocity"></a>
### Set velocity

- **Id:** `dialog:QInputDialog:Set velocity` (window or dialog)
- **What it does:** Give the selected notes one velocity.
- **When you need it:** Sometimes; task: song; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: selection actions
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Tab to More in the roll's tab row, then Enter
- **Help line:** Type the velocity (1 to 127) for every selected note.
- **Today:** Layered roll > More > Set velocity...
- **Moved by:** MG-596

<a id="ref-dialog-qmessagebox"></a>
### Confirmations (general)

- **Id:** `dialog:QMessageBox` (window or dialog)
- **What it does:** Replace files, remove a track and other yes/no questions.
- **When you need it:** Sometimes; task: edit; for new user, composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: confirmation
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Enter or Escape
- **Help line:** Asks before something that cannot simply be undone, such as replacing files or removing a track.
- **Today:** Where the command runs
- **Moved by:** MG-596

<a id="ref-dialog-takereviewdialog"></a>
### Take review

- **Id:** `dialog:TakeReviewDialog` (window or dialog)
- **What it does:** Keep, quantize or discard a recorded take.
- **When you need it:** Rarely; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: recording
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Shown after recording; Enter keeps
- **Help line:** Listen to the recorded take, quantize it if you like, then keep or discard it.
- **Today:** Shown by Stop after recording
- **Moved by:** MG-596

<a id="ref-area-aiactionkeys"></a>
### AI action keys

- **Id:** `area:aiActionKeys` (window area)
- **What it does:** Window-wide keys for the AI actions on the current selection, section or track.
- **When you need it:** Sometimes; task: edit; for composer, producer
- **On the Studio tab:** The Edit page (Ctrl+2); region: selection actions
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+Alt+G, Ctrl+Alt+Y, Ctrl+Alt+E
- **Help line:** Regenerate, vary or revise the selection with AI. You see a preview first and approve every change.
- **Today:** AI actions toolbar and editor context menus
- **Moved by:** MG-594

## Arrange

<a id="ref-page-arrange"></a>
### Arrange page

- **Id:** `page:arrange` (page)
- **What it does:** Arrangement timeline of sections and tracks with the task event strip.
- **When you need it:** Sometimes; task: arrange; for composer, producer; a primary task
- **On the Studio tab:** The Arrange page (Ctrl+3)
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+3
- **Help line:** Shape sections, tracks, instruments and sound on the timeline.
- **Today:** Arrange page (Ctrl+3) (MG-596)
- **Moved by:** MG-596

<a id="ref-area-taskstrip"></a>
### Task event strip

- **Id:** `area:taskStrip` (window area)
- **What it does:** AI task events on the arrangement bar axis.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: below timeline
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Tab from the timeline
- **Help line:** Shows where stored AI tasks touched the song, bar by bar. Select an event to see its details.
- **Today:** Under the Arrange timeline
- **Moved by:** MG-595

<a id="ref-dock-instrumentpreviewdock"></a>
### Sound (instrument preview)

- **Id:** `dock:instrumentPreviewDock` (panel (dock))
- **What it does:** Choose the sound source and hear instruments.
- **When you need it:** Sometimes; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: sound
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** Choose how the song sounds here (built-in sound or a SoundFont) and hear an instrument.
- **Today:** Shown on the Arrange page (both levels) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-instrumentbrowserdock"></a>
### Instrument browser

- **Id:** `dock:instrumentBrowserDock` (panel (dock))
- **What it does:** Find a General MIDI instrument and set it on a track.
- **When you need it:** Sometimes; task: arrange; for new user, composer, producer; a primary task
- **On the Studio tab:** The Arrange page (Ctrl+3); region: sound
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** Search instruments by name or family, hear one, and set it on a track as one change.
- **Today:** Shown on the Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-trackmixerdock"></a>
### Track mixer

- **Id:** `dock:trackMixerDock` (panel (dock))
- **What it does:** Volume, pan, mute and solo per track.
- **When you need it:** Sometimes; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: mixer
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** Set volume and pan of each track, and mute or solo it.
- **Today:** Shown on the Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-dockenergycurve"></a>
### Energy curve

- **Id:** `dock:dockEnergyCurve` (panel (dock))
- **What it does:** Energy per bar, aligned to the timeline.
- **When you need it:** Rarely; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: lanes
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** See how the energy of the song rises and falls, bar by bar, under the timeline.
- **Today:** Shown on the Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-dockharmonylane"></a>
### Harmony lane

- **Id:** `dock:dockHarmonyLane` (panel (dock))
- **What it does:** Chords per bar, aligned to the timeline.
- **When you need it:** Sometimes; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: lanes
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** See the chords under the timeline, bar by bar.
- **Today:** Shown on the Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-dockmotiflane"></a>
### Motif lane

- **Id:** `dock:dockMotifLane` (panel (dock))
- **What it does:** Where motifs return, aligned to the timeline.
- **When you need it:** Rarely; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: lanes
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** See where melodic ideas come back in the song.
- **Today:** Shown on the Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-dockalbum"></a>
### Album

- **Id:** `dock:dockAlbum` (panel (dock))
- **What it does:** The album's tracks in order, with create, add track, order, check and export (the studio album commands).
- **When you need it:** Rarely; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: lanes
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** Plan an album, add songs as tracks, order and check it, and export the album bundle.
- **Today:** Shown on the Arrange page (professional level) (MG-1414)
- **Moved by:** MG-596

<a id="ref-dock-dockboundarycadences"></a>
### Boundary cadences

- **Id:** `dock:dockBoundaryCadences` (panel (dock))
- **What it does:** Every section end of the song with its cadence (closing, open or unknown) and key.
- **When you need it:** Rarely; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: lanes
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** See how each section ends; choose one to move the song position to its bar. The song is not changed.
- **Today:** Shown on the Arrange page (professional level) (MG-3030)
- **Moved by:** MG-596

<a id="ref-dock-docksectionedit"></a>
### Section inspector

- **Id:** `dock:dockSectionEdit` (panel (dock))
- **What it does:** Rename, move, resize and split song sections.
- **When you need it:** Sometimes; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: right
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** Change the sections of the song: name, length, order. Each change is one undo step.
- **Today:** Shown on the Edit page (professional level); Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-dock-docktrackmanager"></a>
### Track manager

- **Id:** `dock:dockTrackManager` (panel (dock))
- **What it does:** Add, remove, rename and reorder tracks.
- **When you need it:** Sometimes; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: left
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then F6
- **Help line:** Add, remove, rename and reorder tracks. Removing a track asks first.
- **Today:** Shown on the Edit page (professional level); Arrange page (professional level) (MG-596)
- **Moved by:** MG-596

<a id="ref-panel-arrangementtemplatepanel"></a>
### Arrangement templates

- **Id:** `panel:ArrangementTemplatePanel` (panel)
- **What it does:** Preview the song in another template and make an alternative.
- **When you need it:** Rarely; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: templates
- **In the Panels tab:** Group Arrange and sound
- **Keys:** Ctrl+3, then Templates
- **Help line:** Try the song in another arrangement template and keep it as an alternative. The song itself is not changed.
- **Today:** Hosted in its own panel on the Arrange page, right (professional level), tabbed with Section inspector (MG-596)
- **Moved by:** MG-596

<a id="ref-panel-agentoverlaypanel"></a>
### AI work overlay

- **Id:** `panel:AgentOverlayPanel` (panel)
- **What it does:** Track by section grid of stored AI work.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: timeline overlay
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+3, then the overlay switch
- **Help line:** Which tasks, proposals and candidates touch each part of the song, with exact note counts.
- **Today:** Hosted in its own panel on the Arrange page, bottom (professional level) (MG-596)
- **Moved by:** MG-595

<a id="ref-dialog-qfiledialog-save-alternative-as-new-song"></a>
### Save alternative as new song

- **Id:** `dialog:QFileDialog:Save alternative as new song` (window or dialog)
- **What it does:** Save an arrangement-template alternative as a new file.
- **When you need it:** Rarely; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: templates
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+3, Templates
- **Help line:** Choose where to save the alternative as a new song. Existing files are never replaced.
- **Today:** Arrangement templates > Create alternative
- **Moved by:** MG-596

<a id="ref-dialog-registerplannerdialog"></a>
### Register planner

- **Id:** `dialog:RegisterPlannerDialog` (window or dialog)
- **What it does:** Per-part bands, colliding parts and collisions before and after the proposal.
- **When you need it:** Sometimes; task: arrange; for composer, producer
- **On the Studio tab:** The Arrange page (Ctrl+3); region: lanes
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, R
- **Help line:** Review the suggested octave moves. Apply makes them one undoable step; Close changes nothing.
- **Today:** Tools > Register planner...
- **Moved by:** MG-596

## Review

<a id="ref-page-analyze"></a>
### Analyze workspace

- **Id:** `page:analyze` (page)
- **What it does:** Song summary with buttons to Quality and Evaluation.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4)
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+4 (Review)
- **Help line:** Quality figures for the song now live in Review. They are estimates from the notes, not a judgement of taste.
- **Today:** Review page, Overview section (Ctrl+4) (MG-596)
- **Moved by:** MG-600

<a id="ref-page-history"></a>
### History workspace

- **Id:** `page:history` (page)
- **What it does:** Current revision, undo and redo, revisions of this session.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4)
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+5 (Review > History)
- **Help line:** See and restore what happened: undo steps, versions and branches, in Review > History.
- **Today:** Review page, History section (Ctrl+5) (MG-596)
- **Moved by:** MG-600

<a id="ref-dock-dockquality"></a>
### Quality

- **Id:** `dock:dockQuality` (panel (dock))
- **What it does:** Symbolic quality metrics and findings linked to bars.
- **When you need it:** Sometimes; task: review; for composer, reviewer; a primary task
- **On the Studio tab:** The Review page (Ctrl+4)
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4
- **Help line:** Figures about the notes, such as range, repetition and tension, with the bars they refer to. Estimates, not taste.
- **Today:** Review page > Analysis section (MG-600 hub on the MG-596 Review page)
- **Moved by:** MG-600

<a id="ref-dock-dockvariations"></a>
### Alternatives (Variations)

- **Id:** `dock:dockVariations` (panel (dock))
- **What it does:** Browse and keep generated variations of the song.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: alternatives
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then F6
- **Help line:** Browse alternative versions of the song and keep the ones you like. Nothing changes until you choose.
- **Today:** Review page > Alternatives section (MG-600 hub on the MG-596 Review page)
- **Moved by:** MG-600

<a id="ref-dock-dockevaluation"></a>
### Evaluation

- **Id:** `dock:dockEvaluation` (panel (dock))
- **What it does:** Plots, self-similarity, curves, per-track breakdown and candidate differences; export.
- **When you need it:** Rarely; task: review; for producer, reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: evaluation
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then F6
- **Help line:** Detailed charts of the song: structure, tension and energy curves, per-track figures. Export them for a report.
- **Today:** Review page > Analysis section (MG-600 hub on the MG-596 Review page)
- **Moved by:** MG-600

<a id="ref-dock-dockcompare"></a>
### Compare candidates

- **Id:** `dock:dockCompare` (panel (dock))
- **What it does:** Compare stored candidates with their base: differences, side by side, A/B, metrics, notes, ranking.
- **When you need it:** Sometimes; task: review; for composer, reviewer; a primary task
- **On the Studio tab:** The Review page (Ctrl+4)
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Compare a proposed version with the song before you decide: differences, side by side, listening A/B and figures.
- **Today:** Review page > Compare section (MG-600 hub on the MG-596 Review page)
- **Moved by:** MG-600

<a id="ref-tab-dockcomposer-workbench"></a>
### Composer workbench

- **Id:** `tab:dockComposer/workbench` (panel (tab inside a dock))
- **What it does:** Plan, proposals, tools and roles; generate proposals, compare, approve.
- **When you need it:** Sometimes; task: review; for new user, composer, reviewer; a primary task
- **On the Studio tab:** The Review page (Ctrl+4); region: proposals
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Proposals
- **Help line:** See proposed changes, compare each with the song, listen, and approve one as a single change.
- **Today:** AI composer > Workbench (classic: dock)
- **Moved by:** MG-600

<a id="ref-tab-dockcomposer-approvals"></a>
### Approvals

- **Id:** `tab:dockComposer/approvals` (panel (tab inside a dock))
- **What it does:** Inbox of stored proposals waiting for a decision; approve or reject with a reason.
- **When you need it:** Every session; task: review; for new user, composer, reviewer; a primary task
- **On the Studio tab:** The Review page (Ctrl+4)
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4
- **Help line:** Proposals waiting for your decision. Approve to apply one as a new version, or reject it; nothing changes otherwise.
- **Today:** AI composer > Approvals
- **Moved by:** MG-600

<a id="ref-tab-dockcomposer-proposal"></a>
### Proposal details

- **Id:** `tab:dockComposer/proposal` (panel (tab inside a dock))
- **What it does:** Full detail of one stored proposal.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: proposals
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Enter on a proposal
- **Help line:** Everything about one proposal: what it changes, which role made it and why.
- **Today:** AI composer > Proposal
- **Moved by:** MG-600

<a id="ref-tab-dockcomposer-variants"></a>
### Variant generation

- **Id:** `tab:dockComposer/variants` (panel (tab inside a dock))
- **What it does:** Generate variants of one task.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: alternatives
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Alternatives
- **Help line:** Make several versions of one task to compare. Each one is kept until you decide.
- **Today:** AI composer > Variants
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-browser"></a>
### Candidates

- **Id:** `tab:dockCompare/browser` (panel (tab inside a dock))
- **What it does:** List stored candidates with their base version.
- **When you need it:** Sometimes; task: review; for composer, reviewer; a primary task
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Stored candidates of this song. Pick one to compare it with the version it started from.
- **Today:** Compare candidates > Candidates
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-diff"></a>
### Differences

- **Id:** `tab:dockCompare/diff` (panel (tab inside a dock))
- **What it does:** Notes added, removed and changed by a candidate.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Exactly which notes a candidate adds, removes or changes.
- **Today:** Compare candidates > Differences
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-side-by-side"></a>
### Side by side

- **Id:** `tab:dockCompare/side_by_side` (panel (tab inside a dock))
- **What it does:** Base and candidate piano rolls side by side.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** The song and the candidate in two rolls, scrolled together.
- **Today:** Compare candidates > Side by side
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-ab"></a>
### A/B listening

- **Id:** `tab:dockCompare/ab` (panel (tab inside a dock))
- **What it does:** Listen to base and candidate in turn on the shared transport.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Listen to the song and the candidate in turn, at the same position.
- **Today:** Compare candidates > A/B listening
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-metrics"></a>
### Metric comparison

- **Id:** `tab:dockCompare/metrics` (panel (tab inside a dock))
- **What it does:** Quality figures of base and candidate.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Quality figures of the song and the candidate next to each other. Estimates, not taste.
- **Today:** Compare candidates > Metric comparison
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-notes"></a>
### Candidate notes

- **Id:** `tab:dockCompare/notes` (panel (tab inside a dock))
- **What it does:** Annotations on a candidate.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Write notes about a candidate to remember why you liked it or not.
- **Today:** Compare candidates > Candidate notes
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-preferences"></a>
### Preferences

- **Id:** `tab:dockCompare/preferences` (panel (tab inside a dock))
- **What it does:** Your preference choices between candidates.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Record which candidate you prefer. You can reset your choices.
- **Today:** Compare candidates > Preferences
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-revision"></a>
### Revision requests

- **Id:** `tab:dockCompare/revision` (panel (tab inside a dock))
- **What it does:** Ask a provider to revise a candidate.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Ask the AI to revise a candidate. Sending again asks first and needs consent.
- **Today:** Compare candidates > Revision requests
- **Moved by:** MG-600

<a id="ref-tab-dockcompare-ranking"></a>
### Ranking

- **Id:** `tab:dockCompare/ranking` (panel (tab inside a dock))
- **What it does:** Rank variants of a task.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then Compare
- **Help line:** Put variants of one task in order, best first.
- **Today:** Compare candidates > Ranking
- **Moved by:** MG-600

<a id="ref-tab-dockroles-coverage"></a>
### Review coverage

- **Id:** `tab:dockRoles/coverage` (panel (tab inside a dock))
- **What it does:** Which parts of the song were reviewed.
- **When you need it:** Sometimes; task: review; for composer, reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: coverage
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Which parts of the song have been reviewed and which have not.
- **Today:** Roles > Review coverage
- **Moved by:** MG-600

<a id="ref-tab-dockroles-findings"></a>
### Findings

- **Id:** `tab:dockRoles/findings` (panel (tab inside a dock))
- **What it does:** Findings of review roles.
- **When you need it:** Sometimes; task: review; for composer, reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: findings
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** What the reviewing roles found, linked to bars.
- **Today:** Roles > Findings
- **Moved by:** MG-600

<a id="ref-tab-dockroles-conflicts"></a>
### Conflicts

- **Id:** `tab:dockRoles/conflicts` (panel (tab inside a dock))
- **What it does:** Overlapping task changes to resolve.
- **When you need it:** Sometimes; task: review; for composer, reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: conflicts
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Tasks whose changes overlap. Choose which one to keep.
- **Today:** Roles > Conflicts
- **Moved by:** MG-600

<a id="ref-tab-dockroles-results"></a>
### Results

- **Id:** `tab:dockRoles/results` (panel (tab inside a dock))
- **What it does:** Result summary of the session.
- **When you need it:** Sometimes; task: review; for composer, reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: results
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** A summary of what the session produced.
- **Today:** Roles > Results
- **Moved by:** MG-600

<a id="ref-panel-timelinecomparepanel"></a>
### Timeline comparison

- **Id:** `panel:TimelineComparePanel` (panel)
- **What it does:** Two versions on the timeline, side by side or overlaid.
- **When you need it:** Rarely; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Group Review and compare
- **Keys:** Ctrl+4, then History, Compare versions
- **Help line:** Compare two versions of the song on the timeline, side by side or overlaid.
- **Today:** Review > History, Timeline comparison view (MG-600 hub on the MG-596 Review page)
- **Moved by:** MG-600

<a id="ref-dialog-historysearchdialog"></a>
### Search history

- **Id:** `dialog:HistorySearchDialog` (window or dialog)
- **What it does:** Search versions and decisions.
- **When you need it:** Rarely; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+Alt+H
- **Help line:** Search the song history.
- **Today:** Edit > Search history
- **Moved by:** MG-600

<a id="ref-dialog-mergedialog"></a>
### Merge from branch

- **Id:** `dialog:MergeDialog` (window or dialog)
- **What it does:** Pick tracks and bars to merge from another branch.
- **When you need it:** Rarely; task: review; for composer, producer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, M
- **Help line:** Pick what to take from another branch. You see the result before it is applied.
- **Today:** Edit > Merge from branch
- **Moved by:** MG-600

<a id="ref-dialog-qfiledialog-add-reference-file"></a>
### Add reference file

- **Id:** `dialog:QFileDialog:Add reference file` (window or dialog)
- **What it does:** Choose a reference song for the originality screen.
- **When you need it:** Rarely; task: review; for reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: evaluation
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+4, then Originality, then Add reference file
- **Help line:** Choose the reference song that the originality screen compares with.
- **Today:** Evaluation > Originality > Add reference file
- **Moved by:** MG-600

<a id="ref-dialog-qfiledialog-export-evaluation"></a>
### Export evaluation

- **Id:** `dialog:QFileDialog:Export evaluation` (window or dialog)
- **What it does:** Where to save evaluation tables.
- **When you need it:** Rarely; task: review; for reviewer, developer
- **On the Studio tab:** The Review page (Ctrl+4); region: evaluation
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+4, then Export
- **Help line:** Choose where to save the evaluation figures.
- **Today:** Evaluation > Export
- **Moved by:** MG-600

<a id="ref-dialog-qinputdialog-named-backup"></a>
### Named backup

- **Id:** `dialog:QInputDialog:Named backup` (window or dialog)
- **What it does:** Name a backup.
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, K
- **Help line:** Give the backup a name you will recognise.
- **Today:** File > Create Named Backup
- **Moved by:** MG-600

<a id="ref-dialog-qinputdialog-promote-candidate"></a>
### Promote candidate (choose)

- **Id:** `dialog:QInputDialog:Promote candidate` (window or dialog)
- **What it does:** Pick the candidate to promote.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, P
- **Help line:** Pick the candidate to make part of the song.
- **Today:** Edit > Promote candidate
- **Moved by:** MG-600

<a id="ref-dialog-qinputdialog-restore-version"></a>
### Restore version (choose)

- **Id:** `dialog:QInputDialog:Restore version` (window or dialog)
- **What it does:** Pick the version to restore.
- **When you need it:** Sometimes; task: review; for composer, producer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, V
- **Help line:** Pick the version to bring back.
- **Today:** Edit > Restore version
- **Moved by:** MG-600

<a id="ref-dialog-qinputdialog-switch-branch"></a>
### Switch branch (choose)

- **Id:** `dialog:QInputDialog:Switch branch` (window or dialog)
- **What it does:** Pick the branch to show.
- **When you need it:** Rarely; task: review; for composer, producer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+Alt+B
- **Help line:** Pick the branch to show.
- **Today:** Edit > Switch branch
- **Moved by:** MG-600

<a id="ref-dialog-qmessagebox-backup-status"></a>
### Backup status (message)

- **Id:** `dialog:QMessageBox:Backup status` (window or dialog)
- **What it does:** Last backup time and place.
- **When you need it:** Rarely; task: song; for composer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, T
- **Help line:** When and where the song was last backed up.
- **Today:** File > Backup Status
- **Moved by:** MG-600

<a id="ref-dialog-qmessagebox-promote-candidate"></a>
### Promote candidate (confirm)

- **Id:** `dialog:QMessageBox:Promote candidate` (window or dialog)
- **What it does:** Confirm promoting a candidate.
- **When you need it:** Sometimes; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, P
- **Help line:** Confirms making the candidate part of the song as one new version.
- **Today:** Promote candidate / Side by side
- **Moved by:** MG-600

<a id="ref-dialog-qmessagebox-reset-choices"></a>
### Reset choices

- **Id:** `dialog:QMessageBox:Reset choices` (window or dialog)
- **What it does:** Confirm resetting preference choices.
- **When you need it:** Rarely; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+4, Compare, Preferences
- **Help line:** Confirms clearing your recorded preferences.
- **Today:** Preferences > Reset
- **Moved by:** MG-600

<a id="ref-dialog-qmessagebox-restore-version"></a>
### Restore version (confirm)

- **Id:** `dialog:QMessageBox:Restore version` (window or dialog)
- **What it does:** Confirm restoring an older version.
- **When you need it:** Sometimes; task: review; for composer, producer
- **On the Studio tab:** The Review page (Ctrl+4); region: history
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, V
- **Help line:** Confirms bringing back the older version as a new version.
- **Today:** Edit > Restore version
- **Moved by:** MG-600

<a id="ref-dialog-qmessagebox-send-again"></a>
### Send again

- **Id:** `dialog:QMessageBox:Send again` (window or dialog)
- **What it does:** Confirm re-sending a revision request.
- **When you need it:** Rarely; task: review; for composer, reviewer
- **On the Studio tab:** The Review page (Ctrl+4); region: compare
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+4, Compare, Revision
- **Help line:** Confirms sending a request again. Uncertain requests are never re-sent by themselves.
- **Today:** Revision requests > Send
- **Moved by:** MG-600

## Header

<a id="ref-area-header"></a>
### Studio header

- **Id:** `area:header` (window area)
- **What it does:** Song name, version, save state, connection and task status, level switch.
- **When you need it:** Every session; task: status; for new user, composer, producer, reviewer; a primary task
- **On the Studio tab:** The studio header, on every page; region: top bar
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** F6 moves focus to it
- **Help line:** Shows the song, whether it is saved, the AI connection and what is running. Click a status to open its details.
- **Today:** Top of the Studio 2.0 window
- **Moved by:** MG-590

<a id="ref-area-pagetabs"></a>
### Page tabs

- **Id:** `area:pageTabs` (window area)
- **What it does:** Tabs that switch the task pages; today the five workspace tabs.
- **When you need it:** Every session; task: navigate; for new user, composer, producer, reviewer; a primary task
- **On the Studio tab:** The studio header, on every page; region: page tabs
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+1..Ctrl+4
- **Help line:** Switch between Create, Edit, Arrange and Review. The song, selection and playback stay as they are.
- **Today:** Page tabs Create, Edit, Arrange, Review under the header (Ctrl+1..Ctrl+4; Ctrl+5 Review > History) (MG-596)
- **Moved by:** MG-596

<a id="ref-area-studiopanelstabs"></a>
### Studio and Panels tabs

- **Id:** `area:studioPanelsTabs` (window area)
- **What it does:** Top-level switch between the Studio tab and the Panels tab.
- **When you need it:** Every session; task: navigate; for new user, composer, producer, reviewer; a primary task
- **On the Studio tab:** The studio header, on every page; region: top-level tabs
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+Tab toggles Studio and Panels
- **Help line:** Studio is where you work; Panels lists every panel by task. One key switches; nothing in the song changes.
- **Today:** Top-level tabs Studio \| Panels left of the page tabs; Ctrl+Tab or one click (MG-597)
- **Moved by:** MG-597

<a id="ref-area-transport"></a>
### Transport bar

- **Id:** `area:transport` (window area)
- **What it does:** Play, stop, position, loop, tempo, key and meter of the shared transport.
- **When you need it:** Every session; task: edit; for new user, composer, producer; a primary task
- **On the Studio tab:** The studio header, on every page; region: transport
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Space plays or pauses
- **Help line:** Play, stop, loop and see where you are. The same transport serves every page.
- **Today:** Transport row in the header, on every page (MG-596)
- **Moved by:** MG-596

<a id="ref-area-leveltoggle"></a>
### Professional level switch

- **Id:** `area:levelToggle` (window area)
- **What it does:** Shows or hides the professional panels on every page.
- **When you need it:** Sometimes; task: navigate; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: level switch
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+Shift+L
- **Help line:** Show more tools for detailed work, or fewer for a simple view. The song stays as it is.
- **Today:** Header check box 'Professional'
- **Moved by:** MG-602

<a id="ref-dock-dockjobs"></a>
### Jobs

- **Id:** `dock:dockJobs` (panel (dock))
- **What it does:** Background jobs with their real states; cancel.
- **When you need it:** Sometimes; task: status; for composer, producer, reviewer
- **On the Studio tab:** The studio header, on every page; region: activity
- **In the Panels tab:** Group Status and tasks
- **Keys:** Click the task status in the header
- **Help line:** Lists what the studio is doing in the background and lets you cancel it. Only real states are shown.
- **Today:** Shown on the Create page (professional level); Review > History page (professional level) (MG-596)
- **Moved by:** MG-595

<a id="ref-dock-dockaiactivity"></a>
### AI activity

- **Id:** `dock:dockAiActivity` (panel (dock))
- **What it does:** What the AI is doing now, read from durable records: working tasks, open sessions with counted progress, approvals waiting, recorded cost (MG-595).
- **When you need it:** Sometimes; task: status; for composer, reviewer
- **On the Studio tab:** The studio header, on every page; region: activity
- **In the Panels tab:** Group Status and tasks
- **Keys:** Click the AI button in the status bar
- **Help line:** Shows what the AI is doing now: tasks at work, counted progress, changes waiting for your approval and recorded cost. Opening it sends nothing.
- **Today:** Right dock opened from the AI button in the status bar (classic studio: a tool window)
- **Moved by:** MG-595

<a id="ref-dock-docknotifications"></a>
### Notifications

- **Id:** `dock:dockNotifications` (panel (dock))
- **What it does:** Messages about saves, tasks and providers, newest first.
- **When you need it:** Sometimes; task: status; for new user, composer, reviewer
- **On the Studio tab:** The studio header, on every page; region: notifications
- **In the Panels tab:** Group Status and tasks
- **Keys:** Click the bell in the header
- **Help line:** Messages from the studio: saves, finished tasks, problems. Read them later; nothing is lost.
- **Today:** Shown on the Create page (professional level); Review > History page (professional level) (MG-596)
- **Moved by:** MG-595

<a id="ref-tab-dockcomposer-cost-tokens"></a>
### Cost and tokens

- **Id:** `tab:dockComposer/cost_tokens` (panel (tab inside a dock))
- **What it does:** Read-only cost and token totals of the song's provider ledger.
- **When you need it:** Sometimes; task: ai_setup; for composer, reviewer
- **On the Studio tab:** The studio header, on every page; region: activity
- **In the Panels tab:** Group AI setup and cost
- **Keys:** Click the task status in the header
- **Help line:** What AI requests for this song have used: tokens and cost against your limits.
- **Today:** AI composer > Cost and tokens
- **Moved by:** MG-595

<a id="ref-dialog-clisendpreviewdialog"></a>
### Send to Claude Code (subscription)

- **Id:** `dialog:CliSendPreviewDialog` (window or dialog)
- **What it does:** Show the exact text, model, version, calls left and usage readings before one Claude Code send; Send, Stop or Cancel.
- **When you need it:** Sometimes; task: ai_setup; for new user, composer, producer
- **On the Studio tab:** The studio header, on every page; region: connection
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Opens from Send in the AI verbs tab; Enter decides the focused button
- **Help line:** Nothing goes to Claude Code until you enter fresh usage readings and press Send here; a refused send shows its code and starts nothing.
- **Today:** AI verbs tab > Send, with Claude Code chosen in Settings > AI
- **Moved by:** MG-587

<a id="ref-dialog-consentdialog"></a>
### Consent

- **Id:** `dialog:ConsentDialog` (window or dialog)
- **What it does:** Ask before sending anything to a cloud provider: what is sent, to whom, limits.
- **When you need it:** Sometimes; task: ai_setup; for new user, composer
- **On the Studio tab:** The studio header, on every page; region: connection
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Shown before any cloud request; Enter decides the focused button
- **Help line:** Before anything is sent to a cloud AI, you see what is sent and to whom, and decide. Declining changes nothing.
- **Today:** Before the first provider request
- **Moved by:** MG-587

<a id="ref-dialog-exportassistantdialog"></a>
### Guided export

- **Id:** `dialog:ExportAssistantDialog` (window or dialog)
- **What it does:** Choose export parts, folder and name; list files first.
- **When you need it:** Sometimes; task: song; for new user, composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, G
- **Help line:** Choose what to export and where. Every file is listed before anything is written.
- **Today:** File > Guided export
- **Moved by:** MG-596

<a id="ref-dialog-keyboardreferencedialog"></a>
### Keyboard reference

- **Id:** `dialog:KeyboardReferenceDialog` (window or dialog)
- **What it does:** Searchable key list.
- **When you need it:** Sometimes; task: help; for new user, composer, producer, reviewer
- **On the Studio tab:** The studio header, on every page; region: help
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** F1
- **Help line:** Search every key and the command it runs.
- **Today:** Help > Keyboard reference
- **Moved by:** MG-604

<a id="ref-dialog-guidedtourdialog"></a>
### Guided tour

- **Id:** `dialog:GuidedTourDialog` (window or dialog)
- **What it does:** Seven short steps that explain the start screen, Compose with AI, connecting a model, generating, editing, the Panels tab and Review.
- **When you need it:** Rarely; task: help; for new user, composer
- **On the Studio tab:** The studio header, on every page; region: help
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+H, G; Enter next, Escape skips
- **Help line:** A short tour you can skip at any step. It only explains and never opens again by itself.
- **Today:** Help > Guided tour...; offered once on the first start screen
- **Moved by:** MG-603

<a id="ref-dialog-lyricfitdialog"></a>
### Fit words to melody

- **Id:** `dialog:LyricFitDialog` (window or dialog)
- **What it does:** Fit marked words to a part's notes and keep them with the song.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, W
- **Help line:** Part, words, Fit (the report, nothing changes), Save (one undo step), Close. A part without notes has no melody to fit.
- **Today:** Edit > Fit words to melody
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-export-into"></a>
### Export into

- **Id:** `dialog:QFileDialog:Export into` (window or dialog)
- **What it does:** Folder for the guided export.
- **When you need it:** Sometimes; task: song; for new user, composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, G, then Folder
- **Help line:** Choose the folder for the exported files.
- **Today:** Guided export > Folder
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-export-midi-file"></a>
### Export MIDI file (file)

- **Id:** `dialog:QFileDialog:Export MIDI file` (window or dialog)
- **What it does:** Where to save the MIDI file.
- **When you need it:** Rarely; task: song; for producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, F
- **Help line:** Choose the file name for the MIDI export.
- **Today:** File > Export MIDI file... > Save as
- **Moved by:** MG-598

<a id="ref-dialog-keptplanswindow"></a>
### Kept AI plans

- **Id:** `dialog:KeptPlansWindow` (window or dialog)
- **What it does:** Read, copy, save or delete a kept plan, or make its song.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+G, K
- **Help line:** Choose a plan to read it. Make the song from this plan sends nothing. Undo brings the earlier song back.
- **Today:** Generate > Kept AI plans
- **Moved by:** MG-596

<a id="ref-dialog-privatemarksdialog"></a>
### Private parts

- **Id:** `dialog:PrivateMarksDialog` (window or dialog)
- **What it does:** Set, see and remove the private marks of the song.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, I
- **Help line:** Choose what to mark and press Mark private. The list names every mark. Removing one asks first and says what AI features can see afterwards.
- **Today:** Edit > Private parts
- **Moved by:** MG-596

<a id="ref-dialog-qdialog"></a>
### Export MIDI file (choices)

- **Id:** `dialog:QDialog` (window or dialog)
- **What it does:** Choose whether to split across files per port and whether to keep source routes.
- **When you need it:** Rarely; task: song; for producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, F, then the choices
- **Help line:** Split across files when the lanes need more than 16 channels, or keep the port and channel each imported track came from.
- **Today:** File > Export MIDI file... > Choices
- **Moved by:** MG-598

<a id="ref-dialog-qfiledialog-export-portable-archive"></a>
### Export portable archive (file)

- **Id:** `dialog:QFileDialog:Export portable archive` (window or dialog)
- **What it does:** Where to save the archive.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, A
- **Help line:** Choose where to save the archive.
- **Today:** File > Export Portable Archive
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-export-song"></a>
### Export song

- **Id:** `dialog:QFileDialog:Export song` (window or dialog)
- **What it does:** Where to write the song file.
- **When you need it:** Sometimes; task: song; for new user, composer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F
- **Help line:** Choose where to write the song file.
- **Today:** Song export from the studio
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-folder-for-the-recovery-copy"></a>
### Folder for the recovery copy

- **Id:** `dialog:QFileDialog:Folder for the recovery copy` (window or dialog)
- **What it does:** Folder for a recovery copy.
- **When you need it:** Rarely; task: song; for new user, composer
- **On the Studio tab:** The studio header, on every page; region: save state
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, Y
- **Help line:** Choose a folder for the recovery copy.
- **Today:** Edit > Save Recovery Copy
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-save-project"></a>
### Save project

- **Id:** `dialog:QFileDialog:Save project` (window or dialog)
- **What it does:** Pick where to save a song file.
- **When you need it:** Sometimes; task: song; for new user, composer
- **On the Studio tab:** The studio header, on every page; region: save state
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+S
- **Help line:** Choose where to save the song the first time.
- **Today:** File > Save (first time)
- **Moved by:** MG-596

<a id="ref-dialog-qinputdialog-tuning"></a>
### Tuning

- **Id:** `dialog:QInputDialog:Tuning` (window or dialog)
- **What it does:** Choose the tuning of bass and guitars of the song.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+E, G
- **Help line:** Standard or a low tuning; no note changes.
- **Today:** Edit > Tuning...
- **Moved by:** MG-596

<a id="ref-dialog-qmessagebox-about-midigenesis"></a>
### About MidiGenesis

- **Id:** `dialog:QMessageBox:About MidiGenesis` (window or dialog)
- **What it does:** Version and license.
- **When you need it:** Rarely; task: help; for new user, composer, producer, reviewer, developer
- **On the Studio tab:** The studio header, on every page; region: menu bar
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+H, A
- **Help line:** Version, license and credits.
- **Today:** Help > About
- **Moved by:** MG-604

<a id="ref-dialog-qmessagebox-export-portable-archive"></a>
### Export portable archive (result)

- **Id:** `dialog:QMessageBox:Export portable archive` (window or dialog)
- **What it does:** Archive written or failed.
- **When you need it:** Rarely; task: song; for composer, producer
- **On the Studio tab:** The studio header, on every page; region: song menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, A
- **Help line:** Tells you whether the archive was written and checked.
- **Today:** File > Export Portable Archive
- **Moved by:** MG-596

<a id="ref-dialog-qmessagebox-unsaved-changes"></a>
### Unsaved changes

- **Id:** `dialog:QMessageBox:Unsaved changes` (window or dialog)
- **What it does:** Offer to save before closing.
- **When you need it:** Sometimes; task: song; for new user, composer
- **On the Studio tab:** The studio header, on every page; region: save state
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Shown on close
- **Help line:** Save your changes before closing, close without saving, or cancel.
- **Today:** On close
- **Moved by:** MG-596

<a id="ref-dialog-commandpalette"></a>
### Command palette

- **Id:** `dialog:CommandPalette` (window or dialog)
- **What it does:** Search and run commands.
- **When you need it:** Every session; task: navigate; for new user, composer, producer, reviewer
- **On the Studio tab:** The studio header, on every page; region: search
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+K
- **Help line:** Type what you want to do and press Enter.
- **Today:** Tools > Command palette
- **Moved by:** MG-598

<a id="ref-dialog-settingswindow"></a>
### Settings window

- **Id:** `dialog:SettingsWindow` (window or dialog)
- **What it does:** All settings in five sections with search; menu commands remain shortcuts into it.
- **When you need it:** Sometimes; task: settings; for new user, composer, producer, reviewer, developer
- **On the Studio tab:** The studio header, on every page; region: settings window
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Ctrl+F searches; Enter opens the first result
- **Help line:** Every setting in one place: AI, audio and MIDI, appearance, keyboard and advanced. Changes apply at once.
- **Today:** Tools > Settings... (MG-601)
- **Moved by:** MG-601

## Panels tab only

<a id="ref-dock-dockmgl"></a>
### MGL plan

- **Id:** `dock:dockMgl` (panel (dock))
- **What it does:** Edit the song plan as MGL text and validate it.
- **When you need it:** Rarely; task: create; for composer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group Create and AI composer
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+Tab, then the Create and AI group
- **Help line:** Edit the song plan as text in the MidiGenesis language. Checked before use; unsaved text is not the stored plan.
- **Today:** Panels tab > Create and AI composer (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-dock-dockgenerators"></a>
### Generators

- **Id:** `dock:dockGenerators` (panel (dock))
- **What it does:** Catalogue of composition strategies with preview and apply.
- **When you need it:** Sometimes; task: create; for composer, producer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group Create and AI composer
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+Tab; Alt+P preview, Alt+A apply
- **Help line:** Browse the composition strategies, preview one on a track and apply it as one change.
- **Today:** Panels tab > Create and AI composer (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-dock-dockfindingaudition"></a>
### Finding audition

- **Id:** `dock:dockFindingAudition` (panel (dock))
- **What it does:** The findings of the song shown now, each heard before and after its repair at its place.
- **When you need it:** Sometimes; task: edit; for composer, reviewer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group Edit
- **In the Panels tab:** Group Edit
- **Keys:** Ctrl+Alt+F
- **Help line:** Choose a finding, such as a note that never ends, and hear its place before and after the repair. The song is not changed.
- **Today:** Panels tab > Edit (Ctrl+Tab); View > Panels mirror and Ctrl+Alt+F; no page shows it by default (MG-3794)
- **Moved by:** MG-596

<a id="ref-dock-dockroles"></a>
### Roles

- **Id:** `dock:dockRoles` (panel (dock))
- **What it does:** The 20 AI role views: catalogue, task cards, progress, queue, findings and more (MG-481).
- **When you need it:** Sometimes; task: review; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then the AI roles group
- **Help line:** What each AI role does and did in this song: tasks, findings, hand-offs and results. Nothing here sends a request.
- **Today:** Panels tab > AI roles (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-tab-dockroles-catalog"></a>
### Role catalogue

- **Id:** `tab:dockRoles/catalog` (panel (tab inside a dock))
- **What it does:** The 20 role profiles and what each does.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** The AI roles and what each one is for.
- **Today:** Panels tab > AI roles (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-tab-dockroles-cards"></a>
### Task cards

- **Id:** `tab:dockRoles/cards` (panel (tab inside a dock))
- **What it does:** Task cards per role.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** One card per AI task: role, region and state.
- **Today:** Panels tab > AI roles (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-tab-dockroles-filters"></a>
### Filters

- **Id:** `tab:dockRoles/filters` (panel (tab inside a dock))
- **What it does:** Filter tasks by role, state and region.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Narrow the task lists by role, state or part of the song.
- **Today:** Panels tab > AI roles (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-tab-dockroles-handoffs"></a>
### Hand-offs

- **Id:** `tab:dockRoles/handoffs` (panel (tab inside a dock))
- **What it does:** Hand-offs between roles and providers.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** When work moved from one role or provider to another, and why.
- **Today:** Panels tab > AI roles (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-tab-dockroles-stages"></a>
### Stage history

- **Id:** `tab:dockRoles/stages` (panel (tab inside a dock))
- **What it does:** Stages the session went through.
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** The stages of the session in order, with times.
- **Today:** Panels tab > AI roles (Ctrl+Tab); View > Panels mirror (MG-597)
- **Moved by:** MG-597

<a id="ref-tab-dockroles-album-loop"></a>
### Album loop

- **Id:** `tab:dockRoles/album_loop` (panel (tab inside a dock))
- **What it does:** Run the autonomous album loop offline and watch its anytime curve, decision log and fault counts.
- **When you need it:** Rarely; task: create; for composer, producer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group AI roles
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Runs the album loop offline from an album brief; the view is the same one `studio auto album-status` prints. Nothing is sent.
- **Today:** Roles > Album loop (MG-1596)
- **Moved by:** MG-596

<a id="ref-dialog-qfiledialog-export-preview-as-midi"></a>
### Export preview as MIDI

- **Id:** `dialog:QFileDialog:Export preview as MIDI` (window or dialog)
- **What it does:** Save a generator preview as a MIDI file.
- **When you need it:** Rarely; task: create; for composer, producer
- **On the Studio tab:** Not on a Studio page: open it from the Panels tab, group Create and AI composer
- **In the Panels tab:** Group Create and AI composer
- **Keys:** Ctrl+Tab, Generators, Export
- **Help line:** Save the generator preview as a MIDI file.
- **Today:** Generators > Export preview
- **Moved by:** MG-597

## Settings window

<a id="ref-dock-dockproviders"></a>
### AI providers

- **Id:** `dock:dockProviders` (panel (dock))
- **What it does:** Provider setup and provider studio (MG-399).
- **When you need it:** Rarely; task: ai_setup; for new user, composer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Group AI setup and cost
- **Keys:** Click the connection status in the header
- **Help line:** Connect Claude or a local model, see consent, budgets and limits. Opening this never contacts a provider.
- **Today:** No page shows it by default; View > Panels mirror and the AI settings page (MG-596); Panels tab anchor (MG-597)
- **Moved by:** MG-601

<a id="ref-tab-dockproviders-setup"></a>
### AI setup (Models)

- **Id:** `tab:dockProviders/setup` (panel (tab inside a dock))
- **What it does:** Provider choice, model, key file, accounts, request and token limits, connection test.
- **When you need it:** Rarely; task: ai_setup; for new user, composer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Group AI setup and cost
- **Keys:** Header connection status, then Setup
- **Help line:** Choose the AI provider and model, test the connection and set request limits. Keys are kept by Windows, never in songs.
- **Today:** AI providers > Setup (classic: Models dock)
- **Moved by:** MG-601

<a id="ref-tab-dockproviders-providerstudio"></a>
### Provider studio

- **Id:** `tab:dockProviders/providerStudio` (panel (tab inside a dock))
- **What it does:** Consent, session budgets, retention, payload inspection and provider check.
- **When you need it:** Rarely; task: ai_setup; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Group AI setup and cost
- **Keys:** Ctrl+K, Provider studio, Enter
- **Help line:** Review consent, budgets and what is sent before a request. Checking here never sends music by itself.
- **Today:** AI providers > Provider studio (classic: dock)
- **Moved by:** MG-601

<a id="ref-tab-dockroles-settings"></a>
### Role settings

- **Id:** `tab:dockRoles/settings` (panel (tab inside a dock))
- **What it does:** Provider, budgets and the musical tools switch per role (MG-611).
- **When you need it:** Sometimes; task: create; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Group AI roles
- **Keys:** Ctrl+Tab, then AI roles
- **Help line:** Choose which provider each role uses and whether it may use musical tools (about 2x the cost). A cloud provider needs your consent first.
- **Today:** Roles > Role settings
- **Moved by:** MG-601

<a id="ref-dialog-extensionsdialog"></a>
### Extensions

- **Id:** `dialog:ExtensionsDialog` (window or dialog)
- **What it does:** Installed extensions.
- **When you need it:** Rarely; task: settings; for producer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Advanced
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, E
- **Help line:** See and switch installed extensions.
- **Today:** Tools > Extensions
- **Moved by:** MG-601

<a id="ref-dialog-keyboardshortcutsdialog"></a>
### Keyboard shortcuts

- **Id:** `dialog:KeyboardShortcutsDialog` (window or dialog)
- **What it does:** Change key assignments.
- **When you need it:** Rarely; task: settings; for composer, producer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Keyboard
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, K
- **Help line:** Change which keys run which commands; conflicts are shown before saving.
- **Today:** Tools > Keyboard shortcuts
- **Moved by:** MG-601

<a id="ref-dialog-mididevicesdialog"></a>
### MIDI devices

- **Id:** `dialog:MidiDevicesDialog` (window or dialog)
- **What it does:** MIDI inputs and outputs.
- **When you need it:** Rarely; task: settings; for producer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Audio and MIDI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+N, D
- **Help line:** Choose MIDI keyboards and outputs.
- **Today:** Transport > MIDI devices
- **Moved by:** MG-601

<a id="ref-dialog-payloadinspectordialog"></a>
### Payload inspector

- **Id:** `dialog:PayloadInspectorDialog` (window or dialog)
- **What it does:** Shows exactly what a provider request would contain.
- **When you need it:** Rarely; task: ai_setup; for reviewer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > AI, then Inspect
- **Help line:** See exactly what would be sent to the AI provider, before anything is sent.
- **Today:** Provider studio > Inspect
- **Moved by:** MG-601

<a id="ref-dialog-qfiledialog-fluidsynth-library"></a>
### FluidSynth library

- **Id:** `dialog:QFileDialog:FluidSynth library` (window or dialog)
- **What it does:** Locate the FluidSynth library for SoundFont playback.
- **When you need it:** Rarely; task: settings; for producer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Audio and MIDI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > Audio and MIDI
- **Help line:** Point the studio to the FluidSynth library to play SoundFonts.
- **Today:** Instrument preview > FluidSynth
- **Moved by:** MG-601

<a id="ref-dialog-qfiledialog-folder-for-new-songs"></a>
### Folder for new songs

- **Id:** `dialog:QFileDialog:Folder for new songs` (window or dialog)
- **What it does:** Folder in which every new song is saved.
- **When you need it:** Rarely; task: settings; for new user, composer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Advanced
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > Advanced
- **Help line:** Where new songs are saved, by New song and by New song with AI. Songs made before stay where they are.
- **Today:** Settings > Advanced
- **Moved by:** MG-601

<a id="ref-dialog-qfiledialog-load-key-file"></a>
### Load key file

- **Id:** `dialog:QFileDialog:Load key file` (window or dialog)
- **What it does:** Load an API key from a file (classic setup path).
- **When you need it:** Rarely; task: ai_setup; for developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > AI
- **Help line:** Load an AI key from a file. The key is stored by Windows and never shown or saved in songs.
- **Today:** Models > Load key file
- **Moved by:** MG-591

<a id="ref-dialog-qfiledialog-soundfont"></a>
### SoundFont

- **Id:** `dialog:QFileDialog:SoundFont` (window or dialog)
- **What it does:** Pick a SoundFont file.
- **When you need it:** Rarely; task: settings; for producer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Audio and MIDI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > Audio and MIDI
- **Help line:** Pick a SoundFont file for richer instrument sound.
- **Today:** Instrument preview > SoundFont
- **Moved by:** MG-601

<a id="ref-dialog-qmessagebox-consent-needed"></a>
### Consent needed

- **Id:** `dialog:QMessageBox:Consent needed` (window or dialog)
- **What it does:** A role uses a cloud provider without consent yet.
- **When you need it:** Sometimes; task: ai_setup; for new user, composer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > AI
- **Help line:** This role would use a cloud AI; agree first or choose a local or offline option.
- **Today:** Role settings
- **Moved by:** MG-601

<a id="ref-dialog-qmessagebox-delete-transcripts"></a>
### Delete transcripts

- **Id:** `dialog:QMessageBox:Delete transcripts` (window or dialog)
- **What it does:** Confirm deleting transcripts.
- **When you need it:** Rarely; task: settings; for composer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Settings > AI, Transcripts
- **Help line:** Confirms deleting transcripts. Your music is never removed by this.
- **Today:** Transcripts > Delete
- **Moved by:** MG-601

<a id="ref-dialog-qmessagebox-remove-candidates"></a>
### Remove candidates

- **Id:** `dialog:QMessageBox:Remove candidates` (window or dialog)
- **What it does:** Confirm removing old candidates.
- **When you need it:** Rarely; task: settings; for composer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Advanced
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, S
- **Help line:** Confirms removing old candidates to free space. Versions of the song stay.
- **Today:** Storage and clean-up
- **Moved by:** MG-601

<a id="ref-dialog-storagedialog"></a>
### Storage and clean-up

- **Id:** `dialog:StorageDialog` (window or dialog)
- **What it does:** Storage use and candidate removal.
- **When you need it:** Rarely; task: settings; for composer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section Advanced
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, S
- **Help line:** See storage use and remove old candidates.
- **Today:** Tools > Storage and cleanup
- **Moved by:** MG-601

<a id="ref-dialog-transcriptcontrolsdialog"></a>
### Transcripts

- **Id:** `dialog:TranscriptControlsDialog` (window or dialog)
- **What it does:** Transcript keeping, export and deletion.
- **When you need it:** Rarely; task: settings; for composer, reviewer, developer
- **On the Studio tab:** Not on a Studio page: the Settings window, section AI
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, T
- **Help line:** Choose whether AI transcripts are kept (encrypted, off by default) and delete them.
- **Today:** Tools > Transcripts
- **Moved by:** MG-601

## Command palette only

<a id="ref-dialog-qfiledialog-export-production-midi-into"></a>
### Export production MIDI into

- **Id:** `dialog:QFileDialog:Export production MIDI into` (window or dialog)
- **What it does:** Folder for production MIDI.
- **When you need it:** Rarely; task: song; for producer
- **On the Studio tab:** Not on a Studio page: find it with the command palette or its menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, M
- **Help line:** Choose the folder for the production MIDI files.
- **Today:** File > Export production MIDI
- **Moved by:** MG-598

<a id="ref-dialog-qfiledialog-export-production-bundle-into"></a>
### Export production bundle into

- **Id:** `dialog:QFileDialog:Export production bundle into` (window or dialog)
- **What it does:** Folder for the bundle.
- **When you need it:** Rarely; task: song; for producer, developer
- **On the Studio tab:** Not on a Studio page: find it with the command palette or its menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+F, B
- **Help line:** Choose the folder for the production bundle.
- **Today:** File > Export bundle
- **Moved by:** MG-598

<a id="ref-dialog-qinputdialog-generate-with-extension"></a>
### Generate with extension

- **Id:** `dialog:QInputDialog:Generate with extension` (window or dialog)
- **What it does:** Pick the extension to generate with.
- **When you need it:** Rarely; task: create; for producer, developer
- **On the Studio tab:** Not on a Studio page: find it with the command palette or its menu
- **In the Panels tab:** Not anchored in the Panels tab
- **Keys:** Alt+T, G
- **Help line:** Pick which extension fills the selected track.
- **Today:** Tools > Generate (extension)
- **Moved by:** MG-598

## Retired

None.
