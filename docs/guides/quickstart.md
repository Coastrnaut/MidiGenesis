# Quickstart: your first song

Part 1 follows the AI-first path in the studio: the studio offers to compose with an AI model first, and composing
offline is always one choice away. Nothing connects to any provider until you choose AI and
agree. Part 2 makes a song on the command line.

Start `midigenesis_studio.exe` (installed copy, or the build-tree copy with Qt on `PATH`, see the
[build guide](build.md)). Anytime: **Help > Keyboard reference** (<kbd>F1</kbd>) lists every key,
**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds any command or panel by name, and **Help > Guided tour...**
shows an optional seven-step tour of the same path (it only explains and changes nothing). The start screen offers it once: refusing it,
or closing the studio while it is open, counts as skipped. Every panel starts with a
help line saying what it is for.

What the AI does: it drafts MIDI (plans, parts, changes) that you review and approve. It can be wrong, and nothing
reaches your accepted music without your approval. There are three ways to connect an AI. Claude with an API key is
billed to your own Anthropic key. A local model in LM Studio runs on this computer. Claude Code uses your own Claude
subscription, but only for some actions: see [Claude Code (subscription)](privacy-security.md#claude-code-subscription).

## The AI-first path

### Step 1: Open the studio

*Screenshot pending: the start screen has no capture yet.*

With no song open, the studio starts on the start screen. It offers, in this order: **Compose with AI**
(recommended, focused), **Compose offline**, your recent songs and **Start a short tour** (offered once). The
connection state is written in words, for example "Not connected". <kbd>Enter</kbd> picks the focused choice and
<kbd>Esc</kbd> closes the screen without choosing anything. **File > Start screen...** shows it again later.

### Step 2: Choose Compose with AI

Press **Compose with AI** on the start screen (or use **File > Compose with AI** at any time). If an AI model is
already connected and you agreed earlier, the studio goes straight to the AI composer; otherwise it asks how to
connect (step 3 and step 4). Nothing has been sent at this point.

### Step 3: Accept the connection

Before anything connects, the studio says what will be sent, to whom and why, and asks you to agree. If you do not
agree, nothing is sent and the studio says that it continues offline. Your answer is remembered per user; the studio
never contacts a provider by itself when it reopens, and never switches from one remote provider to another on its
own.

### Step 4: Connect Claude with your key, or use the local model

*Screenshot pending: the Connect Claude dialog has no capture yet.*

- **Claude**: paste your API key from the Claude Console into "Claude API key" and press **Connect**. The studio
  checks the key by listing the models (no generation, no cost), keeps it in Windows Credential Manager (never in the
  song or a file), shows it masked afterwards and picks the newest Opus model (or the model you pinned in AI
  settings). A rejected key is not stored; the dialog says so and you can paste it again. Use is billed to your key.
- **Local model**: if LM Studio is running on this computer with a model loaded, the studio finds it on the local
  loopback address only (it never scans the network) and offers it; the status says "Local model ready", "LM Studio
  running, no model loaded" or "LM Studio not found".

- **Claude Code**: the third way is not in this dialog. You turn it on in **AI settings**. It is a separate program that makes
  its own connection to Anthropic.

**File > Connect AI...** opens the same connection later, and **Tools > Settings...** (<kbd>Ctrl+,</kbd>) has the AI
section with the key, the local connection and the consent you gave. The connection state stays visible in the
status bar.

### Step 5: Write a brief


*Native capture of the Brief tab (the panel now also shows its help line on top).*

The AI composer opens on "Compose with AI steps" (step 1 of 5 there). Describe the song in the Brief tab in your own
words: style, mood, length, key, instruments. The brief is saved in the song before anything is asked. Then choose
**Ask AI for a plan**.

### Step 6: Review the plan


*Native capture of the Plan card tab.*

The model answers with a plan in MGL (sections, tracks, harmony). The studio checks it, stores it and only then shows
it in the Plan card; an invalid plan is sent back once with the reasons, and a plan that is still invalid is refused
with the reason. Read it in the Plan card and change it in the Plan editor if you like; nothing is generated yet.

### Step 7: Generate the song

Choose **Approve plan and generate**. The AI roles write the parts from the approved plan; progress shows real task
states ("N of M tasks finished"), never an invented percentage. The AI activity button in the status bar opens what
the AI is doing now and what it cost. **Cancel step** stops a running step; an uncertain request is never resent
automatically.

When the connected model supports tools (Claude, or an LM Studio model that reports tool use), each AI role works
with its own small set of musical tools: it reads its part of the song, drafts material, runs the same validation and
lock check the studio applies, and then stages its change. The step says so before it starts, with the number of
requests it may make: tools mean more requests, about twice the cost. Every tool change is only a proposal that waits
for your approval in step 8. To switch tools off for one role, open **View > Roles > Role settings**, untick "Offer
the role's curated musical tools (propose only)" and choose "Save for this song".

### Step 8: Approve the changes


*Native capture of the Approvals tab.*

Every generated change arrives as a candidate. In the Approvals tab (or the Session tab of "Compose with AI steps")
approve or reject each one. Approving applies exactly that change as one step that **Edit > Undo** (<kbd>Ctrl+Z</kbd>)
takes back; rejecting changes nothing. Locked tracks, chords and notes are never changed.

### Step 9: Edit notes and chords


*Native capture (Remote Desktop session, 96 DPI); not retouched.*

1. Switch with **View > Workspaces > Edit** (<kbd>Ctrl+2</kbd>). The piano roll shows the notes of every visible
   track; the active track is drawn in front and only its notes can be edited.
2. Pick the track in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
   <kbd>Alt+Up</kbd> in the roll.
3. Change notes yourself: press <kbd>B</kbd> for the draw tool, drag notes to move or resize them, or select with
   <kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd> and move them with <kbd>Up</kbd>, <kbd>Down</kbd>, <kbd>Left</kbd>
   and <kbd>Right</kbd>; <kbd>Delete</kbd> removes them.
4. Or ask the AI about a selection: open the context menu and choose **AI Regenerate**, **AI Vary** or **AI Revise**.
   They work on what you selected last, notes in the roll or bars in the timeline; the window names it before anything is sent.
   They use the model you connected, Claude or a local one; with none connected the window says how to connect one, and
   the offline engine still works.
   You see a preview first, and the result is a candidate for your approval, as in step 8. While a connected model works,
   you can go on or press **Cancel request**. Regenerate and Vary can be
   sparser or denser, lower or higher, or follow another line. The offline engine keeps the new notes in the range of
   the instrument, and the preview says when a goal was not reached.
5. **Edit > Redo** (<kbd>Ctrl+Y</kbd>) brings back an undone step; listen with **Transport > Play/Pause**
   (<kbd>Space</kbd>).

### Step 10: Review the song

*Screenshot pending: the review screens have no capture yet.*

The Review page (the page tab Review, <kbd>Ctrl+4</kbd>; mirror: **View > Workspaces > Review**) gathers approvals,
proposals, compare, alternatives, analysis, AI findings and history; <kbd>Ctrl+5</kbd> opens its History section
(**View > Workspaces > Review > History**), which lists every version. **View > Compare candidates** opens its Compare
section: the current song and a candidate side by side with A/B listening and metrics.

### Step 11: Export MIDI files


*Native capture (Remote Desktop session, 96 DPI); not retouched.*

1. Save first with **File > Save** (<kbd>Ctrl+S</kbd>); in a song workspace every finished change is already a saved
   version.
2. Choose **File > Guided export...**, tick what you want ("Full song MIDI", "One MIDI file per track", stem
   metadata, audio previews) and choose the folder and name. "Files to be written" lists every file first.
3. Press **Export**. Existing files are only replaced when you tick "Replace files"; Cancel writes nothing, and the
   song itself is never changed by an export. For a DAW-ready folder see [Export](professional.md#export).

**Where your song is.** A song made from the "Create a song" page is a song folder, by default under
`Documents\MidiGenesis\<title>` (you can choose another parent folder on that page for one song, or name one for all new songs in
**Settings > Advanced > Folder for new songs**; the program never moves songs that are there already). It saves every finished change as
a version. To open it again, pick it from the recent songs on the start screen (**File > Start screen...**), or start
the studio with `midigenesis_studio.exe --workspace <folder>`. **File > Open...** opens `.mgproj` project files only.
Opening never makes a song. If the song file isn't in the folder (a synchronised folder may still be waiting for it), the
studio says so and leaves the folder as it is.

**Opening another song while this one is unsaved.** A song with a star in the window title that is in no song folder
has changes that are not in a file. Before another song takes its place (**File > Open...**, a library entry, a recent song,
**File > New song...**, a new AI song), the studio asks **Save**, **Discard** or **Cancel**. Cancel opens nothing and
changes nothing. If saving fails, nothing is opened either. The question says whether **Edit > Undo** can bring the
song back after Discard: it can after an import or an exported song from the library, and it cannot after opening a
project or a song folder. A new AI song is already saved in its own folder when the question comes, so Cancel does not
lose it: the status bar names the folder and the recent songs list it.

**The song changes while you choose a file.** Compose goes on while the window for the file is open. If its song takes the
place of yours before you have chosen the file, nothing is saved, and nothing is closed, replaced or opened; the status bar
says so. **Edit > Undo** brings your song back. This holds for **File > Save**, for closing the studio, for **File > New**
and before another song is opened.

**Compose and the file of your song.** When Compose puts its song in place of one that you saved, **File > Save** asks where to
save the new song, also when you close the studio. Your old file stays as it is. After **Edit > Undo** back to the old song, Save asks
once more, so no file is written with another song unasked. A song that the composer makes from a brief is treated the same
way: after **Edit > Undo** back past its first approval, Save asks for a place, also when that song was saved under a new name before.

**Try the studio with a separate profile.** `midigenesis_studio.exe --profile <folder>` keeps the settings, the recent
songs, the app data and new songs in that folder instead of your own places. It never reads or stores a key on your
computer: a key you enter there is forgotten when the studio closes, and the status bar says so. The folder is made when it
is missing. If it can't be used (it is a file, nothing can be written in it, or it overlaps a folder where the studio keeps
your own things), the studio doesn't open; it says why and ends with exit code 2.

**Watch experiment runs.** `midigenesis_studio.exe --monitor <folder>` opens a monitor window for the experiment
runs saved in that folder: their state, each version of a song, the changed lines, the score changes and the saved
files. It can stop a run or go back to the previous chosen version, after asking you first.

## Offline: the same song without AI

Choose **Compose offline** on the start screen, or decline the connection in step 3. The studio says that it composes
offline, opens the "Create a song" page, and the built-in engines work with no setup: describe the song, press
**Create song** (<kbd>Ctrl+Enter</kbd> in the description), listen, then continue with steps 9 to 11. When AI work
fails (no key, key rejected, rate limit, no local model, consent declined, budget used up), the studio and the
requesting panel name the cause and offer **Continue offline**; offline work starts only after that notice, never
silently.

## Your first song on the command line

`midigenesis` is the command-line tool (a Release build, see the [build guide](build.md)). So that PowerShell can
run it by name, add its folder to your path once per window, from the repository folder:

```powershell
$env:PATH = "$PWD\build\windows-msvc\Release;$env:PATH"    # installed copy: use C:\MidiGenesis\bin instead
```

Then type `midigenesis` followed by a command, as in the sessions below. There, `...` stands for text that differs
between runs or machines.

`--version` names the version and the commit the program was built from (`commit` and its first 10 characters,
`with changes` when the source had uncommitted changes, or `commit unknown`).

```console mg-verify host=windows,linux,macos
$ midigenesis --version
midigenesis 0.1.0 commit ...
```

### Generate

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid bars=160 tracks=7 notes=6964 seconds=300 engine=algorithmic
```

- `--preset` picks one of the <!--count:presets-->59 genre profiles (`midigenesis presets` lists them; see the
  [engines guide](engines.md)).
- `--key` takes `NOTE:scale`, for example `D:minor`, `F#:dorian` or `C` (major); `--form` overrides the preset form
  with `label:bars,...`; `--title` sets the song title.
- `--project` also writes a `.mgproj` project that stores the request, so the export below can be reproduced.
- The same arguments and `--seed` always produce byte-identical MIDI.

You can also start from a short text prompt. It is read offline by a rule-based planner; no model is contacted:

```console mg-verify host=windows,linux,macos
$ midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out prompt.mid
prompt key: C major (stated "in C major")
prompt tempo: 70 BPM (stated "70 bpm")
prompt preset: ambient (matched "ambient")
wrote prompt.mid bars=18 tracks=5 notes=133 seconds=61.7143 engine=algorithmic
```

### Validate, analyze, render

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis validate ref.mid
...
$ midigenesis analyze ref.mgproj
"hardGatePassed": true,
$ midigenesis render ref.mgproj --out ref.wav
wrote ref.wav seconds=301 peak_dbfs=-2.2445 clipped=0 instruments=midigenesis-osc-v1
```

`validate` prints warnings and exits 5 only on errors. `analyze` prints JSON with the metrics, a composite score and
the hard gate (with every reason when it fails); the metrics are explained estimates, not judgements of quality.
`render` uses the built-in oscillator synth. To check a piece against a brief, see
[adherence](../cli/README.md#adherence).

### Export a production bundle and reproduce it

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis export ref.mgproj --dir . --name Composition_cli
bundle ...Composition_cli files=20
...
$ midigenesis reproduce Composition_cli/generation_settings.json
identical: identical canonical MIDI
```

If you repeat these lines, `export` stops with `bundle.exists` (exit 6), because the bundle is there already. Add `--replace`
to replace it. `generate --out` and `render --out` replace an older file without asking.

The bundle holds the full song MIDI, one MIDI file per track, variations, `score.musicxml`, `preview.wav` (skip it
with `--no-audio`), JSON reports and `manifest.json` with the SHA-256 of every file. `export_report.json` lists each
detail a written file drops, changes or fixes, so no difference from the stored score is silent.

### Batch and audiovisual package

```console mg-verify host=windows,linux,macos
$ midigenesis batch examples/electronic_set.json --dir batch
bundle ...Trance full length files=19
bundle ...Techno short files=17
bundle ...Synthwave sketch files=18
batch done=3 failed=0
```

Run this in the repository folder: an installed copy has no `examples` folder. See [examples/](../../examples/README.md) for the
config format. `av` writes an audiovisual package with the visual
feed for an external visualizer:

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset ambient --form a:4,b:4 --seed 9 --out short.mid --project short.mgproj
wrote short.mid bars=8 ...
$ midigenesis av short.mgproj --dir av --name short
av ...short feed_frames=... section_cues=2 beat_cues=... fps=30
```

### Strategies and presets

```console mg-verify host=windows,linux,macos
$ midigenesis catalog
...
299 strategies
$ midigenesis presets
...
59 presets
```

Plans in MGL are covered in the [MGL reference](../mgl/README.md), with a short sample plan in
[examples/morning_canon.mgl](../../examples/morning_canon.mgl). Every command is in the [command-line reference](../cli/README.md).

## Next steps

- [AI composer guide](ai-composer.md): modes, roles and providers, consent, cost, what is saved and interrupted work.
- [Professional guide](professional.md): the piano roll in depth, arrangement, versions, alternatives and shortcuts.
- [Privacy and security guide](privacy-security.md) and [troubleshooting](troubleshooting.md).

## Studio words

The words on the studio's main labels. Hover a label to see the same sentence.

- **Create**: The page where you describe a song in your own words and make it, with or without AI.
- **Edit**: The page where you change the notes and chords of the song.
- **Arrange**: The page where you shape the song's sections and tracks.
- **Review**: The page where you listen to the song, compare versions and check it before export.
- **Studio**: The view that shows the Create, Edit, Arrange and Review pages of the open song.
- **Panels**: The view that lists every panel of the studio by task, with what it is for.
- **Simple**: The level that shows only the panels needed to make a song.
- **Professional**: The level that also shows the detailed panels for editing, analysis and history.

## Reference: Quickstart: your first song with AI

MG-604 (rewrites the MG-573 quickstart). This guide follows the AI-first path: the studio offers to compose with an AI
model first, and composing offline is always one choice away. Nothing connects to any provider until you choose AI and
agree. The studio opens in Studio 2.0, the default layout since MG-406; the classic layout (`--shell=classic`) is not
covered here.

Every step names commands as they appear in the current studio. CTest `docs.round4_guide_mg604` (and
`docs.round3_guide_mg573` for the same file) checks every menu name and key below against the studio's command map
([keyboard map](../../tools/repo_check/data/ux/keyboard.md), itself compared with the live window by `test_keyboard_action_map`), every
cited test against the registered tests, the order of the eleven steps, that no retired command is named, and every
picture: only real captures of the studio are used, and a screen without a matching capture is marked as pending. The MG-609 capture tool
exists, but its native capture run has not been made yet (it shows windows and waits for the owner).

Start `midigenesis_studio.exe` (installed copy, or the build-tree copy with Qt on `PATH`, see the
[build guide](build.md)). Anytime: **Help > Keyboard reference** (<kbd>F1</kbd>) lists every key,
**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds any command or panel by name, and **Help > Guided tour...**
shows an optional seven-step tour of the same path (it only explains and changes nothing). The start screen offers it once: refusing it,
or closing the studio while it is open, counts as skipped. Every panel starts with a
help line saying what it is for; the [panel reference](../../tests/resources/generated/engineering/rounds/round4/panel-reference.md) describes every panel and where
it lives.

What the AI does: it drafts MIDI (plans, parts, changes) that you review and approve. It can be wrong, and nothing
reaches your accepted music without your approval. There are three ways to connect an AI. Claude with an API key is
billed to your own Anthropic key. A local model in LM Studio runs on this computer. Claude Code uses your own Claude
subscription, but only for some actions: see [Claude Code (subscription)](privacy-security.md#claude-code-subscription).

### The AI-first path

#### Step 1: Open the studio

*Screenshot pending: the start screen has no native capture yet (the MG-609 capture run has not been made).*

With no song open, the studio starts on the start screen. It offers, in this order: **Compose with AI**
(recommended, focused), **Compose offline**, your recent songs and **Start a short tour** (offered once). The
connection state is written in words, for example "Not connected". <kbd>Enter</kbd> picks the focused choice and
<kbd>Esc</kbd> closes the screen without choosing anything. **File > Start screen...** shows it again later.

Tested by `test_start_screen`, `core.shell_start_screen` and `test_guided_tour`.

#### Step 2: Choose Compose with AI

Press **Compose with AI** on the start screen (or use **File > Compose with AI** at any time). If an AI model is
already connected and you agreed earlier, the studio goes straight to the AI composer; otherwise it asks how to
connect (step 3 and step 4). Nothing has been sent at this point.

Tested by `test_start_screen`, `test_ai_connection_e2e` and `core.online_offer`.

#### Step 3: Accept the connection

Before anything connects, the studio says what will be sent, to whom and why, and asks you to agree. If you do not
agree, nothing is sent and the studio says that it continues offline. Your answer is remembered per user; the studio
never contacts a provider by itself when it reopens, and never switches from one remote provider to another on its
own.

Tested by `core.online_offer`, `release.offline_pre_acceptance` and `test_ai_connection_wiring`.

#### Step 4: Connect Claude with your key, or use the local model

*Screenshot pending: the Connect Claude dialog has no native capture yet (the MG-609 capture run has not been made).*

- **Claude**: paste your API key from the Claude Console into "Claude API key" and press **Connect**. The studio
  checks the key by listing the models (no generation, no cost), keeps it in Windows Credential Manager (never in the
  song or a file), shows it masked afterwards and picks the newest Opus model (or the model you pinned in AI settings). A rejected key is not stored; the
  dialog says so and you can paste it again. Use is billed to your key.
- **Local model**: if LM Studio is running on this computer with a model loaded, the studio finds it on the local
  loopback address only (it never scans the network) and offers it; the status says "Local model ready", "LM Studio
  running, no model loaded" or "LM Studio not found".

- **Claude Code**: the third way is not in this dialog. You turn it on in **AI settings**. It is a separate program that makes
  its own connection to Anthropic.

**File > Connect AI...** opens the same connection later, and **Tools > Settings...** (<kbd>Ctrl+,</kbd>) has the AI
section with the key, the local connection and the consent you gave. The connection state stays visible in the
status bar.

Tested by `test_connect_claude_dialog`, `core.claude_connect`, `test_local_detect`, `test_connection_status_indicator`
and `test_settings_window`.

#### Step 5: Write a brief


*Actual native capture of the Brief tab from the MG-302 batch (2026-12-01, before Round 4; the panel now also shows
its help line on top). A new capture waits for the MG-609 capture run.*

The AI composer opens on "Compose with AI steps" (step 1 of 5 there). Describe the song in the Brief tab in your own
words: style, mood, length, key, instruments. The brief is saved in the song before anything is asked. Then choose
**Ask AI for a plan**.

Tested by `test_ai_song_flow` and `core.ai_song_flow`.

#### Step 6: Review the plan


*Actual native capture of the Plan card tab from the MG-302 batch (2026-12-01, before Round 4). A new capture waits for the MG-609 capture run.*

The model answers with a plan in MGL (sections, tracks, harmony). The studio checks it, stores it and only then shows
it in the Plan card; an invalid plan is sent back once with the reasons, and a plan that is still invalid is refused
with the reason. Read it in the Plan card and change it in the Plan editor if you like; nothing is generated yet.

Tested by `test_plan_card_panel`, `test_plan_editor_panel` and `core.llm_song_plan`.

#### Step 7: Generate the song

Choose **Approve plan and generate**. The AI roles write the parts from the approved plan; progress shows real task
states ("N of M tasks finished"), never an invented percentage. The AI activity button in the status bar opens what
the AI is doing now and what it cost. **Cancel step** stops a running step; an uncertain request is never resent
automatically.

**Musical tools (MG-611).** When the connected model supports tools (Claude, or an LM Studio model that reports tool
use), each AI role works with its own small set of musical tools: it reads the part of the song it works on, drafts
material with the tools of its job (melody, harmony, rhythm, arrangement and so on), runs the draft check (the same
validation and lock check the studio applies; the role fixes every issue it reports) and then stages its change. The
step says so before it starts, with the number of requests it may make: tools mean more requests, about twice the
cost. Every tool change is only a proposal that waits for your approval in step 8, and locked tracks, chords and notes
are refused. To switch tools off for one role, open **View > Roles > Role settings**, untick "Offer the role's curated
musical tools (propose only)" and choose "Save for this song". In the older Composer session panel (the Create
page, <kbd>Ctrl+1</kbd>, or the Panels tab, group "Create and AI composer"; see the
[panel reference](../../tests/resources/generated/engineering/rounds/round4/panel-reference.md#composer-session)) the "Let the AI use musical tools" box,
ticked by default, switches them off for that session.
Which tools each role gets is listed in [role tool sets](../../tests/resources/generated/engineering/rounds/round4/role-toolsets.md).

Tested by `test_ai_song_flow`, `test_ai_activity_view`, `core.ai_activity`, `test_composer_role_tools` and
`core.role_tool_use`.

#### Step 8: Approve the changes


*Actual native capture of the Approvals tab from the MG-302 batch (2026-12-01, before Round 4). A new capture waits for the MG-609 capture run.*

Every generated change arrives as a candidate. In the Approvals tab (or the Session tab of "Compose with AI steps")
approve or reject each one. Approving applies exactly that change as one step that **Edit > Undo** (<kbd>Ctrl+Z</kbd>)
takes back; rejecting changes nothing. Locked tracks, chords and notes are never changed.

Tested by `test_approval_inbox_panel`, `core.approval_inbox` and `test_ai_song_flow`.

#### Step 9: Edit notes and chords


*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

1. Switch with **View > Workspaces > Edit** (<kbd>Ctrl+2</kbd>). The piano roll shows the notes of every visible
   track; the active track is drawn in front and only its notes can be edited.
2. Pick the track in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
   <kbd>Alt+Up</kbd> in the roll.
3. Change notes yourself: press <kbd>B</kbd> for the draw tool, drag notes to move or resize them, or select with
   <kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd> and move them with <kbd>Up</kbd>, <kbd>Down</kbd>, <kbd>Left</kbd>
   and <kbd>Right</kbd>; <kbd>Delete</kbd> removes them.
4. Or ask the AI about a selection: open the context menu and choose **AI Regenerate**, **AI Vary** or **AI Revise**.
   They work on what you selected last, notes in the roll or bars in the timeline; the window names it before anything is sent.
   They use the model you connected, Claude or a local one; with none connected the window says how to connect one, and
   the offline engine still works.
   You see a preview first, and the result is a candidate for your approval, as in step 8. While a connected model works,
   you can go on or press **Cancel request**. Regenerate and Vary can be
   sparser or denser, lower or higher, or follow another line. The offline engine keeps the new notes in the range of
   the instrument, and the preview says when a goal was not reached.
5. **Edit > Redo** (<kbd>Ctrl+Y</kbd>) brings back an undone step; listen with **Transport > Play/Pause**
   (<kbd>Space</kbd>).

Tested by `test_layered_roll_create`, `test_layered_roll_move`, `test_context_ai_actions` and
`core.contextual_actions`.

#### Step 10: Review the song

*Screenshot pending: the Round 4 review screens have no native capture yet (the MG-609 capture run has not been made).*

The Review page (the page tab Review, <kbd>Ctrl+4</kbd>; mirror: **View > Workspaces > Review**) gathers approvals,
proposals, compare, alternatives, analysis, AI findings and history; <kbd>Ctrl+5</kbd> opens its History section
(**View > Workspaces > Review > History**), which lists every version. **View > Compare candidates** opens its Compare
section: the current song and a candidate side by side with A/B listening and metrics.

Tested by `test_review_hub`, `test_compare_metrics_panel` and `test_timeline_compare_panel`.

#### Step 11: Export MIDI files


*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

1. Save first with **File > Save** (<kbd>Ctrl+S</kbd>); in a song workspace every finished change is already a saved
   version.
2. Choose **File > Guided export...**, tick what you want ("Full song MIDI", "One MIDI file per track", stem
   metadata, audio previews) and choose the folder and name. "Files to be written" lists every file first.
3. Press **Export**. Existing files are only replaced when you tick "Replace files"; Cancel writes nothing, and the
   song itself is never changed by an export.

Tested by `test_export_assistant` and `core.export_assistant_standalone`.

**Where your song is.** A song made from the "Create a song" page is a song folder, by default under
`Documents\MidiGenesis\<title>` (you can choose another parent folder on that page for one song, or name one for all new songs in
**Settings > Advanced > Folder for new songs**; the program never moves songs that are there already). It saves every finished change as
a version. To open it again, pick it from the recent songs on the start screen (**File > Start screen...**), or start
the studio with `midigenesis_studio.exe --workspace <folder>`. **File > Open...** opens `.mgproj` project files only.
Opening never makes a song. If the song file isn't in the folder (a synchronised folder may still be waiting for it), the
studio says so and leaves the folder as it is.

**Opening another song while this one is unsaved.** A song with a star in the window title that is in no song folder
has changes that are not in a file. Before another song takes its place (**File > Open...**, a library entry, a recent song,
**File > New song...**, a new AI song), the studio asks **Save**, **Discard** or **Cancel**. Cancel opens nothing and
changes nothing. If saving fails, nothing is opened either. The question says whether **Edit > Undo** can bring the
song back after Discard: it can after an import or an exported song from the library, and it cannot after opening a
project or a song folder. A new AI song is already saved in its own folder when the question comes, so Cancel does not
lose it: the status bar names the folder and the recent songs list it.

**The song changes while you choose a file.** Compose goes on while the window for the file is open. If its song takes the
place of yours before you have chosen the file, nothing is saved, and nothing is closed, replaced or opened; the status bar
says so. **Edit > Undo** brings your song back. This holds for **File > Save**, for closing the studio, for **File > New**
and before another song is opened.

**Compose and the file of your song.** When Compose puts its song in place of one that you saved, **File > Save** asks where to
save the new song, also when you close the studio. Your old file stays as it is. After **Edit > Undo** back to the old song, Save asks
once more, so no file is written with another song unasked. A song that the composer makes from a brief is treated the same
way: after **Edit > Undo** back past its first approval, Save asks for a place, also when that song was saved under a new name before.

### Offline: the same song without AI

Choose **Compose offline** on the start screen, or decline the connection in step 3. The studio says that it composes
offline, opens the "Create a song" page, and the built-in engines work with no setup: describe the song, press
**Create song** (<kbd>Ctrl+Enter</kbd> in the description), listen, then continue with steps 9 to 11. When AI work
fails (no key, key rejected, rate limit, no local model, consent declined, budget used up), the studio and the
requesting panel name the cause and offer **Continue offline**; offline work starts only after that notice, never
silently.

Tested by `test_offline_fallback_panel`, `core.offline_fallback`, `test_start_screen` and `ux.studio2_first_song`.

### Next steps

- [AI composer guide](ai-composer.md): modes, roles and providers, consent, cost, what is saved and interrupted work.
- [Making a full song and an album](ai-composer.md#reference-making-a-full-song-and-an-album-mg-640): the song stages, guards, budget, blind listening and the album.
- [Professional guide](professional.md): the piano roll in depth, arrangement, versions, alternatives and shortcuts.
- [Privacy and security guide](privacy-security.md) and [troubleshooting](troubleshooting.md).

## Reference: Tutorial: your first song

This tutorial assumes a Release build ([build guide](build.md)). Every command block marked as a console session
below is run by the documentation checker (`mg_repo_check docs-check`, CTest `docs.check`) against the current build, in
an empty folder that holds a copy of [examples/](../../examples/README.md); the output lines shown are checked, and
`...` stands for text that differs between runs or machines (paths, timings).

### Part 1: command line

In the sessions below `midigenesis` is the command-line tool. In PowerShell, point a variable at it and call it with
`&`, for example `$mg = ".\build\windows-msvc\Release\midigenesis.exe"` and then `& $mg generate ...`
(`C:\MidiGenesis\bin\midigenesis.exe` when installed).

```console mg-verify host=windows,linux,macos
$ midigenesis --version
midigenesis 0.1.0 commit ...
```

#### 1. Generate

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid bars=160 tracks=7 notes=6964 seconds=300 engine=algorithmic
```

- `--preset` picks one of the <!--count:presets-->59 genre profiles (`midigenesis presets` lists them; see the
  [engines guide](engines.md#genre-presets-and-profiles)).
- `--key` takes `NOTE:scale`, for example `D:minor`, `F#:dorian` or `C` (major).
- `--form` overrides the preset form with `label:bars,...`, for example `--form "a1:8,a2:8,b:8,a3:8"`.
- `--title` sets the song title; `--strategy ROLE=ID` picks a catalog strategy for a role.
- `--project` also writes a `.mgproj` project. It stores the request, so the export below can be reproduced.
- The same arguments and `--seed` always produce byte-identical MIDI.

You can also start from a short text prompt. The command-line tool turns it into a request with the offline
rule-based planner and never contacts a model. It first prints how it read the prompt (the `prompt key:`,
`prompt tempo:` and `prompt preset:` lines), then the `wrote` line:

```console mg-verify host=windows,linux,macos
$ midigenesis generate --prompt "calm ambient piece at 70 bpm in C major, 1 minute" --seed 3 --out prompt.mid
prompt key: C major (stated "in C major")
prompt tempo: 70 BPM (stated "70 bpm")
prompt preset: ambient (matched "ambient")
wrote prompt.mid bars=18 tracks=5 notes=133 seconds=61.7143 engine=algorithmic
```

#### 2. Validate, analyze, render

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis validate ref.mid
...
$ midigenesis analyze ref.mgproj
"hardGatePassed": true,
$ midigenesis render ref.mgproj --out ref.wav
wrote ref.wav seconds=301 peak_dbfs=-2.2445 clipped=0 instruments=midigenesis-osc-v1
```

`validate` prints warnings such as `score.overlap` (two notes of the same pitch overlapping) and still exits 0; it
exits 5 only on errors. `analyze` prints JSON with the metrics, a composite score and the hard gate;
`analyze --weights jazz` scores against another genre's weight profile, and `analyze --all` lists every metric of the
catalogue instead of the 39 baseline metrics. When the hard gate fails, `analyze` adds
`hardGateReasons` listing every reason; a range reason names the note, the instrument range used (from the track's
PROGRAM, also when that instrument is catalogued for another role, or the role default when the catalogue does not know
the PROGRAM) and any REGISTER, and `mgl compile` prints the same reasons after `gate: fail (N reasons, range check 2)`.
`analyze --gate-ranges` adds `hardGateRangeCheck`, the range every pitched track was judged by and the range check
version; it is also written when a range check fails. The metrics are explained estimates, not
judgements of quality ([metrics](engines.md#reference-metrics)). `render` uses the built-in oscillator synth
(`midigenesis-osc-v1`), not a SoundFont; sampled preview with a user-installed FluidSynth is a studio feature
([instrument preview](professional.md#instrument-preview-and-the-optional-fluidsynth-backend-mg-294)).

`midigenesis adherence ref.mgproj --brief brief.json` checks the piece against a brief and prints one JSON document
(`midigenesis.adherence/1`): the prompt items (tempo, key, meter, duration, genre, instruments) and the structure items
(sections by order with their bars, energy, roles, motif return and key; song roles and excluded pitch classes), each
hard or soft, with requested and actual values and, for structure items, the exact region. The brief is a JSON object
(`schema` `midigenesis.brief/1`, all fields optional: `prompt`, `tempo`, `key` such as `"D minor"`, `meter` such as
`"3/4"`, `duration_seconds`, `genre`, `instruments`, `plan` (a song plan object), `sections` (`label`, `bars`, `energy`,
`required_roles`, `excluded_roles`, `motif_return`, `key`), `required_roles`, `excluded_roles`,
`excluded_pitch_classes`, `energy_tolerance`, `reading` (how the prompt is read: 2 to 4; without it, as when the brief
was stored)) or an MGL plan file (its KEY, TEMPO, METER, SECTIONs and track ROLEs);
`--prompt TEXT` checks a prompt alone. A prompt is compiled offline; nothing contacts a model. Violations are reported
in the JSON (exit 0); exit 2 usage, 3 unreadable file, 4 malformed brief, 5 an invalid brief value (for example an
unknown field, `adherence.brief.field`). The key item compares the requested key with the key estimated from the notes;
the declared key is only shown. Over MCP the same check is `evaluate.adherence`.

```
{"schema":"midigenesis.brief/1","tempo":128,"key":"D minor","meter":"4/4","required_roles":["drums","bass"],
 "sections":[{"label":"intro","bars":16}]}
```

#### 3. Export a production bundle and reproduce it

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset progressive_trance --tempo 128 --key D:minor --seed 2026 --out ref.mid --project ref.mgproj
wrote ref.mid ...
$ midigenesis export ref.mgproj --dir . --name Composition_cli
bundle ...Composition_cli files=20
...
$ midigenesis reproduce Composition_cli/generation_settings.json
identical: identical canonical MIDI
```

Add `--no-audio` to skip `preview.wav`. When notes of the same key overlap on a track, the MIDI writer (since SMF export
version 2) ends the earlier note one tick before the restart in the written file; `export` prints every such rewrite in
`full_composition.mid` as a `midi_rewritten:` line (track, key, note ids and the old and new ticks) after the
`bundle` line (about 280 lines for this song, shown as `...` above), so the difference from the stored score is never silent. Every export also writes `export_report.json`, which lists each
detail a written file drops, changes or fixes (tempo and key changes the score cannot hold, notes of one chord notated with
one length, duplicate pitches, same-key overlaps and more) as one item with file, kind, track, tick and pitch; `export`
prints its path and an `export_drop:` count per kind. Bundle contents: `full_composition.mid`, `tracks\NN_<role>.mid` (one file
per track, all with the same tempo map), `variations\` (alternative melody, bass and arrangement), `score.musicxml`,
`preview.wav`, `composition.json`, `chord_progression.json`, `musical_structure.json`, `quality_report.json`,
`generation_settings.json`, `export_report.json` and `manifest.json` (SHA-256 of every file). `quality_report.json` gives
`hardGateRangeCheckVersion` beside `hardGatePassed`, the range check that gave the verdict (2 since MG-4139); a package
written before that has no such field, and its verdict is from version 1. The independent oracle `oracle.cli_bundle`
checks this bundle in CTest. An import into REAPER has been observed by an automated check; other DAWs have not been observed
([DAW compatibility](professional.md#reference-daw-compatibility-mg-104)).

#### 4. Batch, audiovisual package

```console mg-verify host=windows,linux,macos
$ midigenesis batch examples/electronic_set.json --dir batch
bundle ...Trance full length files=19
bundle ...Techno short files=17
bundle ...Synthwave sketch files=18
batch done=3 failed=0
```

Run this in the repository folder: an installed copy has no `examples` folder. See [examples/](../../examples/README.md) for the
config format. Batch bundles skip `preview.wav`.

`av` writes an audiovisual package (MIDI, preview audio, visual events) plus the frame-accurate visual feed used by
the projectM bridge ([visual bridge](professional.md#reference-visual-bridge-and-audiovisual-export-mg-130-mg-131-mg-296)):

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset ambient --form a:4,b:4 --seed 9 --out short.mid --project short.mgproj
wrote short.mid bars=8 ...
$ midigenesis av short.mgproj --dir av --name short
av ...short feed_frames=... section_cues=2 beat_cues=... fps=30
```

#### 5. Engines, strategies and plans

```console mg-verify host=windows,linux,macos
$ midigenesis catalog
...
299 strategies
$ midigenesis presets
...
59 presets
```

The catalog is described in [the strategy catalog](../README.md#strategy-catalog); plans in MGL are covered in the
[MGL reference](../mgl/README.md), with a short sample plan in [examples/morning_canon.mgl](../../examples/morning_canon.mgl).

### Part 2: the studio

The studio walkthrough moved to the [quickstart](#quickstart-your-first-song) (MG-573): it follows the Studio 2.0 layout that the
studio opens with since MG-406 (the Create, Edit, Arrange and Review pages) and checks every menu name and
key against the current command map. The classic layout described here before is still available with
`--shell=classic`; its commands are listed in the [keyboard map](../../tools/repo_check/data/ux/keyboard.md). How a song is stored,
saved and restored is in the [workspace format guide](../architecture/README.md#reference-song-workspace-format).

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

### Composer session panel (MG-221)

The studio's **Composer session** dock is the front end of the MG-218 coordinator. Its source is in
`src/gui/composer_session.h` and `src/gui/composer_session.cpp`.

For song sessions of a workspace project (modes, role routing, what is saved when, interrupted work), see the
[AI composer guide](ai-composer.md).

#### Starting a session

You can start a session in two ways:

- **Start from brief**: choose a genre ("lead composer chooses" or a catalog genre), a duration of 10 to 1200 seconds
  and a seed.
  1. The lead composer's plan is staged first. Approve or reject it.
  2. The session then runs the analysts, the proposing roles, the independent critic, the revision specialist and the
     reviewer.
- **Start from MGL plan**: the session works on the plan in the MGL plan panel, compiled with its own seed.

A session runs in the background. Every run uses its own composition state; the studio composition is updated only when
you approve a change.

#### What the panel shows

- **Plan**: the role order, the session status and the provider mode.
- **Proposed changes**: one row per change, with:
  - the id, role and stage;
  - the merge decision (kept, conflict, invalid, over budget);
  - the status (staged, re-staged, applied, rejected, withdrawn) and the pending id;
  - the bars and tracks it touches (its footprint);
  - the summary, and the reason when a change was not kept.
- **Role findings**: one row per finding, with its role, code, severity, bars, tracks and text.
- **Budget usage**: role steps, provider calls, output tokens ("not reported" when the provider gave no counts) and
  proposals.
- **Run log**: the coordinator's bounded, redacted log of role steps, decisions, staging, provider calls and the final
  status.

#### Approve, reject, cancel

- **Approve**: select a staged or re-staged row and press Approve. The change is applied through the composition state
  and the studio composition is replaced as one undo step ("Composer session: approve sN (role)"). The other staged
  changes are then re-staged on the new score, or withdrawn when they overlap the approved change.
- **Reject**: removes the change. Nothing is applied.
- **Cancel**: stops the session before the next role, including while the plan awaits your decision. Staged changes
  stay pending until you decide them.

#### Offline by default; provider use only with consent

"Use the selected provider" is off by default, and the session then runs fully offline. When you tick it, the provider
selected in the Models panel (*AI providers > Setup*) is used as follows:

- **Approved local endpoint**: used directly.
- **Claude**: used only after you allow network use in the MG-171 consent dialog, for that destination and model. If
  you do not allow it, the session runs offline and nothing is sent.
- **Provider calls**: limited by the session call budget, and all calls go through the consent gate.
- **Mock providers**: labelled "protocol test, not a real model".

#### Accessibility

Every control has an accessible name, and the panel lives in a dock that also has an accessible name.

#### Tests

`tests/gui/test_composer_session.cpp` runs offscreen only. No window or dialog is shown, and a test prompter replaces
the consent dialog. It covers:

- the offline journeys, from a plan and from a brief;
- reject and cancel;
- the mock remote workflow with consent denied and with consent granted;
- accessible names;
- the studio dock.
