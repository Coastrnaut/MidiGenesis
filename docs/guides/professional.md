# Professional guide

The piano roll, the arrangement timeline, versions and branches, alternatives, export, recovery and shortcuts for
people who edit in depth. Start with the [quickstart](quickstart.md) if you have not made a song yet; AI composer
sessions with providers are in the [AI composer guide](ai-composer.md).

**Help > Keyboard reference** (<kbd>F1</kbd>) lists every key; this guide gives the keys you need per task.

## Set up the studio for detailed work

### Professional level and workspaces

Switch on **View > Professional level** (<kbd>Ctrl+Shift+L</kbd>), or tick Professional in the header. It adds the
arrangement timeline above the roll and the velocity and expression lanes below it; the song is not changed. Move
between the page tabs Create (<kbd>Ctrl+1</kbd>), Edit (<kbd>Ctrl+2</kbd>), Arrange (<kbd>Ctrl+3</kbd>) and Review
(<kbd>Ctrl+4</kbd>; <kbd>Ctrl+5</kbd> opens its History section); the menu mirror is **View > Workspaces > Create**,
**View > Workspaces > Edit**, **View > Workspaces > Arrange**, **View > Workspaces > Review** and
**View > Workspaces > Review > History**. Switching keeps the song, the selection and the transport as they are. Each
page shows the panels used there: at the professional level Edit adds region locks and Arrange the arrangement
templates and the AI work overlay. **View > Save layout** keeps the panel arrangement of the current page and level,
**View > Reset layout** restores its default.

Every panel is also in the Panels tab beside Studio (<kbd>Ctrl+Tab</kbd>, or **View > Studio or Panels tab**), grouped
by task with what it is for and when you need it. Opening a panel there moves it there; opening it from its page (or
"Show here" in its dock) moves it back. Switching tabs never changes the song, the selection or playback.

### Panel areas and extra windows

Fold the left, right or bottom panels with **View > Panel areas > Fold left panels** (<kbd>Ctrl+F7</kbd>),
**View > Panel areas > Fold right panels** (<kbd>Ctrl+F8</kbd>) and **View > Panel areas > Fold bottom panels**
(<kbd>Ctrl+F9</kbd>), or all three with **View > Panel areas > Focus on editor** (<kbd>Ctrl+F11</kbd>); the same
command brings back exactly the panels that were open. <kbd>F6</kbd> and <kbd>Shift+F6</kbd> move between panels.
**View > Undocked views > Editor window** and **View > Undocked views > Analysis window** open a second view of the same
song (at most two of each); closing one stops nothing else.

### Transport

**Transport > Play/Pause** (<kbd>Space</kbd>), **Transport > Stop** (<kbd>.</kbd>), **Transport > Return to start**
(<kbd>Ctrl+Home</kbd>), **Transport > Previous bar** (<kbd>[</kbd>), **Transport > Next bar** (<kbd>]</kbd>) and
**Transport > Announce position** (<kbd>Ctrl+Shift+Space</kbd>). The header shows the position as bar.beat.tick and
the tempo, key and meter at the playhead; **Transport > Loop** (<kbd>Ctrl+L</kbd>) loops. When a button has focus,
<kbd>Space</kbd> presses the button instead.

## Piano roll

The Edit page shows the layered piano roll with a piano keyboard strip on its left. It draws the notes of every
visible track in its palette colour; the active track is in front and is the only one you edit. Colour is never the
only cue: selected notes have a thick outline, locked notes a dashed outline and an L badge, context notes a thin
outline. Each gesture is one edit through the same lock checks as every other change, so it is one undo step.

### Choose the active track

Activate a track in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
<kbd>Alt+Up</kbd> in the roll to move to the next or previous visible, editable track. Other tracks are ghost context:
visible, never editable or selectable. Hiding a layer is not muting it. Track colours are set in the Track manager
panel and are a view preference, not part of the song.

### Select notes

Drag a lasso (Shift adds, Ctrl toggles), Shift+click to add a note, Ctrl+click to toggle. With the keyboard,
<kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd> move the note cursor (and select it), <kbd>Ctrl+Up</kbd> and
<kbd>Ctrl+Down</kbd> move within a chord, <kbd>Ctrl+Space</kbd> toggles, <kbd>Ctrl+Shift+Home</kbd> and
<kbd>Ctrl+Shift+End</kbd> extend, <kbd>Ctrl+A</kbd> selects all and <kbd>Esc</kbd> clears. Where several notes
overlap, the roll asks which one you mean: Up and Down choose, Enter selects, Escape cancels.

### Create, move and resize

<kbd>B</kbd> toggles the draw tool: click to add a note to the active track, drag to set its length.
<kbd>Ctrl+Enter</kbd> adds a note after the note cursor. Drag a note to move it, or either edge to resize it;
<kbd>Esc</kbd> during a drag puts everything back. With the keyboard: <kbd>Up</kbd> and <kbd>Down</kbd> move the
pitch (with <kbd>Shift</kbd> an octave), <kbd>Right</kbd> and <kbd>Left</kbd> move in time by one grid step,
<kbd>Alt+Shift+Right</kbd> or Left moves the end edge, <kbd>Alt+Ctrl+Right</kbd> or Left the start edge,
<kbd>Delete</kbd> removes. Locked notes and inactive tracks are never changed.

<kbd>Ctrl+C</kbd> copies, <kbd>Ctrl+V</kbd> pastes into the same tracks, <kbd>Ctrl+Shift+V</kbd> pastes into the
active track and <kbd>Ctrl+D</kbd> duplicates after the selection.

### Grid, zoom and guides

The status line shows the grid and snap; holding Alt while dragging bypasses snapping for that gesture. Zoom time with
<kbd>Ctrl+=</kbd> and <kbd>Ctrl+-</kbd>, rows with <kbd>Ctrl+Shift+=</kbd> and <kbd>Ctrl+Shift+-</kbd>; scroll an
octave with <kbd>Page Up</kbd> and <kbd>Page Down</kbd>, a view width with <kbd>Ctrl+Page Up</kbd> or Down;
<kbd>Z</kbd> fits the selection (or the song) and <kbd>X</kbd> fits the song. Shift+wheel scrolls in time, Ctrl+wheel
zooms time at the pointer. Scale and chord guides and the drum-lane view of percussion tracks (General MIDI drum
names) are switched in the roll itself with K, J and Ctrl+Shift+D; they only change the display.

### Piano keyboard strip

Click a key to hear it. With focus on the strip, Up and Down move a semitone, Page Up and Page Down an octave, and
holding Space plays the key; the song is not changed. Middle C can be labelled C3, C4 (the default) or C5.

### Velocity and expression lanes

At Professional level the velocity lane is below the roll: drag a bar, or use Up and Down (Shift for steps of ten);
Shift-drag or R draws a ramp. In the roll, <kbd>+</kbd> and <kbd>-</kbd> change the velocity of the selected notes in
steps of 8. The expression lane draws controller curves (drag to draw, Alt-drag to erase), switches lanes with [ and ]
while it has focus, and sets articulations with keys 1 to 6. Each gesture is one edit; Escape cancels it.

### Proposals over the roll

When you compare a proposal, the roll overlays it on your notes: added notes are marked +, removed notes x, notes
that cannot be applied because they are locked L. The overlay never edits; if the song changes meanwhile, the roll
asks you to compare again.

## Arrangement

### Navigate the timeline

The Arrange page shows the arrangement timeline (at Professional level it is also above the roll). It shares the
selection and the playhead with the roll and never edits by itself. With the timeline focused: Left and Right move
between section markers and Enter or Space selects a section's bars on every track; Up and Down move between track
lanes; <kbd>Ctrl+Left</kbd> and <kbd>Ctrl+Right</kbd> move the bar cursor and <kbd>Shift+Left</kbd> and
<kbd>Shift+Right</kbd> extend the range; <kbd>Esc</kbd> clears it; <kbd>+</kbd> and <kbd>-</kbd> zoom; F fits the song
and Shift+F the range or section; <kbd>Ctrl+L</kbd> reads the whole arrangement as text.

### Sections, tracks and lanes

The Arrange page holds these panels (all also in the Panels tab, group "Arrange and sound"):

- **Section inspector**: choose a section, an operation, the bars and a destination. Preview shows the exact result;
  Commit applies exactly that preview as one undo step. A change that touches locked material is refused.
- **Track manager**: add, rename, remove (after a confirmation), reorder, and set a track's instrument, group and
  colour.
- **Harmony lane** edits chords and the key with Preview before Commit; **Motif lane** shows where each motif
  appears; **Energy curve** sets a target energy per section.
- **Sound (instrument preview)**: pick a track and a General MIDI program and press Preview instrument to hear a short
  phrase or the track's first four bars, with the same sound as a full render; Apply program to track writes it as one
  undo step. The built-in oscillator synth is the default; you can point the studio at a FluidSynth library and a
  SoundFont you installed yourself ([more detail](../lab/reference/guides/daw-compatibility.md#instrument-preview-and-the-optional-fluidsynth-backend-mg-294)). MidiGenesis never
  downloads either.

The **Generators** panel (Panels tab, group "Create and AI composer") browses the strategy catalog: search, pick a
strategy, set its parameters and seed, Preview (<kbd>Alt+P</kbd>), keep two previews as A and B to compare their
metrics, then Apply (<kbd>Alt+A</kbd>) writes the preview to a track as one undoable step that honours locks. Previews
never change the song. The command line equivalents are `midigenesis strategies` and `midigenesis preview`.

## Versions and branches

In a song workspace every change is a version, and nothing is ever deleted from the history.

- **Edit > Undo** (<kbd>Ctrl+Z</kbd>) and **Edit > Redo** (<kbd>Ctrl+Y</kbd>) move through versions and keep working
  after you close and reopen the song.
- **Edit > Switch branch...** (<kbd>Ctrl+Alt+B</kbd>) makes another branch active, with its own versions, undo and
  pending work.
- **Edit > Merge from branch...** picks the branch and what to merge (for example only the active track, or a bar
  range). Where both branches changed the same thing, you choose Keep current, Take incoming, Take base or a manual
  value. The result is one version with both branches as parents; locks are respected. Two answers that are fine alone
  but would change locked music together are refused; then nothing is changed, and you choose again. Tracks and notes
  that were added in both branches are all kept; a new track that shares its MIDI channel with one moves to a free channel.
- **Edit > Restore version...** shows what would change, then adds the chosen version again as a new version; undo
  returns to the state before the restore.
- **Edit > Search history...** (<kbd>Ctrl+Alt+H</kbd>) filters versions by author, assistant role, provider, model,
  branch, instrument, section, decision and time. Searching never changes anything.
- **Tools > Storage and cleanup...** sets a storage budget, previews which stored candidates would be removed and
  removes exactly those. Versions are not removed.

Manual edits are saved on their own, half a second after the last edit. If a save fails (disk full, permission), the
song is not marked saved, paid work pauses, and **Edit > Retry save** tries again.

### Backups and restore

**File > Back Up Now**, **File > Create Named Backup...** and scheduled backups (by default every 24 hours, keep 7)
each write a verified copy under the song's `backups/` folder; **File > Backup Status...** shows the last success, any
failure and when the next backup is due. Manual and named backups are never removed.
**File > Export Portable Archive...** writes one `.mgarchive` file to move a song; keep the song folder itself on a local drive, not a network
share or cloud-sync folder.

To get a whole earlier state back as a separate copy, use **File > Restore Backup as New Workspace...** or
**File > Import Portable Archive as New Workspace...**. Both verify the backup first and always create a new song
folder; they never overwrite an existing song. More detail, including the command-line checks, is in the
[workspace format guide](../lab/reference/guides/workspace-format.md).

## Recovery

When the last session of a song did not close normally, the studio checks it before anything is written and asks
**Recover song** with three choices:

- **Recover** (the default) keeps every stored version and draft. Requests that may have been sent are marked
  uncertain and tasks that were running are marked interrupted; nothing is resent, no task is resumed and nothing is
  deleted.
- **Open read-only** shows the song without changing it.
- **Export...** saves a copy of the song as a `.mgproj` file.

Classic `.mgproj` projects use a recovery journal instead: on start the studio asks *A recovery journal was found.
Restore the last autosaved state?* **Yes** restores the newest valid snapshot; **No** discards the journal. More in
[troubleshooting](troubleshooting.md).

## Alternatives

Keep an alternative as its own branch with **Edit > Promote candidate...** (named alternative), switch between
alternatives with **Edit > Switch branch...** and bring parts over with **Edit > Merge from branch...**. Promoting
keeps the candidate itself unchanged.

The Review page (<kbd>Ctrl+4</kbd>) gathers the comparison tools. **View > Compare candidates** opens its Compare
section: candidate browser, note differences, a side-by-side roll, A/B listening and loop audition, metric
comparison, notes, preferences and ranking. The History section compares two versions on a timeline. The
**Evaluation** panel (Review page, Analysis section) draws a self-similarity heatmap, tension and energy curves, a
per-track breakdown and candidate differences, and exports them as JSON or CSV. These are measured proxies of the
score, not judgements of how it sounds.

## Export

**File > Guided export...** writes the full song MIDI, one MIDI file per track, stem metadata and audio previews; it
lists every file first and never changes the song. Tick **No program changes** when the sounds are chosen in the DAW, and **One folder of clips per section** for one MIDI file per
track and section (greyed out when the song has no sections).

**File > Export production MIDI...** writes a folder ready to drag into a DAW: the song as `<name>.mid`, one file per
track under `stems/`, `stems.json` with the stem metadata, and `daw_import_checklist.md`, a DAW import checklist with
the expected values for that export. An existing folder is never overwritten, and articulation maps and controller
lanes are applied only to the exported copy. The command line equivalent is `midigenesis midi-export`
([more detail](../lab/reference/guides/daw-compatibility.md#production-midi-export-mg-295)); the full manual procedure for checking an
import in a DAW is the [DAW import checklist](../lab/reference/guides/daw-compatibility.md#daw-import-checklist-mg-295).

For visuals, `midigenesis av` writes an audiovisual package with a frame-accurate visual feed for an external
visualizer such as projectM ([visual bridge](../lab/reference/guides/visual-bridge.md)).

## Shortcuts

**Help > Keyboard reference** (<kbd>F1</kbd>) lists every command with its current key and menu path, plus the piano
roll and focus keys, and filters as you type. **Tools > Keyboard shortcuts...** assigns, clears or resets keys; a key
that another command uses is refused with that command's name, and reserved keys (Tab, Esc, F6, F10, Alt+F4 and the
menu access keys) cannot be taken. Your keys are stored per user, never in a song. Every command has an access-key
path through the menus, so clearing a key never makes a command unreachable.

**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds commands by name, music term (loop, bounce, regen) or menu
path; Enter runs the selected command exactly as its menu does. Commands that are not available now are listed with
the reason and never run.
