# Quickstart: your first song with AI

> The public guide [docs/guides/quickstart.md](../../../guides/quickstart.md) is the maintained one. This longer lab copy is kept for its
> detail and sources; where the two differ, follow the public guide.

MG-604 (rewrites the MG-573 quickstart). This guide follows the AI-first path: the studio offers to compose with an AI
model first, and composing offline is always one choice away. Nothing connects to any provider until you choose AI and
agree. The studio opens in Studio 2.0, the default layout since MG-406; the classic layout (`--shell=classic`) is not
covered here.

Every step names commands as they appear in the current studio. CTest `docs.round4_guide_mg604` (and
`docs.round3_guide_mg573` for the same file) checks every menu name and key below against the studio's command map
([keyboard map](../../engineering/rounds/round3/ux/keyboard.md), itself compared with the live window by `test_keyboard_action_map`), every
cited test against the registered tests, the order of the eleven steps, that no retired command is named, and every
picture: only real captures of the studio are used, and a screen without a matching capture is marked as pending. The MG-609 capture tool
exists, but its native capture run has not been made yet (it shows windows and waits for the owner).

Start `midigenesis_studio.exe` (installed copy, or the build-tree copy with Qt on `PATH`, see the
[build guide](../../../guides/build.md)). Anytime: **Help > Keyboard reference** (<kbd>F1</kbd>) lists every key,
**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds any command or panel by name, and **Help > Guided tour...**
shows an optional seven-step tour of the same path (it only explains and changes nothing). Every panel starts with a
help line saying what it is for; the [panel reference](../../engineering/rounds/round4/panel-reference.md) describes every panel and where
it lives.

What the AI does: it drafts MIDI (plans, parts, changes) that you review and approve. It can be wrong, and nothing
reaches your accepted music without your approval. Using Claude is billed to your own Anthropic key; a local model in
LM Studio runs on this computer.

## The AI-first path

### Step 1: Open the studio

*Screenshot pending: the start screen has no native capture yet (the MG-609 capture run has not been made).*

With no song open, the studio starts on the start screen. It offers, in this order: **Compose with AI**
(recommended, focused), **Compose offline**, your recent songs and **Start a short tour** (offered once). The
connection state is written in words, for example "Not connected". <kbd>Enter</kbd> picks the focused choice and
<kbd>Esc</kbd> closes the screen without choosing anything. **File > Start screen...** shows it again later.

Tested by `test_start_screen`, `core.shell_start_screen` and `test_guided_tour`.

### Step 2: Choose Compose with AI

Press **Compose with AI** on the start screen (or use **File > Compose with AI** at any time). If an AI model is
already connected and you agreed earlier, the studio goes straight to the AI composer; otherwise it asks how to
connect (step 3 and step 4). Nothing has been sent at this point.

Tested by `test_start_screen`, `test_ai_connection_e2e` and `core.online_offer`.

### Step 3: Accept the connection

Before anything connects, the studio says what will be sent, to whom and why, and asks you to agree. If you do not
agree, nothing is sent and the studio says that it continues offline. Your answer is remembered per user; the studio
never contacts a provider by itself when it reopens, and never switches from one remote provider to another on its
own.

Tested by `core.online_offer`, `release.offline_pre_acceptance` and `test_ai_connection_wiring`.

### Step 4: Connect Claude with your key, or use the local model

*Screenshot pending: the Connect Claude dialog has no native capture yet (the MG-609 capture run has not been made).*

- **Claude**: paste your API key from the Claude Console into "Claude API key" and press **Connect**. The studio
  checks the key by listing the models (no generation, no cost), keeps it in Windows Credential Manager (never in the
  song or a file), shows it masked afterwards and picks the newest Opus model (or the model you pinned in AI settings). A rejected key is not stored; the
  dialog says so and you can paste it again. Use is billed to your key.
- **Local model**: if LM Studio is running on this computer with a model loaded, the studio finds it on the local
  loopback address only (it never scans the network) and offers it; the status says "Local model ready", "LM Studio
  running, no model loaded" or "LM Studio not found".

**File > Connect AI...** opens the same connection later, and **Tools > Settings...** (<kbd>Ctrl+,</kbd>) has the AI
section with the key, the local connection and the consent you gave. The connection state stays visible in the
status bar.

Tested by `test_connect_claude_dialog`, `core.claude_connect`, `test_local_detect`, `test_connection_status_indicator`
and `test_settings_window`.

### Step 5: Write a brief

![AI composer, Brief tab](../../../guides/images/native-20261201T215711Z/studio2-dock-dockComposer-tab-brief.png)

*Actual native capture of the Brief tab from the MG-302 batch (2026-12-01, before Round 4; the panel now also shows
its help line on top). A new capture waits for the MG-609 capture run.*

The AI composer opens on "Compose with AI steps" (step 1 of 5 there). Describe the song in the Brief tab in your own
words: style, mood, length, key, instruments. The brief is saved in the song before anything is asked. Then choose
**Ask AI for a plan**.

Tested by `test_ai_song_flow` and `core.ai_song_flow`.

### Step 6: Review the plan

![AI composer, Plan card tab](../../../guides/images/native-20261201T215711Z/studio2-dock-dockComposer-tab-plan_card.png)

*Actual native capture of the Plan card tab from the MG-302 batch (2026-12-01, before Round 4). A new capture waits for the MG-609 capture run.*

The model answers with a plan in MGL (sections, tracks, harmony). The studio checks it, stores it and only then shows
it in the Plan card; an invalid plan is sent back once with the reasons, and a plan that is still invalid is refused
with the reason. Read it in the Plan card and change it in the Plan editor if you like; nothing is generated yet.

Tested by `test_plan_card_panel`, `test_plan_editor_panel` and `core.llm_song_plan`.

### Step 7: Generate the song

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
[panel reference](../../engineering/rounds/round4/panel-reference.md#composer-session)) the "Let the AI use musical tools" box,
ticked by default, switches them off for that session.
Which tools each role gets is listed in [role tool sets](../../engineering/rounds/round4/role-toolsets.md).

Tested by `test_ai_song_flow`, `test_ai_activity_view`, `core.ai_activity`, `test_composer_role_tools` and
`core.role_tool_use`.

### Step 8: Approve the changes

![AI composer, Approvals tab](../../../guides/images/native-20261201T215711Z/studio2-dock-dockComposer-tab-approvals.png)

*Actual native capture of the Approvals tab from the MG-302 batch (2026-12-01, before Round 4). A new capture waits for the MG-609 capture run.*

Every generated change arrives as a candidate. In the Approvals tab (or the Session tab of "Compose with AI steps")
approve or reject each one. Approving applies exactly that change as one step that **Edit > Undo** (<kbd>Ctrl+Z</kbd>)
takes back; rejecting changes nothing. Locked tracks, chords and notes are never changed.

Tested by `test_approval_inbox_panel`, `core.approval_inbox` and `test_ai_song_flow`.

### Step 9: Edit notes and chords

![Studio 2.0 Edit page with the layered piano roll (Simple level, dark theme)](../../../guides/images/native-20261201T215711Z/studio2-window-edit-simple-dark.png)

*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

1. Switch with **View > Workspaces > Edit** (<kbd>Ctrl+2</kbd>). The piano roll shows the notes of every visible
   track; the active track is drawn in front and only its notes can be edited.
2. Pick the track in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
   <kbd>Alt+Up</kbd> in the roll.
3. Change notes yourself: press <kbd>B</kbd> for the draw tool, drag notes to move or resize them, or select with
   <kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd> and move them with <kbd>Up</kbd>, <kbd>Down</kbd>, <kbd>Left</kbd>
   and <kbd>Right</kbd>; <kbd>Delete</kbd> removes them.
4. Or ask the AI about a selection: open the context menu and choose **AI Regenerate**, **AI Vary** or **AI Revise**.
   You see a preview first, and the result is a candidate for your approval, as in step 8.
5. **Edit > Redo** (<kbd>Ctrl+Y</kbd>) brings back an undone step; listen with **Transport > Play/Pause**
   (<kbd>Space</kbd>).

Tested by `test_layered_roll_create`, `test_layered_roll_move`, `test_context_ai_actions` and
`core.contextual_actions`.

### Step 10: Review the song

*Screenshot pending: the Round 4 review screens have no native capture yet (the MG-609 capture run has not been made).*

The Review page (the page tab Review, <kbd>Ctrl+4</kbd>; mirror: **View > Workspaces > Review**) gathers approvals,
proposals, compare, alternatives, analysis, AI findings and history; <kbd>Ctrl+5</kbd> opens its History section
(**View > Workspaces > Review > History**), which lists every version. **View > Compare candidates** opens its Compare
section: the current song and a candidate side by side with A/B listening and metrics.

Tested by `test_review_hub`, `test_compare_metrics_panel` and `test_timeline_compare_panel`.

### Step 11: Export MIDI files

![Guided export dialog](../../../guides/images/native-20261201T215711Z/studio2-dialog-ExportAssistantDialog.png)

*Actual native capture from the MG-302 batch (Remote Desktop session, 96 DPI); not retouched.*

1. Save first with **File > Save** (<kbd>Ctrl+S</kbd>); in a song workspace every finished change is already a saved
   version.
2. Choose **File > Guided export...**, tick what you want ("Full song MIDI", "One MIDI file per track", stem
   metadata, audio previews) and choose the folder and name. "Files to be written" lists every file first.
3. Press **Export**. Existing files are only replaced when you tick "Replace files"; Cancel writes nothing, and the
   song itself is never changed by an export.

Tested by `test_export_assistant` and `core.export_assistant_standalone`.

**Where your song is.** A song made from the "Create a song" page is a song folder, by default under
`Documents\MidiGenesis\<title>` (you can choose another parent folder on that page). It saves every finished change as
a version. To open it again, pick it from the recent songs on the start screen (**File > Start screen...**), or start
the studio with `midigenesis_studio.exe --workspace <folder>`. **File > Open...** opens `.mgproj` project files only.

## Offline: the same song without AI

Choose **Compose offline** on the start screen, or decline the connection in step 3. The studio says that it composes
offline, opens the "Create a song" page, and the built-in engines work with no setup: describe the song, press
**Create song** (<kbd>Ctrl+Enter</kbd> in the description), listen, then continue with steps 9 to 11. When AI work
fails (no key, key rejected, rate limit, no local model, consent declined, budget used up), the studio and the
requesting panel name the cause and offer **Continue offline**; offline work starts only after that notice, never
silently.

Tested by `test_offline_fallback_panel`, `core.offline_fallback`, `test_start_screen` and `ux.studio2_first_song`.

## Next steps

- [AI composer guide](../../../guides/ai-composer.md): modes, roles and providers, consent, cost, what is saved and interrupted work.
- [Making a full song and an album](song-and-album.md): the song stages, guards, budget, blind listening and the album.
- [Professional guide](../../../guides/professional.md): the piano roll in depth, arrangement, versions, alternatives and shortcuts.
- [Privacy and security guide](../../../guides/privacy-security.md) and [troubleshooting](../../../guides/troubleshooting.md).
