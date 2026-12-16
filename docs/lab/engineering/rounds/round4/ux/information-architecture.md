# Round 4 information architecture (MG-584)

Status: design (2026-12-01), partly built. MG-596 (2026-12-02) built the four Studio pages and placed their panels (the
catalogue's `current` and `reachable_today` fields say where each item is now; `built_features` lists the features that
made their moves). MG-597 (2026-12-02) built the Panels tab (section 2.3) with the owner's move semantics and
Ctrl+Tab. Anything not marked as built describes the target.

**Owner decisions of 2026-12-02** (they replace section 8's open questions and override this document where it differs):
1. Opening a panel from the Panels tab moves it there (one place, state kept); it goes back when opened from its page.
2. One Review page absorbs Analyze, History, Compare, Approvals and the review role views; Ctrl+5 opens Review > History.
3. Studio/Panels switching is Ctrl+Tab (tab-style) plus a visible tab bar, not Ctrl+0; F6 region jumps (MG-528) stay.
The moves are made by the Round 4 features named in the catalogue (MG-586..MG-602). Wireframes below are conceptual
descriptions, not screenshots, and no usability study was run (owner decision: no participant study); step counts are
design targets.

Single source: [ia-catalogue.json](../../../../../../resources/ux/ia-catalogue.json), rendered as [ia-catalogue.md](../../../../../../tests/resources/generated/engineering/rounds/round4/ux/ia-catalogue.md). It has one item
for every dock, dock tab, page, window area, dialog, menu and menu command of both shells (215 items covering all 245
ids of the inventories) with purpose, users, frequency, task, Round 4 home, Panels group, keyboard path, help text and
the feature that moves it. CTest `governance.ia_catalogue` (`mg_repo_check ia-catalogue`) fails on a missing item, a
missing home or purpose, a primary item homed only in the View menu, the Panels tab or the palette, a duplicate id or an
unknown feature. The help text there is the source for MG-599 (panel help and empty states) and MG-605 (panel
reference); MG-598 (command palette) takes its one-line descriptions from the same items.
The panel reference is generated as [panel-reference.md](../../../../../../tests/resources/generated/engineering/rounds/round4/panel-reference.md) (`mg_repo_check panel-reference`, CTest
`docs.panel_reference`).

Builds on the Round 3 design: [MG-309 information architecture](../../../../../../tools/repo_check/data/ux/information-architecture.md) and its
[capability map](../../../../../../tools/repo_check/data/ux/capability-map.md), [MG-399 dock consolidation](../../../../../../specs/399-mg-399-dock-consolidation/research.md)
and [MG-406 shell parity](../../round3/performance/measured-results.md#shell-parity-and-default-shell-mg-406).

## 1. What is wrong today

Read from the source tree and the guides on 2026-12-01:

- The quickstart's "review a proposal" step starts with **View > Composer workbench**; approvals, compare, roles and
  history decisions are spread over the Compose, Analyze and History workspaces and three right-hand docks.
- 26 panels live only as tabs inside docks (17 AI composer tabs, 9 Compare tabs) and 12 role views are reached
  through **View > Roles**; 7 Studio 2.0 docks are reached only through **View > Panels** or the professional level.
- Four built panels are reachable from no menu at all: region locks, arrangement templates, timeline comparison and the
  AI work overlay; the provider hand-off dialog is not opened anywhere.
- The only path that sends a brief to a model is the older Composer session tab; the Create page drafts offline.
- Provider setup is a dock tab that people must find; nothing on the first screen offers AI.
- The Studio 2.0 Transport menu has two "Return to start" commands (the classic one with Ctrl+Home and a second one
  added by the shell without a key).

## 2. Navigation model

### 2.1 Two top-level tabs: Studio | Panels

The window keeps one song, one selection, one history and one transport (Round 3 rule: one durable song workspace, no
competing score). Above the work area sit two top-level tabs:

- **Studio**: where people work. Four task pages, each with its panels placed where they are used.
- **Panels**: every panel of the studio, anchored in a fixed place, grouped by task, each with its name, purpose and
  when it is needed.

Switching: one click on the tab, or **Ctrl+Tab** (toggles Studio and Panels; owner decision 2026-12-02). Switching changes the view
only: song, revision, selection, locks, draft or accepted state and the transport position (including playback) stay
as they are. The Studio tab remembers its page and scroll position; the Panels tab remembers its open panel.

### 2.2 Studio task pages

| Page | Key | Today | Purpose |
|---|---|---|---|
| Create | Ctrl+1 | Compose workspace | AI song flow first: brief, plan, run, progress; offline path beside it |
| Edit | Ctrl+2 | Edit workspace | Notes and chords: layered roll, tracks, inspector, locks, AI actions on a selection |
| Arrange | Ctrl+3 | Arrange workspace | Sections, tracks, instruments, mixer, lanes and templates on the timeline |
| Review | Ctrl+4 | Analyze + History workspaces, Compare dock, Workbench, Approvals, review role views | Decide: approvals, compare, quality, alternatives, AI findings, history |

Analyze and History become sections of Review (built: the MG-596 Review page holds the MG-600 Review hub, whose Summary
and Versions views are the former Analyze and History pages). Ctrl+5 keeps working and opens Review > History. Built page table (MG-596): `src/shell/layout.cpp` and
specs/596-mg-596-main-window-layout-redesign/data-model.md; a panel may show on more than one page, its Panels-tab anchor
stays single.
The level switch (Simple / Professional, MG-602) stays: it shows more or fewer contextual panels on each page; it never
hides a primary task.

### 2.3 Panels tab layout

A left list of eight groups, in this order; selecting a panel shows it in the main area, full size, with its help
line on top ("What it is for" and "When you need it", from the catalogue).

| Group | Holds (examples) |
|---|---|
| Create and AI composer | AI composer tabs (brief, templates, prompt history, plan, run policy, run controls, next step, offline fallback), MGL plan, Generators |
| Edit | Tracks, Chords, Context inspector, Region locks |
| Arrange and sound | Track manager, Section inspector, harmony, motif and energy lanes, Sound, Instrument browser, Track mixer, Arrangement templates |
| Review and compare | Approvals, proposal details, Workbench, Compare tabs, Quality, Evaluation, Alternatives, Variants, Timeline comparison |
| AI roles | Roles views (catalogue, task cards, progress map, filters, queue, findings, hand-offs, conflicts, results, stage history, review coverage, role settings), AI work overlay |
| AI setup and cost | AI setup, Provider studio, Cost and tokens (Role settings is anchored in AI roles) |
| Song, files and history | Library |
| Status and tasks | Jobs, Notifications |

Anchoring rules:

- Every panel has exactly one anchor (its `panels_group`), even when it also appears on a Studio page. It is the same
  widget and the same state, shown in one place at a time: opening it in the Panels tab moves it there; going back to
  the Studio tab puts it back on its page (Qt reparenting keeps state, as MG-399 does).
- A panel opened in the Panels tab stays open and in place until the person picks another one; switching to Studio and
  back returns to it.
- Panels keep their stable object names and saved layouts keep working (S383); the classic shell is unchanged.
- The Panels tab never opens a provider panel by itself and opening any panel sends nothing.

### 2.4 Start screen

The first screen (MG-586) offers, in this order: **Compose with AI** (recommended), **Compose offline**, **Open recent**
(the Library list) and **Open...**, with the connection state shown ("Not connected", "Claude connected", "Local model
found"). Compose with AI leads to the one-step connect (MG-587: paste a key, consent, newest Opus) or the detected local
model (MG-589) when nothing is connected yet, then to Create. Compose offline goes straight to Create with the offline
path selected. Recovery of interrupted work is offered here before anything else, never resent by itself. Target: a
composing state in at most 3 actions.

### 2.5 AI first, offline announced

- Create opens with the AI path selected when a provider is connected and consent recorded; otherwise it shows a
  connect card and the offline path, with the reason in words.
- When AI work fails or the person declines, the Offline fallback notice on Create says what stopped, what is kept and
  offers to continue offline; it never switches by itself and never switches from one remote provider to another
  (MG-585, MG-590).
- Provider setup, consent and budgets move to Settings > AI, reached in one click from the header connection status.
  Nothing connects before the person accepts.

### 2.6 Command palette and Settings

- Ctrl+K (MG-598) finds every command, panel and setting by name with the catalogue's one-line description. It is a
  second path; 11 rarely used commands and their 3 dialogs live only there and in their menus (production exports, fold
  commands, extra windows, layout save and reset, generate with extension).
- One Settings window (MG-601) with sections AI, Audio and MIDI, Appearance, Keyboard and Advanced replaces the theme
  and text-size menu items, MIDI devices, keyboard shortcuts, extensions, storage clean-up, transcripts, role settings
  and provider setup as separate places. The menus keep their commands as shortcuts into the right section.

## 3. Conceptual wireframes

Conceptual descriptions only; positions are design intent, not measured layouts.

### Header (every page)

Left: song name, version, save state ("Saved", "Saving", "Save failed" with Retry and Save recovery copy). Centre: the
two top-level tabs Studio | Panels, under them the page tabs Create, Edit, Arrange, Review. Right: connection status
(click: Settings > AI), AI activity (running, waiting for review, failed counts, cost; click: activity view with Jobs,
queue and cost), notifications bell, search field (Ctrl+K), level switch, help (F1). Below: transport (play, stop,
position, loop, follow playhead, tempo, key, meter), undo and redo.

### Create

- Centre: "Create a song" with the description field, style, tempo, length and key, and the choice "Compose with AI" /
  "Compose offline"; More options opens the full composition wizard (Ctrl+G).
- Right, after the brief is stored: Plan card, then Plan editor; Templates and Prompt history as tabs of the brief.
- Below the plan: progress (Run controls, Next step, Progress map, Queue), with the Offline fallback notice when it
  applies. Run settings (mode, budget) folded under the progress area.
- Professional level adds: Composer session (in-memory roles), Generators and MGL plan links into the Panels tab.

### Edit

- Centre: layered piano roll (active track in front, ghost layers), velocity and expression lanes, single-track roll
  as a second view.
- Left: Tracks. Right: Context inspector with Chords and Region locks as tabs; AI actions on a selection (Regenerate,
  Region instructions, Inline correction) in a selection menu and the right panel.
- Recording: Take review appears after Stop.

### Arrange

- Centre: arrangement timeline with the task event strip below and an optional AI work overlay.
- Left: Track manager (with Tracks). Right: Section inspector, Arrangement templates.
- Bottom: Sound (source and instrument preview), Instrument browser, Track mixer; professional level adds harmony,
  motif and energy lanes.

### Review

- Left: an inbox of things to decide: Approvals (stored proposals), Workbench proposals, conflicts, findings.
- Centre: the selected item in Compare (candidates, differences, side by side, A/B, metrics, notes, preferences,
  revision requests, ranking) with Approve, Reject and Promote.
- Sections below or as tabs: Quality, Evaluation, Alternatives and variants, Review coverage, Results, History
  (versions, branches, merge, search, backups, timeline comparison).
- Target: every review action within 2 steps of opening Review (MG-600 acceptance).

### Panels tab

Left: the eight groups as a tree, each panel with its name and one-line purpose. Main area: the selected panel with its
help line on top. A "Show on its page" action returns to the panel's Studio page.

## 4. What moves where (compared with today)

Counts from the catalogue (215 items):

| Round 4 home | Items |
|---|---|
| Studio pages (page itself) | 10 |
| Contextual panels and commands on Create | 20 |
| Contextual on Edit | 9 |
| Contextual on Arrange | 12 |
| Contextual on Review | 41 |
| Contextual in the header (transport, save state, menus, search, activity) | 53 |
| Contextual on the start screen | 17 |
| Settings (AI 10, Audio and MIDI 5, Appearance 6, Keyboard 2, Advanced 5) | 28 |
| Panels tab only | 9 |
| Command palette only (and menus) | 14 |
| Retired | 2 |

Main moves:

| Today | Round 4 | Feature |
|---|---|---|
| View > Composer workbench (quickstart step) | Review > Proposals | MG-600 |
| AI composer > Approvals, Proposal, Variants tabs | Review | MG-600 |
| Compare candidates dock (View > Compare candidates) | Review > Compare | MG-600 |
| Analyze and History workspaces | Review sections | MG-600 |
| AI composer > Brief, Plan card, Plan editor, Run controls, Next step, Offline fallback | Create page | MG-592, MG-593, MG-595, MG-590 |
| AI providers dock (Setup, Provider studio), Role settings, Transcripts | Settings > AI, from the header connection status | MG-601 |
| Jobs, Cost and tokens, queue, progress map | AI activity view from the header | MG-595 |
| Library dock | Start screen > Open recent | MG-586 |
| View > Roles submenu | Panels > AI roles; review views on Review | MG-597, MG-600 |
| View > Panels submenu | Retired as a primary path (kept as a mirror): Panels tab (Ctrl+Tab) and the pages | MG-596, MG-597 |
| Region locks, templates, timeline comparison, AI work overlay (not reachable) | Edit, Arrange, Review, Arrange | MG-596, MG-600, MG-595 |
| Theme, text size, reduce motion (View menu) | Settings > Appearance | MG-601 |
| Second "Return to start" in the Studio 2.0 Transport menu | Retired: Return to start (Ctrl+Home) | MG-596 |

Nothing else is removed. Every View > Panels command stays as a palette entry that opens the panel on its page during
migration; menus stay as shortcuts.

## 5. Rules

1. **No primary task depends on the View menu.** The 32 primary items (create with AI or offline, edit notes, arrange
   instruments, review and approve, compare, save, export, transport, undo, navigation, connection and save state) are
   homed on a Studio page, as a contextual panel of a page, in the header or on the start screen. The checker refuses a
   primary item homed in the Panels tab, the palette, a retire or a `View >` path.
2. **Every panel has an anchor and help text.** Every dock, dock tab and built panel names a Panels group; every item
   that is not retired has help text of at most 200 characters in plain words without object names.
3. **One path per task, secondary paths allowed.** Menus, the Panels tab and the palette are second ways in, never the
   only one for a primary task (S723).
4. **Views never change music.** Switching tabs, pages or level changes nothing in the song, locks, revision,
   selection or transport (S382; Round 3 rule).
5. **Nothing contacts a provider by being shown.** Settings > AI, the Panels tab and the activity view only read state;
   consent comes before any request and the fallback is announced.
6. **The catalogue is the authority.** Names, purposes and help of panels come from ia-catalogue.json; a new dock,
   action, dialog or tab fails CTest until it is catalogued.

## 6. Round 3 decisions kept

One durable song workspace for all views; MG-399 merged docks (the AI providers and AI composer docks stay as the
containers their tabs come from); MG-406 default shell with the classic shell behind `--shell=classic`; stable dock
object names and layout versions; existing shortcuts (Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Z, Ctrl+Y, Ctrl+G, Ctrl+R, Ctrl+K,
Space, period, F1, F6, Ctrl+1..5, Ctrl+Shift+L, Ctrl+F7..F11); offline default with the Round 4 owner amendment
(MG-585) for the AI offer.

## 7. Divergences and limits

- MG-583 (onboarding research) runs in parallel; this design cites Round 3 sources S380 (heuristics), S381
  (progressive disclosure), S382 (views over one set of tracks), S383 (layout state by object name), S388 (colour not
  the only cue) and S723 (consistency). No new source was registered.
- The plan numbers command palette MG-598, panel help MG-599 and panel reference MG-605; the catalogue uses these.
- The committed MG-302 inventory enumerates the classic window only; Studio 2.0 actions and docks come from the static
  scan and the dock tabs from the source tables. Inner tabs of the Workbench (Plan, Proposals, Tools, Roles) and of
  Evaluation (Plot, Self-similarity, Curves, Tracks, Differences) and individual controls are covered by their panel.
- Reachability and wording are checked by script; comfort and discoverability for people are not measured.

## 8. Open questions for the owner (answered 2026-12-02, see the status block)

1. **Panels tab behaviour**: should a panel opened in the Panels tab move there (one place at a time, as designed) or
   should the Panels tab show a second live copy beside the Studio page? A copy is more flexible but doubles widgets.
2. **Review replaces Analyze and History**: is merging the two workspaces into one Review page acceptable, keeping
   Ctrl+5 as Review > History?
3. **Switch key**: is Ctrl+0 acceptable for Studio/Panels (it is "reset zoom" in browsers), or prefer F12?

## 9. How the built parts behave

This section replaces six separate design pages (MG-403, MG-404, MG-405, MG-532, MG-598 and MG-599). It describes the
studio as built. Each part was checked by automated tests on the offscreen platform only, with no usability study.
The old pages can be read with `git show 2900b4bb7:<old path>`; the paths are listed in
`specs/1113-mg-1113-reader-migration-resource-moves/w2-pages.tsv`.

### 9.1 Themes, icons and track colours (MG-403)

**Themes.** View offers Follow system theme (the default), Light theme, Dark theme and High contrast. Only one is
active and it is checked in the menu. The choice is stored per user in the setting `ui/theme` (`system`, `light`,
`dark` or `high-contrast`; any other value counts as `system`) and is applied when the studio opens. Follow system theme
uses High contrast while Windows high contrast is on, otherwise Dark while the Windows colour scheme is dark, otherwise
Light, and it follows later changes of the system setting. An explicit choice ignores the system.

Every theme takes its colours from the MG-312 design tokens (MG-533 palettes). The palette is set on the window and for
the whole application, so menus, popups and dialogs opened later match. In Studio 2.0 the layered roll and its lanes,
both arrangement timelines and the track manager use the same theme. Custom track colours chosen in the track manager
reach the layered roll, with the MG-410 contrast fallback. The classic single-track roll keeps its own colours.

Before MG-403 no theme was applied at start: on a Windows host in dark mode the menus and header were dark while the
canvases stayed light. Window renders from the host after the change are in `.autonomy/evidence/MG-403/screenshots/`
(`mg-403-dark-host-*.png`, 1280x720; 0 inaccessible controls). They were renamed from the MG-402 capture names listed in
`capture-scale1.txt`.

**Icons.** The only icons are the 16 original MG-312 drawings (`resources/design/icons/`). They
are embedded at build time and drawn as vectors in the text colour of their control, at the display's pixel ratio. An
icon never stands alone:

| Control | Icon | Text kept |
|---|---|---|
| `transportPlay` | play | "Play" / "Pause" |
| `transportStop` | stop | "Stop" |
| `transportLoop` | loop | "Loop" |
| `headerSaveIcon` beside `headerSaveState` | saved (saved, saved to file), saving, not-saved, save-failed, lock (read-only); none for "No changes" | the save-state word, which is also the icon's spoken name |

Icons inherit the audited text contrast (MG-533 design target: at least 4.5:1). `test_theme_tokens` measures at least 3:1
against the button background in all three themes and checks that every fully drawn icon pixel has the text colour.
These are design targets; no conformance claim is made. CTest `docs.artwork` fails on any image, icon, cursor, font or Qt resource
file under `src/` and `include/`, and on any icon file that is not named in the tokens or not titled as a MidiGenesis
original.

**Track colours.** A track's colour, pattern and number follow its stable id (MG-410 rule), never its position.
`test_theme_tokens` reorders, adds and removes tracks 200 times (1,536 comparisons) and compares the roll's colour of
every track with the rule, in the light and dark themes.

Tests: `core.shell_icons`, `core.shell_theme`, `docs.artwork`, `test_theme_tokens` and `test_theme_tokens_200` (scale 2).
Logs: `.autonomy/evidence/MG-403/`. Limits: Windows high-contrast themes map to the studio's own high-contrast theme;
using the system's own high-contrast colours, and Narrator or real-monitor checks, are pending with the owner.

### 9.2 Cues that do not depend on colour (MG-532)

Every state shown for locks, proposals and layers has an outline, a fill pattern or a short text badge as well as a
colour. `mg::tl::cueCatalog` lists the cues using the same functions the views draw with (the roll's `roll::cuesFor`,
the timeline's lane badges, clip and marker outlines), so the list cannot drift from what is painted.

| Surface | Category | State | Outline | Pattern | Text |
|---|---|---|---|---|---|
| Piano-roll note | lock | unlocked | none | track pattern | track number |
| Piano-roll note | lock | locked | dashed | track pattern | `L` + number |
| Piano-roll note | lock | locked and selected | thick | track pattern | `L` + number |
| Piano-roll note | proposal | not proposed | none | track pattern | number |
| Piano-roll note | proposal | proposed addition | dashed | track pattern | `+` + number |
| Piano-roll note | proposal | proposed removal | dashed | cross-hatch | `x` + number |
| Piano-roll layer | layer | active track | none | track pattern | number |
| Piano-roll layer | layer | context (ghost) track | thin | track pattern | number in parentheses |
| Piano-roll layer | layer | selected note | thick | track pattern | number |
| Piano-roll layer | layer | locked context note | dashed | track pattern | `L` + number in parentheses |
| Timeline lane header | lock | unlocked / locked | none | solid | name / name + `L` |
| Timeline lane header | layer | audible / muted / solo | none | solid | name / + `M` / + `S` |
| Timeline clip | lock | unlocked / locked | none / dashed | track pattern | none |
| Timeline section marker | lock | unlocked / locked | thin / dashed | solid | section label |
| Timeline lane selection | layer | unselected / selected / active | none / thin / thick | solid | none |
| AI overlay status | proposal | queued, running, waiting review, staged, approved, rejected, interrupted, uncertain, candidate, stale | none | solid | the stored status word |

The audit found one gap: the clips of a locked track looked exactly like unlocked ones. Locked clips (lane locked, or
holding locked notes) are now drawn with a dashed outline, and the lane header keeps its `L` badge.

`core.noncolor_cues` fails when two states of one surface differ only by colour. `test_noncolor_cues` paints one tile per
state, all tiles of a surface in the same track colour, and checks that every pair still differs after simulated
protan, deutan and tritan vision (Machado et al. 2009, severity 1.0) and in greyscale (CIE L*), in the light, dark and
high-contrast themes. A pixel counts as different at ΔE >= 10 (greyscale: |ΔL*| >= 10). The threshold, 0.5% of a tile's
pixels (about 10 pixels), is a design choice: the first run used 1%, and a one-letter badge covers 0.99% of a tile. The
lowest pair per view is in `.autonomy/evidence/MG-532/test_noncolor_cues.txt`.

Limits: this is simulation, not observation of people with colour-vision deficiencies (review pending with the owner).
The piano-roll cues were audited, not changed. No bitmap icons are used; badges and patterns serve as icons.

### 9.3 What the studio remembers about a song's view (MG-404)

Studio 2.0 opens a song the way it was left:

| Kept | Notes |
|---|---|
| Workspace and level | Overrides the per-user last workspace (MG-393) for this song |
| Piano-roll time zoom, row height and scroll | Scroll stays within the roll's bounds in a window of another size |
| Hidden tracks and the active track | Tracks that no longer exist are dropped; a view never hides every track |
| Context inspector open or closed | |

- **Song workspace**: the view is kept in the workspace's view preferences, one entry per branch (`branch:<id>`, key
  `shell.view`). Saving it writes that entry only: no version, no history entry, no change to the save state. A window
  that opened the song read-only, because another window holds it, restores the view but never writes it.
- **.mgproj file**: the view is kept in the per-user settings under a key made from a hash of the file's path; the path
  itself is not stored. Each file keeps its own view, and an untitled song keeps none.

The view is saved about one second after the last change and when the window closes. A saved view that cannot be read
(damaged, too large or from a newer version) is ignored with a status message, and the current view stays.

Tests: `core.shell_view_session` (200 views written and read back, 13 damaged texts refused, per-branch preferences, 50
saves without a revision, event or head change, read-only refusal) and `test_session_view_restore` (reopening from disk,
unchanged head sequence and history length, file projects, damaged view, read-only second window, missing tracks).
Logs: `.autonomy/evidence/MG-404/`.

### 9.4 Extra windows (MG-405)

View > Undocked views opens another view of the open song in its own window, for example on a second monitor:

- **Editor window**: a layered piano roll with its keyboard. It edits the same song as the main window, with the same
  lock and stale-revision checks, and every gesture is one undo step. It shares the selection and the transport, and
  starts with the main roll's track layers and the current theme. Zoom and scroll are its own.
- **Analysis window**: a summary of the current revision (tracks, notes, bars) that follows every change.

At most two windows of each kind can be open; a third is refused with a status message. They close with the main window
and come back at their last place. A place on a monitor that is no longer connected is moved to the monitor it
overlapped most, or else to the primary one, keeping its size where it fits.

Closing an extra window closes that view only. Playback, running AI work, pending saves, the song, its revision and its
undo history stay as they were, and edits made in the window are already part of the song.

Keyboard: Alt+V, U, E opens an editor window and Alt+V, U, A an analysis window; the command palette opens them too.
Alt+Tab moves between windows and Alt+F4 closes one.

Tests: `core.shell_aux_windows` (window limits, a 10-row placement table) and `test_aux_windows` (one undo step seen by
the main window and a second editor window; analysis follows 5 revisions; 10 open, edit and close cycles during logical
playback keep the transport, a running job, the save state, revision, notes and undo; views are detached on close; limit
message; placement restored; windows close with the main window; a read-only workspace refuses edits).
Logs: `.autonomy/evidence/MG-405/`. Placement on real multiple monitors is pending with the owner.

### 9.5 Command palette (MG-598)

Ctrl+K (Tools > Command palette) in both shells finds every command, panel and setting by name, music word, description
word or category. It is built when it opens, from two sources only:

- the live window commands (the MG-527 keyboard action map plus menu commands outside it), with their current
  availability and keyboard path;
- the catalogue [ia-catalogue.json](../../../../../../resources/ux/ia-catalogue.json), embedded at build time, for the description (the item's help text,
  word for word), the category, and the panels and settings.

Nothing else holds a list of commands, panels, settings or descriptions. CTest `test_palette_catalogue` fails when the
two sources disagree.

| Kind | Category prefix | Comes from | Runs |
|---|---|---|---|
| Command | its menu ("Edit: Undo") | a live command whose catalogue owner is not a panel and not homed in Settings | the same command as the menu item |
| Open panel | "Open panel: Approvals" | each catalogued dock, dock tab and panel of the shell; includes the View > Panels or View > Roles command that shows it | the panel route |
| Settings | "Settings: Dark theme" | commands, panels and dialogs the catalogue homes in a Settings section (short confirmations and file pickers excluded) | the settings route |

Each row shows the category and name, the description, the keyboard path and, when the entry cannot run now,
"Unavailable: <reason>". Screen readers hear the same text. An unavailable entry never runs; Enter repeats the reason. A
live command with no catalogue item is still listed, without a description; `governance.ia_catalogue` owns catalogue
coverage. Nothing is stored: no recent commands and no ranking by use.

Other code can set where entries lead:

```cpp
CommandPalette* p = window->commandPalette();
p->setPanelRoute([](const QString& catalogueId) { /* e.g. open it in the Panels tab */ return true; });
p->setSettingsRoute([](const QString& section, const QString& catalogueId) { /* open that Settings section */ return true; });
p->resetRoutes();  // back to the defaults
```

Defaults are in `src/gui/palette_routes.h`. A panel opens through the command it covers, its dock, its tab inside its
dock (page property `mgTab` or `roleView`), a covered dock or a placed widget of its class; otherwise it is listed as
"This panel is not placed in this window yet." A setting runs its command, opens its panel, runs the command with the
same keyboard path as its dialog, or opens the section's place (AI: AI setup panel; Audio and MIDI: Sound panel;
Keyboard: keyboard shortcuts; Advanced: storage and cleanup). When MG-598 was written, region locks, arrangement
templates, timeline comparison and the AI work overlay were not placed and so were listed as unavailable.

### 9.6 Panel help and empty states (MG-599)

Every panel of both shells starts with one line, "<panel name>: <what it is for and when you need it>", taken word for
word from the `help` text in [ia-catalogue.json](../../../../../../resources/ux/ia-catalogue.json), with a help button beside it. Tabbed panels (AI
composer, Compare candidates, AI providers, Roles) add a second line for the current tab. A panel with nothing to show
says why and offers at most one primary action, which runs an existing command. No help text is written in code. CTest
`test_panel_help` fails when a panel has no help, when its text differs from the catalogue file, or when a catalogued
panel has no empty-state rule.

Other features use this component:

```cpp
#include "panel_help.h"
auto* help = new mg::gui::PanelHelpHeader(QStringLiteral("tab:dockComposer/approvals"), parent);
help->helpText();   // catalogue help, word for word; help->known() is false for an unknown id (no text shown)
help->setTabId(QStringLiteral("tab:dockComposer/brief"));   // optional current-tab line ("" clears it)
connect(help, &mg::gui::PanelHelpHeader::helpRequested, this, [](const QString& catalogueId) { /* open its reference entry */ });
```

Child object names: `panelHelpText`, `panelHelpTabText`, `panelHelpButton`, `panelHelpEmpty`, `panelHelpEmptyReason`,
`panelHelpPrimary`. The help button can be reached by keyboard and is named "Help: <panel>". As built by MG-599, before
the MG-605 panel reference, it showed the help as a What's-this popup and emitted `helpRequested` with the catalogue id
(the current tab's id when a tab is shown).

Docks hold a `PanelScrollArea`, still a `QScrollArea` whose `widget()` is the panel, so object names, saved layouts and the
MG-402/MG-534 structure are unchanged. The header sits above the scrolled panel and stays visible while it scrolls.
`installPanelHelp(MainWindow&)` adds a header to every dock whose catalogue owner is known (the `dock:<name>` item, or the
item that covers it, for example AI setup for the classic Models dock). Placeholder docks left by MG-399 are skipped.
`panelHelpHeader(QDockWidget*)` returns a dock's header.

| Condition | Panels (catalogue ids in `emptyRules()`) | Reason shown | Primary action |
|---|---|---|---|
| No song workspace open | AI activity, Compare tabs, Roles views (except the catalogue), workspace-hosted AI composer tabs (approvals, plan editor, run controls, ...), prompt history, offline fallback, cost and tokens | No song workspace is open, so there is nothing to show yet. | New song... (else Open...) |
| The song has no notes | Tracks, Chords, Quality, Variations, Evaluation, Track mixer, lanes, Context inspector, Section inspector, Track manager, Region locks | The song has no notes yet. | Compose... |
| No stored songs | Library | No songs are stored on this computer yet. | New song... |
| Never empty (reason recorded) | Generators, Sound, Instrument browser, MGL plan, AI setup and Provider studio, Brief, Templates, Plan card, Composer session and workbench, Compose with AI steps, Jobs and Notifications (an empty list is normal), Role catalogue, Arrangement templates, the AI composer container | - | - |

The action button follows its command: when the command is disabled the button is too, and its tooltip and spoken
description give the reason. Empty states update when the song changes, when a song workspace opens and when the tab
changes. Nothing is stored and nothing is contacted.

Limits: Roles views other than the catalogue exist only while a song session is open. Their help is found the same way (by
the `roleView` page property), but `test_panel_help` checks only the tabs of a fresh window (29 tabs in Studio 2.0). When
MG-599 was written, region locks, arrangement templates, timeline comparison and the AI work overlay were not in a dock
yet: their rules exist, and the feature that places them must give them a `PanelHelpHeader`.
