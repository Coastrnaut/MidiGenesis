# Professional guide

The piano roll, the arrangement timeline, versions and branches, alternatives, export, recovery and shortcuts for
people who edit in depth. Start with the [quickstart](quickstart.md) if you have not made a song yet; AI composer
sessions with providers are in the [AI composer guide](ai-composer.md).

**Help > Keyboard reference** (<kbd>F1</kbd>) lists every key; this guide gives the keys you need per task.

These workflows have automated tests only. No person has been observed using them, and screen-reader and usability
checks by a person are still open (MG-540).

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

The note cursor also stops on locked notes, so you can read every note of a passage. There the status line ends with
"(locked, read only)" and nothing is selected, so no key changes the note. On a track that is locked as a whole the cursor
does not walk.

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
  SoundFont you installed yourself ([more detail](#instrument-preview-and-the-optional-fluidsynth-backend-mg-294)). MidiGenesis never
  downloads either.

The **Generators** panel (Panels tab, group "Create and AI composer") browses the strategy catalog: search, pick a
strategy, set its parameters and seed, Preview (<kbd>Alt+P</kbd>), keep two previews as A and B to compare their
metrics, then Apply (<kbd>Alt+A</kbd>) writes the preview to a track as one undoable step that honours locks. Previews
never change the song. The command line equivalents are `midigenesis strategies` and `midigenesis preview`.

## Versions and branches

In a song workspace every change is a version. Only **Tools > Storage and cleanup...** removes anything from the history, and only the assistant candidates you choose there.

- **Edit > Undo** (<kbd>Ctrl+Z</kbd>) and **Edit > Redo** (<kbd>Ctrl+Y</kbd>) move through versions and keep working
  after you close and reopen the song.
- **Edit > Switch branch...** (<kbd>Ctrl+Alt+B</kbd>) makes another branch active, with its own versions, undo and
  pending work. A song opens on the branch that this window last showed, and the status line names the branch when it isn't
  main. The same command goes back to main. Each branch also keeps its own unfinished text in the MGL editor: after a change
  the editor shows the text of the branch you are on, or nothing. When a song that you open has such a text, what you typed
  before is not mixed in: a line below the editor offers it, and **Use that text here** puts it in.
- **Edit > Merge from branch...** picks the branch and what to merge (for example only the active track, or a bar
  range). Where both branches changed the same thing, you choose Keep current, Take incoming, Take base or a manual
  value. The result is one version with both branches as parents, or with only the current one when something stays behind;
  locks are respected. Two answers that are fine alone
  but would change locked music together are refused; then nothing is changed, and you choose again. Tracks and notes
  that were added in both branches are all kept; a new track that shares its MIDI channel with one moves to a free channel.
- **Edit > Restore version...** (<kbd>Ctrl+Alt+R</kbd>) shows what would change, then adds the chosen version again as a new version; undo
  returns to the state before the restore.
- **Applying a plan** (Apply in the MGL editor, Load MGL plan, `midigenesis_ws studio plan apply`, or a plan that you accept from the
  AI) adds a version with the plan's music. What the song says about rights stays in it: the licence declarations of its
  references, and the copyright line and the AI mark of a file that you imported.
- **Edit > Search history...** (<kbd>Ctrl+Alt+H</kbd>) filters versions by author, assistant role, provider, model,
  branch, instrument, section, decision and time. Searching never changes anything.
- **Tools > Storage and cleanup...** sets a storage budget, previews which stored candidates would be removed and
  removes exactly those. It removes each chosen candidate's version, its draft branch and the stored content only that candidate used. Your own versions are never removed. Neither is a candidate that something still uses: a named version, a checkpoint, the newest version, a decision, or a version that other work, another branch or another version with the same content builds on.

Manual edits are saved on their own, half a second after the last edit. An edit you make while a save is running stays and
is saved next. If another version was stored meanwhile, it stays in the window unsaved, and the save status says why. If a save fails (disk full, permission), the song is not marked saved, paid work pauses, and
**Edit > Retry save** tries again. Your edits stay in the window meanwhile.

Rest the pointer on the save status at the bottom of the window to see when this window last saved the branch you see. After a failed save
it's still the time of the last good one, and a version that another program stored doesn't change it. A screen reader reads the same words.

A save can also be refused, for example because another window, an AI session or a command has stored a version of the song under
your edit. The other version is never overwritten. What happens to your edit depends on what started the save:

- **Something you clicked** (Save, Retry save, Apply, Approve, Redo, opening another song and so on): nothing else is done, your
  edits stay in the window, and the message names them and the reason. **Edit > Save Recovery Copy...** keeps them in
  a file. **Edit > Undo** takes them all out and shows the stored song. They are tried again with every later save, and
  they are refused for as long as the reason lasts.
- **Edit > Undo** as the first click after several quick edits: when another version was stored, only your last edit is taken back.
  The others stay in the window, and the next Undo takes them out.
- **The automatic save**, when no earlier edit was kept and you made no edit while it ran: the edit it saved is taken back and
  a message names it, so you can make it again. If you made another edit meanwhile, both stay in the window.

If edits are still unsaved when you close the window, the studio asks first: try again, save a recovery copy, close anyway or
stay. It cannot ask when Windows logs off or shuts down: the edits are tried once more, and those that are refused again are kept
in a file. About a quarter of a second after a save was refused or failed, the unsaved edits are in that file too, so a crash does
not cost them. The studio offers them when you open the song again (see [Recovery](#recovery)). Only an edit from the last moment
before a crash can be lost.

### Backups and restore

**File > Back Up Now**, **File > Create Named Backup...** and scheduled backups (by default every 24 hours, keep 7)
each write a verified copy under the song's `backups/` folder; **File > Backup Status...** shows the last success, any
failure and when the next backup is due. Manual and named backups are never removed.
Name the folder for new songs in **Settings > Advanced > Folder for new songs**. When it is in a synced folder such as OneDrive, the page suggests
one that isn't. Songs made before stay where they are.
**File > Export Portable Archive...** writes one `.mgarchive` file to move a song; keep the song folder itself on a local drive, not a network
share or cloud-sync folder. The title of its save dialog says how large the file will be and what takes the most room.

To see whether an archive is the whole song on this computer, run `midigenesis_ws check-archive FILE.mgarchive`. It reads every take's
MIDI file and note list, compares them with the kept music, restores a temporary copy, compares every version and makes the
planned ones again. It lists what the plain files leave out (chord names and motifs, for example), and changes nothing. A pass
holds for the computer it ran on; to know about another computer, run it there.

To get a whole earlier state back as a separate copy, use **File > Restore Backup as New Workspace...** or
**File > Import Portable Archive as New Workspace...**. Both verify the backup first and always create a new song
folder; they never overwrite an existing song. More detail, including the command-line checks, is in the
[workspace format guide](../architecture/README.md#reference-song-workspace-format).

## Recovery

When the last session of a song did not close normally, the studio checks it before anything is written and asks
**Recover song** with three choices:

- **Recover** (the default) keeps every stored version and draft. Requests that may have been sent are marked
  uncertain and tasks that were running are marked interrupted; nothing is resent, no task is resumed and nothing is
  deleted.
- **Open read-only** shows the song without changing it.
- **Export...** saves a copy of the song as a `.mgproj` file and then shows the song without changing it. An existing file
  is never overwritten; when nothing could be written, the window says why.

The question comes whichever way you open the song, at the start or from the recent songs, and for the branch you were on when
the studio stopped.

**Edits that were not saved.** When an earlier session ended with edits that the song refused or that could not be stored, the
studio offers them each time you open the song, until you decide. The question names the edits, the time and the reason:

- **Put them back** (the default) stores them as a new version, and Undo takes them out again. If the song has other versions
  since then, the edits go to a new branch named *Unsaved edits* with the date and time, and the song as it is now does not change.
  **Edit > Switch branch...** shows them.
- **Save as a file...** writes the music with these edits as a `.mgproj` file into a folder you choose, and asks again.
- **Keep for later** (also Escape) changes nothing.
- **Discard...** deletes them after you confirm.

The edits are in the folder `kept-edits` of the song. If that folder cannot be written, they are in `kept-edits` in the
studio's application data folder. They are not part of a backup or an archive. A song that is opened read-only is not asked about.

Recovery is tested by stopping the process abruptly (killing it), not with a real power cut.

If the song file is damaged, the song opens read-only and nothing is stored into it. The message names the damage and the
ways on: look at it here, restore a backup as a new workspace, or save a recovery copy. A damaged song that an older
version wrote is not opened and not changed; restore a backup as a new workspace. If the newest version is damaged,
the newest readable one is shown and named.

Without a good backup, **File > Salvage Damaged Song...** makes a new song folder from the versions that can still be read. The studio offers the
same when a restore is refused because the backup is damaged. Afterwards it lists every lost version with its number,
branch, time and reason, the branches that start elsewhere and what isn't carried over. The damaged song isn't changed.
Open the new song and choose **File > Salvage Report...** to read the list again.

Classic `.mgproj` projects use a recovery journal instead: on start the studio asks *A recovery journal was found.
Restore the last autosaved state?* **Yes** restores the newest valid snapshot; **No** keeps the journal and the studio asks
again at the next start; **Discard** deletes it after you confirm. More in [troubleshooting](troubleshooting.md).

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
([more detail](#production-midi-export-mg-295)); the full manual procedure for checking an
import in a DAW is the [DAW import checklist](#daw-import-checklist-mg-295).

A muted part is still written into the files, so it plays in the DAW. After **File > Export bundle...**,
**File > Export production MIDI...** or **File > Export MIDI file...**, the status bar message names each muted part, for example "track 2 'Pad' is muted in the song
but is in the MIDI files with its 1 note, so it plays there"; the candidate panel's export names them in its result
text. Tick "Leave out muted tracks" in the export assistant to leave them out (MG-4292).

For visuals, `midigenesis av` writes an audiovisual package with a frame-accurate visual feed for an external
visualizer such as projectM ([visual bridge](#reference-visual-bridge-and-audiovisual-export-mg-130-mg-131-mg-296)).

## Shortcuts

**Help > Keyboard reference** (<kbd>F1</kbd>) lists every command with its current key and menu path, plus the piano
roll and focus keys, and filters as you type. **Tools > Keyboard shortcuts...** assigns, clears or resets keys; a key
that another command uses is refused with that command's name, and reserved keys (Tab, Esc, F6, F10, Alt+F4 and the
menu access keys) cannot be taken. Your keys are stored per user, never in a song. Every command has an access-key
path through the menus, so clearing a key never makes a command unreachable.

**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds commands by name, music term (loop, bounce, regen) or menu
path; Enter runs the selected command exactly as its menu does. Commands that are not available now are listed with
the reason and never run.

## Reference: DAW compatibility (MG-104)

### Automated (verified on every build)
`oracle.export_bundle` (the C++ oracle `mg_oracle_bundle`, tests/oracles/fileformat, MG-861) parses each exported
bundle with an SMF parser written independently of the product reader (standard library only, no product code) and checks: type 1, PPQ, initial tempo, identical end-of-track tick on all
tracks (synchronization), balanced note on/off per track (no stuck notes), note count vs manifest,
per-track files with the same opening tempo as the song (later tempo changes in them are not compared), WAV format/duration, and every manifest SHA-256.

### Observed DAW imports
| DAW | Installed on reference host | Import observed | Result |
|---|---|---|---|
| FL Studio | no | no | pending |
| Ableton Live | yes: 12.4.16 Standard, licensed by the owner (automated check approved 2026-12-02) | no: attempted 2026-12-02, not completed (screen capture blank, control surface never selected) | pending |
| Logic Pro | not available on Windows | no | pending (macOS only) |
| Cubase | no | no | pending |
| REAPER | yes: 7.86/x64 portable, evaluation licence (owner approved 2026-12-01) | yes, 2026-12-01, automated ReaScript import (41 files, twice) | observed: with SMF export version 2, tracks and names, notes (counts, ranges, starts, ends), programs, controller lanes, tempo/meter and markers all agree with the independent reader |

### Support table (generated, MG-1091)
Generated by `mg_repo_check daw-support --generate --summaries tests/daw/evidence` from the tracked run summaries; CTest
`daw.support` fails when this table differs from the summaries, or when a line outside it makes a host claim that
the table does not back. A row is passed only with no findings and, for a scripted run at the current SMF export version,
an edit roundtrip that agrees.

<!-- mg:daw-table begin -->
| Host | SMF export version | State | Method | Host version | Date |
|---|---|---|---|---|---|
| REAPER | 2 | passed | scripted | 7.86 | 2026-12-01 |
| REAPER | 3 | not run | - | - | - |
| Ableton Live | 3 | not run | - | - | - |
| FL Studio | 3 | not run | - | - | - |
| Cubase | 3 | not run | - | - | - |
| Logic Pro | 3 | not run | - | - | - |
<!-- mg:daw-table end -->

No result is claimed for a DAW until its import has been observed and recorded. Each run leaves a small summary
(`mg.daw.summary/1`: host, host version, method, SMF export version, date, input hashes, findings, edit roundtrip,
unreadable fields and the sha256 of the local raw reports) under `tests/daw/evidence/`, listed in its `SHA256SUMS`; the
raw reports stay local. The 2026-12-01 REAPER run (SMF export version 2) is recorded from
`tests/daw/records/reaper-import-2026-12-01.json`; its raw reports are no longer held, so its summary lists no inputs.

#### REAPER findings and their fix
- Version 1 findings, now fixed in SMF export version 2 (owner decision 2026-12-01: "Fix both, versioned"; see
  `docs/lab/engineering/rounds/migrations.md`):
  - Single-track files (stems, `tracks/NN_*.mid`) imported under the song title. Version 2 names their tempo track
    after the part.
  - Same-key overlapping notes were shortened by REAPER. Version 2 ends the earlier note one tick before the restart in
    the written file, so REAPER and the file agree. The rewrite is reported, not silent: `SmfExportReport` lists each
    one and `midigenesis export` prints a `midi_rewritten:` line per rewrite (research mismatch item 10). Since MG-830
    every MIDI export path reports it the same way: `midigenesis generate --out`, `midi-export`, `mgl compile --out`,
    `pipeline --out`, `preview --out`, `additive-compare --out`, `recipes compose --out` and `seam-preview --out` (these five
    since MG-4193, as the message of the studio's generator browser),
    `midigenesis_ws export` and `album export` print an `export_report: <file> items=N` block on standard error
    (`midi_rewritten:`, `midi_key_approximated:`, `midi_value_limited:` (MG-4193, a value outside its MIDI range written
    as the nearest one), `midi_lyric_left_out:` (MG-4123, fitted syllables whose note has moved) and `export_drop:` lines; nothing when the file changed nothing), and
    the MCP tools `export.midi` and `song.export` return the same lines in the result field `export_report`.
- SMF export version 3 (chore RP-178, 2026-12-04; current; files that differ from version 2 only, the REAPER runs above
  stay version 2 evidence):
  - A modal key is written with its parent scale's key signature (D dorian: no sharps or flats, minor flag) instead of
    the tonic's major signature, plus a text event `mg:key D dorian` that `midigenesis_ws import` reads back.
  - MG-4194: any other key that has no exact signature is written with the signature of the major or minor key on its
    root with the same third: a scale with a minor third and no major third (minor pentatonic, blues, hungarian minor,
    hirajoshi, octatonic whole-half) gets the root's minor signature (A minor pentatonic: no sharps or flats), the rest
    the root's major one; the `mg:key` text is written as before, and files written earlier still read back. The
    score (`score.musicxml`) gets the same signature for these keys.
  - Bank select (controllers 0 and 32) is written before the program change at the same tick, and import keeps the first tick-0
    program as the track program, so no extra `program 0` is written.
  - A song that declares no key or tempo (an imported file without those events) is written without a key signature
    and without a tempo event; readers then apply the SMF defaults (C major, 120 qpm).
- Import (MG-830): markers become song sections (label from the marker text, start at the bar line, a marker inside
  a bar moves to the next bar line with `import.marker_misaligned`); key signatures on any track become the song key
  (tick 0) or key changes, with the exact mode read back from `mg:key`. A marker or key that cannot be used is listed
  (`import.marker_unused`, `import.key_conflict`, `import.key_misaligned`, `import.key_unsupported`,
  `import.key_text_ignored`); a file without a key signature keeps the undeclared default (no key is invented).
- Still observed (informational): items end at the last bar with content rather than at End Of Track. All items start
  at 0, so files stay aligned.

#### Re-running the REAPER check
1. Make the exports, write a jobs file (`<input .mid>`, a tab, `<output .json>` per line), then run
   `cmake -DREAPER=<reaper.exe> -DJOBS=<jobs.tsv> -DOUT_DIR=<dir> -P cmake/owner/reaper_import.cmake`
   (add `-DDRY_RUN=ON` to see the plan without starting REAPER). This starts REAPER once with a 300 s cap
   (`-DTIMEOUT`, at most 300). The import script writes the reports and a done marker, then quits REAPER itself
   without saving; if REAPER does not exit, the timeout stops it. The runner does not drive REAPER's windows: set
   REAPER's "MIDI File Import" question once to expand tracks, import the tempo map and import markers (tick all three
   and "Don't ask again"), or answer it by hand while the run waits. Without REAPER the runner prints `SKIPPED`
   (exit 4) and starts nothing.
2. Run `mg_repo_check daw-reaper-reports <run dir> --write --summary tests/daw/evidence/reaper-<yyyymmdd>-v<N>.json
   --date <yyyy-mm-dd> --edit <agree|differ|not-run>` (the edit result comes from the MG-1090 roundtrip), add the file's
   sha256 to `tests/daw/evidence/SHA256SUMS`, and paste `mg_repo_check daw-support --generate --summaries tests/daw/evidence`
   between the table markers above. Keep the run folder local.

#### Checking one of your own exports in REAPER
1. `midigenesis midi-export song.mgproj --dir exports --name song`
2. `cmake -DEXPORT_DIR=exports/song -DOUT_DIR=<new dir> -DREAPER=<reaper.exe> -P cmake/owner/reaper_import.cmake` copies the
   song file and every stem, checks each against its SHA-256 in `stems.json`, and imports them all in one REAPER run. Add
   `-DPREPARE_ONLY=ON` to stop before REAPER starts.
3. `mg_repo_check daw-reaper-reports <new dir>` compares track count, names, notes, controllers, tempo, metres and markers.
4. Edit the song in the DAW, save it as MIDI and bring it back with `midigenesis_ws reimport` (see
   [the command line guide](../cli/README.md#from-the-daw-back-into-the-song)).

Not tested in a DAW: steps 2 and 3 with a folder written by the current `midi-export`. The automatic test
(`daw.reaper_schema2_exact`) uses reports written by hand, and step 4 is checked with files edited by the test itself.

#### Re-running the Ableton Live check
1. Stage the Remote Script and a scratch project with the inputs (`<run>/inputs/manifest.json` lists the MIDI files
   and their sha256):
   `cmake -DACTION=stage -DOUT_DIR=<run dir> -DINPUTS=<run>/inputs -DPROJECT_DIR=<new scratch dir> -P cmake/owner/ableton_import.cmake`. Every sha256 is checked before anything is created; without Live's default
   Set the runner prints `SKIPPED` (exit 4).
2. Start Live, open `<scratch dir>/MidiGenesisCheck.als`, select `MidiGenesisCheck` as a Control Surface (Settings >
   Link, Tempo & MIDI), and wait: `cmake -DACTION=wait -DOUT_DIR=<run dir> -P cmake/owner/ableton_import.cmake`
   (at most 1800 s).
3. Close Live with "Don't Save", then
   `cmake -DACTION=cleanup -DOUT_DIR=<run dir> -DPROJECT_DIR=<scratch dir> -P cmake/owner/ableton_import.cmake` removes the staged script and the scratch project.
4. Compare with `mg_repo_check daw-ableton-reports <run dir> --write` (CTest `governance.daw_ableton_reports`).

#### Ableton Live manual qualification (MG-1091)
Done by a person in Live; nothing here is automated, and no other Live project is touched.
1. Import: in a new empty Live Set, Create > Import MIDI File and pick the export's song file.
2. Edit one note: raise the first note of the first track by one semitone.
3. Export: select the edited clip and use Export MIDI Clip; save it next to the run, not over the export.
4. Reimport the exported clip into a second new Set and compare it with the edit.
5. Keep: the export folder as written, the exported clip, the run notes (Live version, date) and a sha256 of each file.
6. Observe: track count and names, note counts, note pitches, starts and lengths, velocities, tempo and time signature as
   shown in Live.
7. Live cannot read back programs, controllers or the tempo map through its Object Model; list them under `unreadable`.
8. Write the summary by hand: `method` `manual`, `edit_roundtrip` `agree` or `differ`, `findings` the number of observed
   differences, `raw_bundle_sha256` the sha256 of the notes file; add it and its sha256 under `tests/daw/evidence/`.

### Manual check procedure (per DAW)
1. Export a bundle of the reference song with `midigenesis export <project> --dir <dir> --name <name>`
   (or the studio's File > Export bundle).
2. Import `full_composition.mid` (drag into an empty project, choose "import tempo/time signature" where offered).
3. Verify: tempo 128 BPM, 4/4, 160 bars; seven instrument tracks plus no empty extra tracks; drums on the
   percussion channel; section markers present; last note ends at bar 160; no notes hanging after stop.
4. Import one file from `tracks/` into a project at 128 BPM and confirm it lines up with the full file.
5. Record DAW name, version, OS, date, the checklist outcome and a screenshot path in
   `.autonomy/evidence/MG-104/daw-<name>.md`, then mark the real-validation sub-gate in the ledger.

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

### DAW import checklist (MG-295)

This is the human procedure for the MG-295 acceptance item "actual DAW import if available". Automated tests
never perform or pass it: the CTest suite checks the files with an independent MIDI reader
(`oracle.production_midi`), while this check needs a person, a DAW and ears. Until the owner records a result in
`.autonomy/evidence/MG-295/daw-import-record.json`, the DAW import is **pending human validation**.

Status 2026-12-04: the record's `status` is still `pending_human_validation`. Two related runs exist: a REAPER 7.86
import observed on 2026-12-01 (`.autonomy/evidence/MG-295/daw-import-reaper.md`) and an automated Ableton Live 12
attempt on 2026-12-02 that imported nothing (`.autonomy/evidence/MG-295/ableton-20261202T0110Z/README.md`). Neither
replaces the owner's Ableton check.

#### What to import

Each production export folder (`midigenesis midi-export ...` or File > Export production MIDI... in the studio)
contains:

| File | Purpose |
|---|---|
| `<name>.mid` | Full song, SMF format 1: tempo/meter/key/marker track plus one track per MidiGenesis track |
| `stems/NN-<track>.mid` | One file per track: the same tempo/marker track plus that track only; every stem ends at the song end |
| `stems.json` | Stem metadata (`mg.stems` v1): names, channels, programs, note counts, pitch ranges, tick ranges, fingerprints |
| `daw_import_checklist.md` | The expected values for *this* export, generated from `stems.json`; tick the boxes while checking |

Sample exports for the owner's check are written outside the repository to
`%USERPROFILE%\Documents\MidiGenesis\MG-295-daw-samples` (see the evidence README for the exact commands).

#### Ableton Live 12 (owner's DAW: Live 12 Standard)

Live's manual (S152, section 5.2 "MIDI Files") documents importing from the browser or Create > Import MIDI File:
in the Arrangement View the file lands at the insert marker, in the Session View in the selected clip slot, and the
data is copied into the Set. The manual page does not state how multi-track files, tempo or meter are handled, so
those are exactly what this check observes.

1. Create an empty Live Set. Note the Set tempo before importing (Live may keep its own tempo).
2. Arrangement View, insert marker at 1.1.1. Drag `<name>.mid` from the browser into the arrangement.
   - Record: how many MIDI tracks were created, their names and order, whether the Set tempo/time signature changed.
3. Undo, then drag all files in `stems/` at once (or one by one) to 1.1.1.
   - Record: each clip starts at 1.1.1 and all clips end at the same bar; clip names match the stem names.
4. Open a clip of a track that has keyswitches (export with `--articulations keyswitch-basic`).
   - The keyswitch keys appear as short notes just before articulation changes. Live names key 24 "C0" (middle C = C3);
     MidiGenesis and the checklist also print "C1" (middle C = C4). Both refer to the same key number 24.
5. Open a clip of a track with controller lanes (`--lanes ...`). In the clip's Envelopes box choose MIDI Ctrl and
   the controller (e.g. 11 Expression), Pitch Bend or Channel Pressure; the envelope follows the listed values.
6. Optional: load a General MIDI style instrument and play back; listen for obvious timing offsets. Sound quality is
   not part of this check.
7. Fill in the record below and in `daw-import-record.json`; only the owner sets `status` to `passed` or `failed`.

#### Other DAWs (generic)

Any DAW that reads Standard MIDI Files format 1 can be checked the same way: import the song file, then the stems;
compare tempo, meter, bar count, track names/order, note counts (most DAWs show them in a list editor), keyswitch
keys by number, and controller lanes against `daw_import_checklist.md`.

#### Record form

```
DAW and version:
Operating system:
Export folder and song sha256 (from stems.json):
Song file: tracks created / names / order / tempo / meter:
Stems: aligned at bar 1 / equal end / names:
Keyswitches visible at the listed keys:
Controller lanes visible with the listed values:
Differences observed:
Result (passed / failed):
Checked by, date:
```

#### What the generated checklist states

The checklist that `midi-export` writes names one recorded import: REAPER 7.86, 2026-12-01, by script, on other files of an
earlier file version. The facts are in `tests/daw/records/reaper-import-2026-12-01.json`, taken from
[DAW compatibility](#reference-daw-compatibility-mg-104), and a test compares the two. Nothing is stated for another DAW, and every
box of a new export is pending until a person ticks it.

#### Known limitations

- Keyswitch profiles are generic examples; real sample libraries use their own keys (write a user map file).
- The independent reader proves the files follow the SMF structure and match `stems.json`; it does not prove any DAW
  interprets them in a particular way.

### Production MIDI export (MG-295)

`midigenesis midi-export` (and File > Export production MIDI... in the studio) writes a folder that is ready to
drag into a DAW. It works offline and never changes the project: articulation maps and controller lanes are
applied only to the exported copy.

```text mg-usage
midigenesis midi-export FILE.mid|FILE.mgproj --dir DIR [--name NAME]
        [--articulations none|keyswitch-basic|cc-basic|MAP.json] [--lanes LANES.json] [--exclude-muted] [--no-program-changes] [--song-marks]
        [--clips all|NAME,NAME=FIRST-LAST,...]
```

Output: `DIR/NAME/` with `NAME.mid`, `stems/NN-<track>.mid`, `stems.json`, `daw_import_checklist.md`. An existing
`DIR/NAME` is refused (exit 3), never overwritten; a failed export leaves nothing behind. Exit codes: 2 usage,
3 I/O (also an input that is missing or cannot be read), 4 an input that cannot be parsed, 5 invalid
map/lanes/composition. With default options the song file is byte-identical
to the regular MIDI export (`generate --out`), and repeated exports are byte-identical.

#### Articulation maps

Notes carry an articulation (normal, staccato, legato, accent, tenuto, marcato). A map turns it into keyswitch notes
or controller values:

| Profile | Writes |
|---|---|
| `none` (default) | nothing |
| `keyswitch-basic` | keys 24..29 (normal..marcato; 24 = C1 with middle C = C4, shown as C0 in Ableton Live), velocity 100, starting ppq/16 ticks before the note and ending at the note |
| `cc-basic` | controller 20 (undefined in the MIDI 1.0 controller table) with values 0, 20, 40, 60, 80, 100 at the note start |

Events are written before the first note of a track and then only when the articulation changes. Notes that start
together form a chord whose lowest note decides. A keyswitch never starts before tick 0 or before the previous
keyswitch on the same key ends (such keyswitches are counted as clamped). Percussion-channel tracks are never mapped.
A track that plays one of the map's keyswitch keys is refused (`articulation.keyswitch_collision`).

`midi-export --preview` lists these events before anything is written: each keyswitch with its key, bar and ticks, each
controller event with its value, and how many controller, pitch bend and pressure events each track will hold. It takes the
same options and refuses the same songs as the export; `--dir` is not needed.

User map (`mg.articulation_map` v1):

```json
{"format": "mg.articulation_map", "version": 1, "id": "my-strings", "lead_ticks": 20, "length_ticks": 10, "velocity": 64,
 "articulations": {"normal": {"mode": "keyswitch", "pitch": 0}, "staccato": {"mode": "keyswitch", "pitch": 1},
                   "accent": {"mode": "cc", "controller": 21, "value": 90}, "tenuto": {"mode": "none"}}}
```

#### Controller lanes

`mg.controller_lanes` v1 (see `tests/fixtures/production/lanes_expression.json`):

```json
{"format": "mg.controller_lanes", "version": 1, "lanes": [
  {"track": 1, "target": "cc:11", "interpolation": "linear", "resolution_ticks": 60,
   "points": [{"bar": 1, "value": 0}, {"bar": 2, "value": 127}]},
  {"track": "Bass", "target": "pitch_bend", "points": [{"tick": 0, "value": 0}, {"tick": 960, "value": 4096}]}]}
```

- `track`: 1-based position or an exact, unique track name. `target`: `cc:N`, `pitch_bend` (-8192..8191) or
  `channel_pressure` (0..127). Controllers 0, 32, 6, 38, 96..101 and 120..127 are refused (bank select, data entry,
  registered and non-registered parameter numbers, channel mode).
- `interpolation`: `step` (one event per point) or `linear` (one value per `resolution_ticks`, default ppq/8, rounded
  half away from zero, ending exactly on the last point); repeated values are dropped.
- Points are strictly increasing and inside the song. A lane overlapping existing events of the same target on that
  track is refused unless `"replace": true`. Limits: 1 MiB file, 64 lanes, 200,000 events.

#### stems.json

With `--no-program-changes` no file holds a program change or a bank select (controllers 0 and 32). `options.program_changes` is then `false`, and the
checklist says that the sounds are chosen in the DAW; without the option that field is not written.

With `--exclude-muted`, muted tracks are left out of the song file, the stems and the clips. `stems.json` still lists them, with
`excluded: muted` (also when the track is empty). A kept track then stands in the song file after the kept tracks before it, and
`song.tracks` is the number of tracks in the file. When only muted tracks hold music the export is refused
(`production.empty`). Without the option every track is in the song file. Solo has no effect on the export.

Song: title, ppq, bars, end tick, duration, tempo and meter changes, options used (full articulation map; per lane
track, target, interpolation, event count and `replace`), song file fingerprint. Per track:
file (or `excluded`: `empty` / `muted`), name, role, `muted` flag, channel (1..16), program and General MIDI name, note count
(keyswitches excluded), keyswitch count and clamps, mixed chords, articulation controller events, pitch range, first
and last event tick, duration, SHA-256 and size, lanes applied.

`--clips` (also `studio export --format production --clips` and the box "One folder of clips per section" of the guided export) writes
clips: `all` for every section with bars, in song order, or a list of section names and `NAME=FIRST-LAST` bar ranges. A name that comes
twice is numbered from 2 on (`chorus`, `chorus 2`), and the numbered names are accepted in a list. Each clip is a folder
`clips/<name>/` with one file per track that plays in it; `stems.json` lists the clips under `clips[]`.

A clip (a section written as its own file) starts with the program, the held pedal, the pitch bend and the channel pressure
that the song has at that moment. `clips[].start_state` lists a bend or pressure that was carried over; other controllers in
force are listed in `controller_state` and not written.

#### Verification

- `oracle.production_midi` / `oracle.production_midi_fixture`: an independent standard-C++ SMF reader
  (`tests/oracles/fileformat/smf.cpp`, MG-861) re-derives every metadata value, keyswitch and lane event.
- Real DAW import: human-only, see [DAW import checklist](#daw-import-checklist-mg-295).

### Instrument preview and the optional FluidSynth backend (MG-294)

MidiGenesis renders audio with its own original oscillator synth by default. Optionally, the studio can render
through a FluidSynth library and a General MIDI SoundFont that **you install yourself**. MidiGenesis never
downloads, bundles or links FluidSynth or any SoundFont, and it makes no network connection for this feature.

#### Preview a track's instrument

Open the **Instrument preview** dock (bottom area, next to Quality/Variations/Jobs/Evaluation):

| Control | Purpose |
|---|---|
| Preview track | The track to audition |
| General MIDI program | The track's program (1-128 with its GM family); choose another to audition it |
| Preview mode | *Short phrase* (two bars around the track's median pitch; drum tracks play their own most used keys) or *Track excerpt* (the track's first four bars) |
| Preview instrument / Stop | Render the preview with the active backend and play it |
| Apply program to track | Writes the chosen program to the track as one undo step (refused for locked tracks) |
| Check sound device | Plays a short sound on the computer's output device and reports below the button whether the device was found and took the sound. Whether you heard it is for you to judge. It isn't done while something plays |

The preview uses exactly the same backend, MIDI channel, bank and program as a full render, so the instrument
you hear in preview is the instrument of the export ("same instrument": identity
`<instrument set>|ch<channel>|bank<bank>|prog<program>`, bank 128 on the drum channel).

#### Optional FluidSynth backend

1. Install FluidSynth 2.x (Windows x64 zip from the official FluidSynth GitHub releases) and a GM SoundFont
   whose license you have reviewed, in a folder of your choice. Do not put them in the MidiGenesis install or
   repository.
2. In *Audio backend*, set the absolute path of `libfluidsynth-3.dll` and of the `.sf2` file.
3. Enter the SoundFont license you reviewed and the approver, then **Record SoundFont approval**. This writes an
   approved entry with the file's SHA-256 to the per-user manifest `soundfonts.json` (in the MidiGenesis
   application-data folder, next to the settings). A changed file has a different SHA-256 and is no longer
   approved.
4. **Apply**. The status line shows `FluidSynth <version> with <SoundFont>` or the reason for the fallback.

Transport playback, instrument previews and bundle WAV export then use FluidSynth; the bundle records the
instrument set (`fluidsynth-<version>/<file>#<sha256 prefix>`). Reverb and chorus are off and rendering is
single-threaded so renders are reproducible for a given library build and SoundFont.

##### Fallback reasons

The original oscillator is used, with a reason, when: FluidSynth is not configured; the library path is missing,
relative or not a `.dll`; the file is not a valid x64 library or cannot be loaded; required entry points are
missing; the version is older than 2.0; the SoundFont is missing, invalid (no `RIFF` `sfbk` header, over 1 GiB) or
not approved; or FluidSynth cannot load the SoundFont.

The library is loaded only from the configured absolute path; its own folder and the Windows system folders are
searched for its dependencies (not the current folder or PATH). Invalid images are rejected before loading, and
Windows error dialogs are suppressed during loading.

##### Limitations

- On Windows the studio tries several spellings of a SoundFont path with non-ASCII characters. If FluidSynth opens
  none of them, the studio names the character that caused it (`soundfont.path_encoding`); move the file to a folder
  whose path uses plain letters.
- The CLI (`midigenesis`) is core-only and always uses the oscillator. `midigenesis_ws studio listen packet` can use
  FluidSynth.
- Audibility, sound quality and a check on your own speakers are for you to judge; MidiGenesis records only
  measured render facts.

#### Developer validation

- Default tests need no FluidSynth: a mock entry-point table (`test_fluidsynth_backend`, `core.fluidsynth_standalone`)
  and original substitute libraries `fake_fluidsynth*.dll` (`test_fluidsynth_loader`, `test_instrument_preview`,
  `fluidsynth.tool_selftest`).
- Opt-in real test: configure with `-DMIDIGENESIS_FLUIDSYNTH_LIBRARY=<dll> -DMIDIGENESIS_SOUNDFONT=<sf2>
  -DMIDIGENESIS_SOUNDFONT_MANIFEST=<approval manifest>` and run `ctest --preset windows-msvc-release -L real-fluidsynth`.
- Evidence tool: `fluidsynth_tool render --library <dll> --soundfont <sf2> --manifest <json> --out <dir> --pieces 3`
  writes WAVs (not committed) and `report.json` (versions, SHA-256, durations, peak/RMS, non-silence,
  identities, re-render determinism).

License review: `docs/lab/engineering/licenses-review/review-register.md` rows 14-15 and `docs/licenses/THIRD_PARTY_NOTICES.md`.

<!-- The two parts below were pages of their own (round-trip.md and piano-roll-tools.md of the former production reference folder) until 14 December 2026; their text is unchanged except for heading levels. -->

### What survives an export and an import

A MIDI file or a score holds less than a song. This page says what comes back when you import a file that was exported here.

#### MIDI

When you open a MIDI file in the studio, it first shows how it read each track: name, notes and role. Choose the track that
carries the melody under *Lead track*; the table shows the roles that follow from your choice, and nothing is opened until you press
*Import*. Leave the first entry to keep the roles as they were read, or cancel to keep the song you have open.

Export, import and export again: the two MIDI files are equal, byte for byte, with three exceptions. A track without notes and
controllers has nothing that an import could keep, so it is missing from the second file. A song without a title gets the name of the
file when it is opened. And when two notes of one key start
together, the export moves one of them by a tick (it says so in its report); note ends of one tick can then stand in another order
in the second file, with the same music. From then on nothing changes.

Not in the file: articulations (a DAW gets them as keyswitches or controllers with `midi-export --articulations`), mute and solo.

Opt-in: `--song-marks` writes the chords and the role of each part as text events. An import reads them back, other programs
ignore them.

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset ambient --form a:4,b:4 --seed 9 --out song.mid --project song.mgproj
wrote song.mid bars=8 ...
$ midigenesis export song.mgproj --dir out --song-marks
bundle ...Untitled files=...
$ midigenesis midi-export song.mgproj --dir daw --song-marks
midi-export ...Untitled stems=...
$ midigenesis_ws studio export --input song.mgproj --format mid --song-marks --out daw
ok export revision ...
```

The studio command line (`midigenesis_ws studio export`) writes into a folder that already exists.

A chord mark that was damaged is left out and named in the import warnings (`import.chord_text_ignored`). When two marks name
different roles for a part, neither counts and the role follows the sound, as without marks. The text of an AI mark stays in the
song's information after an import.

Song marks also carry the song's analysis declarations, so the metrics read a re-imported song as before: planned chord
tensions, a declared swing and a declared style, each as one text event `mg:declare <name> <value>` at the start of the first
track. A damaged or unknown declaration is left out and named in the import warnings (`import.declaration_text_ignored`); when
a name appears twice, the first one counts. (MG-2421)

#### Score

`midigenesis` reads MusicXML scores (`.musicxml`, `.xml`) wherever it takes a MIDI file. Tied notes become one note. Keys, metres,
tempo, dynamics, chord symbols, staccato, accent, tenuto, marcato and drums are read. Grace notes, repeats, lyrics, slurs and
other signs are not; each is listed. Compressed scores (`.mxl`) are refused: save the score as `.musicxml` first.
A note, rest or step with a wrong length is left out and named, and so is a note without a readable octave. The metre of the first
part holds for the whole song; another metre in a later part is named.

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset ambient --form a:4,b:4 --seed 9 --out song.mid --project song.mgproj
wrote song.mid bars=8 ...
$ midigenesis score-check song.mgproj
score notes=... kept=... f1=...
loss bar ..., part ...: ... lasts ... instead of ... ticks
```

The command writes the score of the song, reads it back and lists the differences: the first five of every kind in every part and
how many more there are. `--json` lists all of them. `kept` counts the notes that come back with the same pitch, start and length.
Notes of one part that start together share one loudness in the score, so a soft hi-hat under a loud snare comes back louder.
`notation` lines are mistakes in the score itself:

| Finding | Meaning |
|---|---|
| spelling | a note of the key is written on the line of another note, such as F for E# in F# major |
| overfull bar | a voice holds more than its bar |
| broken tie | a tie does not reach a note of the same pitch |

#### Exporting what you hear

`--exclude-muted` leaves muted tracks out; the export report names them. The export is refused when nothing would be left. Solo is
for listening and never changes an export.

The guided export in the studio looks at the folder again before it writes. When a listed file appeared, went away or was changed
since the list was shown, it writes nothing and shows the new list.

`studio export --export-report` writes `song.mid.export_report.json` (or `song.musicxml.export_report.json`) beside the file. It
lists what the file says differently and names the version of the song it came from. With `--format package` the version is added
to the package's own report.

### Piano roll tools

These tools belong to the layered piano roll of the Edit page. They change what you see or help with one edit at a time.
Nothing is written to the song until a note is changed, and every change is one undo step. The buttons stand at the right
end of the tab row above the roll.

#### Only the drums you use

More, Only used drum rows, folds a drum track: the roll shows one row for each drum that has a note, the highest key on
top, with its number and name ("36 Bass Drum 1"). More, Add a drum row, adds the row of a drum that has no note yet, so you
can draw on it. Notes of other tracks whose row is not shown cannot be selected in this view, so no command changes them
unseen; a selected one is let go when folding starts. Switching it off, or making another instrument active, shows all rows at the place where you were.

#### A time range

Hold Alt and drag over an empty place to set a time range. Ctrl+Alt+Shift+Right and Ctrl+Alt+Shift+Left move its end by one
grid step, also through empty bars (by one beat when snapping is off). Without a range they start from the selected notes.
The notes that start in the range are selected. L plays the range in a loop, or the selected notes when there is no
range; Shift+L ends the loop. (Ctrl+L switches the loop of the transport, and Ctrl+Shift+L the Professional level.) Escape
removes the range. Jumping to another place and moving the playhead never change it.

#### Moving notes to the grid, with swing

More, Move notes to the grid, works on the selected notes, and only on those that start in the time range when there is one.
Straight moves each note to the nearest grid line. The swing entries put every second grid position later: 50 % is straight,
66 % is close to a triplet feel. The new places are shown first, with a list that says for each moving note how far it moves
and why. Enter applies it, Escape drops it. Notes that stay are only counted.

The grid is the one of the roll. The Snap button switches snapping on or off for drawing, moving and resizing; holding Alt
does the opposite for one drag.

#### Velocity

- More, Set velocity, gives all selected notes one value from 1 to 127.
- In the velocity lane, R makes a straight ramp from the first to the last selected note by time, so the notes of a chord are
  equally loud. Shift+R goes by the order of the notes, the lower note of a chord first, so a chord rises too.
- E and Shift+E show the same two ramps without applying them. The old and the new value stand beside each note that
  changes. Enter applies exactly these values, Escape drops them. A new selection drops them too.

#### New and moved notes

- A new note gets the length of the note you moved or resized last. Before that it is one grid step long. Dragging still
  sets the length by hand.
- More, Hear notes while dragging them, plays a note with the sound of the active track each time it reaches another key.
  It is off at the start.
- More, Keep the first drag direction, holds a dragged note on its line. The first 6 pixels decide: go sideways and only the
  time changes, go up or down and only the pitch changes, until you let go. It is off at the start of the studio. Without it,
  Shift does the same for one drag, but follows the longer way so far, so the direction can still change.
- While you hold a note, a change on another track does not take it out of your hand, for example when you accept a new drum
  part or the song is saved. Your note lands where you let go, as one step to undo. The drag ends and nothing moves when the
  tracks you can edit change, or one of their notes or locks, the tempo, the metre, the isolated bars or the rows of the
  folded drum view.

#### Voice-leading findings

- More, List voice-leading findings, checks the tracks shown for parallel fifths and octaves, crossed voices and the like,
  and lists what it finds below the roll. It reads songs in 4/4 whose notes start and end on sixteenths or eighth triplets;
  tracks with chords are left out. The status line says when there is nothing to list or the song cannot be checked.
- Enter on a finding makes the track of its first note the active one, shows its bar and selects its notes. When the other
  note is on a track you are not editing, the status line names that track.
- The list belongs to the song as it was when you opened it. After edits, choose the entry off and on again.

#### Going back

- U goes back one zoom step, up to 50 steps.
- Shift+U brings back the earlier selection, up to 50 steps. It does not touch the song; Ctrl+Z still undoes edits. Notes
  that are gone or locked are left out.

#### All tracks for a moment

The roll normally edits the active track only. Hold the All tracks button to edit the notes of every visible track until you
let go, or click it to do so for one edit. Locked and hidden tracks stay out. Afterwards the tracks you could edit before
are back. An edit that changes several tracks at once still asks you to confirm with Enter.

## Reference: Professional guide

MG-574. The piano roll, the arrangement timeline, versions and branches, alternatives and shortcuts for people who
edit in depth. Start with the [quickstart](quickstart.md) if you have not made a song yet. How songs are stored is in
the [workspace format guide](../architecture/README.md#reference-song-workspace-format); AI composer sessions with providers have their own guide (MG-575).

Every workflow below names the automated tests that exercise it. CTest `docs.round3_guide_mg574` fails when a
workflow cites no registered test, when a menu path is not in the studio's current command map, or when a key in a
key box is not in the [keyboard map](../../tools/repo_check/data/ux/keyboard.md). The keyboard map has the complete key tables; this
guide gives the keys you need per task. Automated evidence only: no person has been observed using these workflows
(screen-reader and usability reviews are owner-pending, MG-540).

### Set up the studio for detailed work

#### Professional level and workspaces

Switch on **View > Professional level** (<kbd>Ctrl+Shift+L</kbd>), or tick Professional in the header. It adds the
arrangement timeline above the roll and the velocity and expression lanes below it; the song is not changed. Move
between the page tabs Create (<kbd>Ctrl+1</kbd>), Edit (<kbd>Ctrl+2</kbd>), Arrange (<kbd>Ctrl+3</kbd>) and Review
(<kbd>Ctrl+4</kbd>; <kbd>Ctrl+5</kbd> opens its History section); the menu mirror is **View > Workspaces > Create**,
**View > Workspaces > Edit**, **View > Workspaces > Arrange**, **View > Workspaces > Review** and
**View > Workspaces > Review > History**. Switching keeps the song, the selection and the transport as they are. Each
page shows the panels used there (MG-596): at the professional level Edit adds region locks and Arrange the arrangement
templates and the AI work overlay. **View > Save layout** keeps the panel arrangement of the current page and level,
**View > Reset layout** restores its default.

Every panel of the studio is also in the Panels tab beside Studio (<kbd>Ctrl+Tab</kbd>, or
**View > Studio or Panels tab**), grouped by task with what it is for and when you need it. Opening a panel there moves it there with everything it
shows; opening it from its page (or "Show here" in its dock) moves it back. Switching tabs never changes the song, the
selection or playback.

Tested by `test_professional_mode`, `test_workspace_switcher`, `test_studio_pages`, `test_panels_tab` and `core.shell_switcher`.

#### Panel areas and extra windows

Fold the left, right or bottom panels with **View > Panel areas > Fold left panels** (<kbd>Ctrl+F7</kbd>),
**View > Panel areas > Fold right panels** (<kbd>Ctrl+F8</kbd>) and **View > Panel areas > Fold bottom panels**
(<kbd>Ctrl+F9</kbd>), or all three with **View > Panel areas > Focus on editor** (<kbd>Ctrl+F11</kbd>); the same
command brings back exactly the panels that were open. <kbd>F6</kbd> and <kbd>Shift+F6</kbd> move between panels.
**View > Undocked views > Editor window** and **View > Undocked views > Analysis window** open a second view of the same
song (at most two of each); closing one stops nothing else.

Tested by `test_responsive_layout`, `test_focus_traversal` and `test_aux_windows`.

#### Transport

**Transport > Play/Pause** (<kbd>Space</kbd>), **Transport > Stop** (<kbd>.</kbd>), **Transport > Return to start**
(<kbd>Ctrl+Home</kbd>), **Transport > Previous bar** (<kbd>[</kbd>), **Transport > Next bar** (<kbd>]</kbd>) and
**Transport > Announce position** (<kbd>Ctrl+Shift+Space</kbd>). The header shows the position as bar.beat.tick and
the tempo, key and meter at the playhead; **Transport > Loop** (<kbd>Ctrl+L</kbd>) loops. When a button has focus,
<kbd>Space</kbd> presses the button instead.

When a note audition or a candidate audition takes the transport, the part that was playing stops where its playhead
is at that moment, also inside the release tail that rings on for a second after the song's last note; the tail is not
played out, and the audition starts from its beginning (MG-2549).

Tested by `test_global_transport`, `test_transport_state` and `core.shell_transport`. The cut point is tested by `test_transport_release_tail`.

**Transport > MIDI devices...** chooses the MIDI input and output. With both connected, **Check loopback** sends 64
test notes (channel 16) to the output and counts what comes back on the input: received, lost, reordered, late (over
20 ms) and the 95th-percentile delay, ending in `loopback OK`, `loopback SLOW` or `loopback FAILED`. Wire the output to
the input first (a cable or a virtual loopback port). The check refuses while the output plays or a recording runs,
opens no other device and never changes the song (MG-2554; tested on mock ports by `test_midi_loopback_check`).

**Transport > Record arm active track** says which track the next recording is for; **Transport > Record**
(<kbd>Ctrl+Shift+R</kbd>) starts and ends it. A recording then waits in its own window until you keep or discard it. **Keep
recording** always writes into the track that was armed when the recording started, also when you switched the arm off or armed
another track meanwhile. When that track is gone or locked, or another song is open, nothing is written and the recording
waits. If the track or the song doesn't come back, arm another track and press **Use the armed track**; then Keep recording
writes there, on the same beats.
Closing the studio asks about a recording that waits.

A recording belongs to its song. Before another song is opened, imported or started, the studio asks about a recording that waits or runs:
keep it in the present song, discard it, or go back. When another song is shown, record arm is switched off, so arm a track of that song first.
A song that Compose finishes meanwhile doesn't replace the one you record for. In a song folder it is stored on a branch of its own. If that
isn't possible, it is only in the window; the message says which. **Use the composed song** puts it in place once you have decided about the recording.
Another branch counts as another song when it shows one.

### Piano roll

The Edit workspace shows the layered piano roll with a piano keyboard strip on its left. It draws the notes of every
visible track in its palette colour; the active track is in front and is the only one you edit. Colour is never the
only cue: selected notes have a thick outline, locked notes a dashed outline and an L badge, context notes a thin
outline. Each gesture is one edit through the same lock and scope checks as every other change, so it is one undo
step.

#### Choose the active track and the context

Activate a track in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
<kbd>Alt+Up</kbd> in the roll to move to the next or previous visible, editable track. Other tracks are ghost context:
visible, but not editable or selectable, unless you use the **All tracks** button
([all tracks for a moment](#all-tracks-for-a-moment)). Hiding a layer is not muting it, and layer changes leave the song
unchanged. Track colours are set in the Track manager panel and are a view preference, not part of the song. When an edit
covers several tracks the studio asks you to confirm the tracks once with <kbd>Enter</kbd>, and every target track changes
or none does.

Tested by `core.pianoroll_layers`, `core.pianoroll_ghosts`, `test_layered_roll_focus`, `test_layered_roll_multiedit`
and `core.pianoroll_palette`.

#### Select notes

Drag a lasso (Shift adds, Ctrl toggles), Shift+click to add a note, Ctrl+click to toggle. With the keyboard,
<kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd> move the note cursor (and select it), <kbd>Ctrl+Up</kbd> and
<kbd>Ctrl+Down</kbd> move within a chord, <kbd>Ctrl+Space</kbd> toggles, <kbd>Ctrl+Shift+Home</kbd> and
<kbd>Ctrl+Shift+End</kbd> extend, <kbd>Ctrl+A</kbd> selects all
that have a row in the view (the folded drum view hides some) and <kbd>Esc</kbd> clears. On a locked note the note
cursor stops without selecting it. Where several notes
overlap, the roll asks which one you mean: Up and Down choose, Enter selects, Escape cancels; picking never edits.

Tested by `test_layered_roll_selection` and `test_layered_roll_overlap`.

#### Create, move and resize

<kbd>B</kbd> toggles the draw tool: click to add a note to the active track, drag to set its length. Without a drag it gets
the length of the note you moved or resized last, before that one grid step.
<kbd>Ctrl+Enter</kbd> adds a note after the note cursor. Drag a note to move it, or either edge to resize it;
<kbd>Esc</kbd> during a drag puts everything back exactly. With the keyboard: <kbd>Up</kbd> and <kbd>Down</kbd> move
the pitch (with <kbd>Shift</kbd> an octave), <kbd>Right</kbd> and <kbd>Left</kbd> move in time by one grid step,
<kbd>Alt+Shift+Right</kbd> or Left moves the end edge, <kbd>Alt+Ctrl+Right</kbd> or Left the start
edge, <kbd>Delete</kbd> removes. Locked notes and inactive tracks are never drawn
into or changed.

Tested by `test_layered_roll_create`, `test_layered_roll_move`, `core.pianoroll_create` and `core.pianoroll_move`.

#### Copy, paste and duplicate

<kbd>Ctrl+C</kbd> copies, <kbd>Ctrl+V</kbd> pastes into the same tracks, <kbd>Ctrl+Shift+V</kbd> pastes into the
active track and <kbd>Ctrl+D</kbd> duplicates after the selection; the status line says what the clipboard holds.

Tested by `test_layered_roll_clipboard` and `core.pianoroll_clipboard`.

#### Grid, snap, zoom and guides

The status line shows the grid and snap. The **Snap** button switches snapping on or off; holding Alt while dragging does
the opposite for that one gesture. A quantize preview shows what would change and changes nothing. Zoom time with
<kbd>Ctrl+=</kbd> and <kbd>Ctrl+-</kbd>, rows with <kbd>Ctrl+Shift+=</kbd> and <kbd>Ctrl+Shift+-</kbd>; scroll an
octave with <kbd>Page Up</kbd> and <kbd>Page Down</kbd>, a view width with <kbd>Ctrl+Page Up</kbd> or
Down; <kbd>Z</kbd> fits the selection (or the song) and <kbd>X</kbd> fits the song. The mouse
wheel scrolls, Shift+wheel scrolls in time, Ctrl+wheel zooms time at the pointer. The view changes; the song and the
selection do not. Scale and chord guides (both off at first) and the drum-lane view of percussion tracks with General
MIDI drum names are switched in the roll itself (keys K, J and Ctrl+Shift+D); they only change the display.

Tested by `test_layered_roll_snap`, `test_layered_roll_navigation`, `test_layered_roll_guides` and
`test_layered_roll_drums`.

#### Piano keyboard strip

Click a key to hear it. With focus on the strip, Up and Down move a semitone, Page Up and Page Down an octave, and
holding Space plays the key; a note never sticks and the song is not changed. Middle C can be labelled C3, C4 (the
default) or C5. Without an instrument output the strip says that audition is unavailable.

Tested by `test_layered_roll_keyboard` and `test_key_audition`.

#### Velocity and expression lanes

At Professional level the velocity lane is below the roll: drag a bar, or use Up and Down (Shift for steps of ten);
Shift-drag or R draws a ramp. In the roll, <kbd>+</kbd> and <kbd>-</kbd> change the velocity of the selected notes in
steps of 8. The expression lane draws controller curves (drag to draw, Alt-drag to erase), switches lanes with [ and ]
while it has focus, and sets articulations with keys 1 to 6; reserved controllers are refused. Each gesture is one
edit, Escape cancels it.

Tested by `test_velocity_lane` and `test_expression_lane`.

#### Proposals over the roll

When you compare a proposal, the roll overlays it on your notes: added notes are marked +, removed notes x, notes
that cannot be applied because they are locked L. The overlay never edits. If the song changes after the comparison
was made, the overlay is removed and the roll asks you to compare again.

Tested by `test_layered_roll_proposal` and `core.pianoroll_proposal`.

### Arrangement

#### Navigate the timeline

The Arrange workspace shows the arrangement timeline (at Professional level it is also above the roll). It shares the
selection and the playhead with the roll and never edits by itself. With the timeline focused: Left and Right move
between section markers and Enter or Space selects a section's bars on every track; Up and Down move between track
lanes; <kbd>Ctrl+Left</kbd> and <kbd>Ctrl+Right</kbd> move the bar cursor and <kbd>Shift+Left</kbd> and
<kbd>Shift+Right</kbd> extend the range; <kbd>Esc</kbd> clears it; <kbd>+</kbd> and <kbd>-</kbd> zoom; F fits the song
and Shift+F the range or section; <kbd>Ctrl+L</kbd> reads the whole arrangement as text. Every pointer action has a
key; the full table is in the keyboard map.

Tested by `test_timeline_view`, `test_accessible_arrangement` and `core.timeline_navigation`.

#### Edit sections

**View > Panels > Section inspector** chooses a section, an operation, the bars and a destination. Preview shows the
exact result; Commit applies exactly that preview as one undo step. If the song changed in between, the panel asks you
to preview again; a change that touches locked material is refused and the song stays as it was.

**Drum fill in** puts a fill into the one bar before the chosen section (a section clicked on the timeline is chosen
here). Pick the drum part and a variation number, then **Preview fill**: the panel names the bar and counts the notes,
and the piano roll draws the changes, but the song stays as it was. **Keep fill** applies it as one undo step; **Discard
fill** drops it. A locked part, section or region over that bar refuses the fill; single locked notes are kept.

Tested by `test_section_edit_panel`, `core.section_edit`, `core.section_fill` and `gui.insert_fill_preview_keep_undo`.

#### Manage tracks

**View > Panels > Track manager** adds, renames, removes (after a confirmation), reorders, sets the instrument, the
group and the colour of a track. Cancel leaves the song unchanged; removing a track is one undo step.

Tested by `test_track_manager_panel` and `core.track_ops`.

#### Harmony, motif and energy lanes

**View > Panels > Harmony lane** adds, changes, moves, resizes or deletes chords and sets the key, with Preview before
Commit; locked chords stay as they are. **View > Panels > Motif lane** shows where each motif appears.
Choosing an occurrence makes its track active and marks its time range on the timeline. **View > Panels > Energy
curve** sets a target energy per section and can prepare a generation request for that section.

Tested by `test_harmony_lane_panel`, `test_motif_lane_panel`, `test_energy_curve_panel` and
`gui.arrangement_additions`.

### Versions and branches

These workflows need a song workspace. In a song workspace every change is a version. Only **Tools > Storage and cleanup...** removes anything from the history, and only the assistant candidates you choose there.

#### Undo across sessions

**Edit > Undo** (<kbd>Ctrl+Z</kbd>) and **Edit > Redo** (<kbd>Ctrl+Y</kbd>) move through versions and keep working after
you close and reopen the song; the History workspace has the same buttons and shows the versions of this session.

Tested by `test_workspace_versions`, `test_document_workspace` and `core.workspace_persistent_undo_standalone`.

#### Switch branches

**Edit > Switch branch...** (<kbd>Ctrl+Alt+B</kbd>) makes another branch active, with its own versions, undo and pending
work; work prepared for other branches stays with them. The next time, the song opens on the branch you were on.
The MGL editor changes with the branch: each keeps its own unfinished plan text, and what you typed is stored on the old
branch first.
The unfinished texts of one branch can take 4 MiB together as they are stored, where a quote or a line break counts twice. A plan text that has
no room any more stays only in the window, and the plan panel says so.

Tested by `test_studio_branch_switch` and `core.workspace_branch_switch_standalone`.

#### Merge part of another branch

**Edit > Merge from branch...** picks the branch and what to merge (for example only the active track, or a bar
range), then Prepare merge. Where both branches changed the same thing, a table shows base, current and incoming
values and you choose Keep current, Take incoming, Take base or a manual value before Merge. The result is one version
with both branches as parents; locks are respected.

If another program changed the current branch after the window last showed it, Merge names the changed places and asks first.
No is the default answer and stores nothing. If the change brings other conflicts, the merge is prepared again and you look at it before you press Merge again.

When both branches added a track or a note, the merged song has both, without a question. If the number that MidiGenesis gave to the
new track or note is already in use, the one from the other branch gets a new number. After Prepare and after Merge
the text names these tracks with old and new number, and their notes by bars.

When the active track or the bar range leaves changes behind, the window names them, the result has only the current branch
as its parent, and a later merge brings the rest. What you answered, with whatever choice, is not asked again until the other
branch changes it. Undo on the current branch also takes back what the song remembers of that merge, so its changes are
offered again; after the undo of a merge that left nothing of the branch behind they are not. Changes that an earlier merge left
behind are listed with their own row, where you can leave them out again; a whole track has no row and is taken. What only a locked part
of the current branch keeps out stays in the other branch: unlock it and merge again.

Tested by `test_studio_merge`, `core.workspace_selective_merge_standalone` and
`core.workspace_merge_conflicts_standalone`.

#### Restore an older version

**Edit > Restore version...** (<kbd>Ctrl+Alt+R</kbd>) shows what would change, then adds the chosen version again as a new version; every
earlier version stays in the history and undo returns to the state before the restore.

Tested by `test_studio_restore` and `core.workspace_revision_restore_standalone`.

#### Search the history

**Edit > Search history...** (<kbd>Ctrl+Alt+H</kbd>) filters versions by author, assistant role, provider, model,
branch, instrument, section, decision and a time window. Searching never changes anything.

Tested by `test_studio_history_search` and `core.workspace_history_search_standalone`.

#### Make every version again

`midigenesis_ws studio song replay --input SONG --json` makes every version of a branch again from the plan kept with it
and compares the notes. It names the first version that differs, with the part and the first event, and for each version
its author, the model that answered and the build that saved it. A version without its own kept plan, for example a hand
edit, is listed as not replayable. The command only reads. An exported song carries the same build data in
`generation_settings.json`, and `midigenesis reproduce` checks the listed files of the export before it plays the song again.

Tested by `backlog.mg_2609.ac01_history_replayed` and `backlog.mg_2609.ac01_first_difference_named`.

#### Promote a candidate

**Edit > Promote candidate...** takes a stored candidate either as a named alternative (a new branch you name) or
stages it into the active branch after a confirmation. Before you choose, the window lists every note that the candidate changes,
with bar, beat and length before and after, and every conflict with the active branch with its reason. Enter and Esc
promote nothing. If the branch changes while the list is open, you get a new list first. The candidate itself is kept unchanged; a conflict points you
to Merge from branch. If another program changed the active branch after the window last showed it, the confirmation names the changed places.
**Accept the candidate...** on the A/B page and **Accept part** in the Candidate decisions window name them and ask in the same way.

A kept candidate that can't be read is listed at the end of the Kept candidates tab as 'damaged', with its number and the
reason. It stays stored, but it can't be applied or discarded; the others work as usual.

Tested by `test_studio_promotion` and `core.workspace_candidate_promotion_standalone`.

#### Change an AI candidate before you apply it

In the composer workbench, the Kept candidates tab offers **Edit as child** for a kept candidate. Change notes there, choose
**Keep as child** and apply the child. The piano roll then shows the notes you wrote or changed as yours, and the notes of
the AI that you left alone as the AI's. The version names the AI model, and an export with the AI mark on carries the mark,
also when you changed every note of the AI. Songs in which you applied such a child earlier keep the marks they have.

AI verbs, Kept candidates and the Branch field of the plan editor follow the branch that the window shows; a branch name that
you typed into the field stays. The AI gets the song of the branch you see, and in a song with several branches the Scope line
above the text to be sent names it. If you switch before the request leaves, nothing is sent. If you switch while it runs, the
answer waits for its branch: the tab names that branch, and Apply is on again when you go back to it. Meanwhile you can ask on
the branch you see: the waiting answer stays as it is, and a line in the tab names its branch. If the branch is gone by
then, the answer stays in the tab and no branch is changed. If two stored answers of the Claude API wait when you open the song, the
next one is shown once you apply, put aside or delete the first. Brief and Write in the AI verbs tab always put their song on the
main line.

Tested by `backlog.mg_4428.ac01_window_two_authors`, `backlog.mg_4428.ac03_export_and_history_name_model` and
`test_mg4958_results_follow_branch`.

#### Keep history storage in bounds

**Tools > Storage and cleanup...** sets a storage budget and a warning level, previews which stored candidates would
be removed and removes exactly the previewed ones, nothing else. It removes each chosen candidate's version, its draft branch and the stored content only that candidate used. Your own versions are never removed. Neither is a candidate that something still uses: a named version, a checkpoint, the newest version, a decision, or a version that other work, another branch or another version with the same content builds on.

A draft that was merged only in part is kept. The list names the changes that only this draft holds, by track and bar, and
removing it asks a second question first, because those changes are lost for good.

Tested by `test_studio_storage` and `core.workspace_storage_budget_standalone`.

### Alternatives

#### Work with alternatives in the studio

Keep an alternative as its own branch with **Edit > Promote candidate...** (named alternative), switch between
alternatives with **Edit > Switch branch...**, bring parts over with **Edit > Merge from branch...**. In the composer
workbench (**View > Composer workbench**), Compare shows a proposal against the song, and Audition current and
Audition candidate play each one before you approve.

Tested by `test_studio_promotion`, `test_studio_branch_switch` and `test_composer_workbench`.

#### Panels added to the pages in Round 4

These panels were built before Round 4 without a studio entry; since Round 4 the pages host them (at the professional
level), and the Panels tab lists them too ([panel reference](../../tests/resources/generated/engineering/rounds/round4/panel-reference.md)).

| Feature | Where it is | Tested by |
|---|---|---|
| Region locks over bars | Edit page, right, tabbed with Chords | `test_region_lock_panel` |
| Arrangement templates as alternatives | Arrange page, tabbed with the Section inspector | `test_arrangement_template_panel` |
| AI work overlay on the timeline | Arrange page, bottom | `test_agent_overlay_panel` |
| Timeline comparison of two versions | Review page, History section | `test_timeline_compare_panel` |
| Candidate browser, note diff, side-by-side roll | Review page, Compare section (**View > Compare candidates**) | `test_candidate_browser_panel`, `test_candidate_diff_panel`, `test_side_by_side_panel` |
| A/B listening and loop audition | Review page, Compare section | `test_ab_audition`, `test_loop_region_audition` |
| Metric comparison, annotations, preferences, ranking | Review page, Compare section | `test_compare_metrics_panel`, `test_candidate_annotation_panel`, `test_preference_feedback_panel`, `test_variant_ranking_panel` |
| Revision requests to a provider | Review page, Compare section | `test_revision_request_panel` |

The panel reference lists no studio entry of their own for naming a version, creating a branch directly and
comparing two versions by id (`core.workspace_named_versions_standalone`, `core.workspace_branch_creation_standalone`,
`core.workspace_version_diff_standalone`).

### Shortcuts

#### Find and change keys

**Help > Keyboard reference** (<kbd>F1</kbd>) lists every command with its current key and menu path, plus the piano
roll and focus keys, and filters as you type. **Tools > Keyboard shortcuts...** assigns, clears or resets keys; a key
that another command uses is refused with that command's name, and reserved keys (Tab, Esc, F6, F10, Alt+F4 and the
menu access keys) cannot be taken. Your keys are stored per user, never in a song. Every command has an access-key
path through the menus, so clearing a key never makes a command unreachable.

Tested by `test_shortcut_help`, `test_keyboard_action_map` and `test_shell_parity`.

#### Run any command by name

**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds commands by name, music term (loop, bounce, regen) or menu
path; Enter runs the selected command exactly as its menu does. Commands that are not available now are listed with
the reason and never run.

Tested by `test_command_palette` and `core.shell_palette`.

## Reference: Visual bridge and audiovisual export (MG-130, MG-131, MG-296)

MidiGenesis can export MIDI-derived timing and energy metadata for an external visualizer, an optional
local audiovisual package (MIDI + WAV + visual metadata + manifest) and, since MG-296, a versioned per-frame
visualiser feed. Export is offline, Qt-free (`mg_core`) and has no external repository dependency.

> **Integration status.**
> - **projectM: observed (MG-296, opt-in).** A locally installed libprojectM 4.1.8 (built by the owner's
>   environment from the official source release, LGPL-2.1, outside the repository) was loaded at runtime by
>   `midigenesis_visualhost`, fed the rendered audio of a generated piece through the visual feed, and rendered
>   offscreen; frame counts, timings and checksums are recorded in `.autonomy/evidence/MG-130/real-projectm/` and
>   `.autonomy/evidence/MG-296/`. This is an observed integration fact only; no claim about visual quality.
> - **VisualCore: not performed.** VisualCore is not available on the development host.
> - **Video: not encoded.** No video encoder is bundled or invoked.
>
> The `av_manifest.json` written by `exportAudiovisual` keeps `"integrations": {"visualcore": "not_performed",
> "projectm": "not_performed"}`: it describes only what the package export itself did (format v1 is byte-stable).
> The timestamp alignment test (`oracle.visual_feed_alignment`, default suite) and the observed projectM run
> (CTest label `real-projectm`, opt-in) are separate results.

### API

`include/midigenesis/export/visual.h` (namespace `mg::exporter`):

| Function | Purpose |
|---|---|
| `Json visualEvents(const Composition&)` | Build the versioned interchange document. |
| `validateVisualEvents(const Json&)` | Validate schema id, exact version, required fields, monotonic times, ranges. |
| `exportAudiovisual(c, parentDir, name, AvOptions)` | Write `<parentDir>/<name>/` atomically (staged dir, renamed on success). |

### Interchange schema `midigenesis.visual-events`, version 1

Canonical JSON (sorted keys). All times come from the composition `TimeMap` (`tickToSeconds`), the same
conversion the offline renderer uses for note starts, so `sample = round(seconds * sampleRate)` lands on the
rendered note start.

| Field | Content |
|---|---|
| `schema`, `version` | `"midigenesis.visual-events"`, `1`. Consumers must refuse any other value. |
| `ppq`, `endTick`, `durationSeconds`, `title`, `generator` | Global timing. |
| `tempoMap[]` | `tick`, `seconds`, `microsPerQuarter` (exact MIDI value), `bpm`. |
| `meters[]` | `bar`, `tick`, `seconds`, `numerator`, `denominator`. |
| `beats[]` | `index`, `tick`, `seconds`, `bar`, `beatInBar`, `downbeat`, `energy` (0..1). |
| `sections[]` | `label`, `type`, `startBar`, `bars`, `startTick`/`endTick`, `startSeconds`/`endSeconds`, `targetEnergy`, `targetTension`. |
| `tracks[]` | `name`, `role`, `channel`, `program`, `muted` (not audible), `onsets[]` of `tick`, `seconds`, `durationSeconds`, `pitch`, `velocity`. |

Energy model: for each beat, the sum of onset `velocity/127` over audible tracks, divided by the largest
beat sum (all zero when there are no audible onsets). It is a density/velocity curve, not a loudness
measurement.

Checked-in fixture: `tests/fixtures/visual_events_v1.json` (tempo change 120 to 90 BPM, two sections, a muted
track). `test_visual` regenerates it into `build/.../artifacts/visual_events_v1.generated.json` and fails if
the output drifts; a schema change requires a new version number, not an edit of v1.

### Audiovisual export

`exportAudiovisual` writes:

- `composition.mid`: type-1 SMF of the composition.
- `preview.wav`: 16-bit stereo render from the original oscillator synth (`midigenesis-osc-v1`).
- `visual_events.json`: the interchange above.
- `av_manifest.json`: SHA-256 of the other three files, audio/MIDI parameters, and an alignment report.

The alignment report lists the first audible onset and every section start as `tick`, `seconds` and WAV
`sample`. The exporter measures the first non-silent rendered frame and refuses to export if it is more than
one sample from the declared onset. The independent adapter re-checks the 16-bit file: silence before the
declared sample and sound within 10 ms after it, tempo map equal to the MIDI tempo meta events, and every
time re-derived from ticks.

### Sample adapter

The C++ oracle `mg_oracle_visual` (tests/oracles/fileformat, C++ standard library only, MG-861) is the reference
consumer. It refuses
unknown schema ids and versions, recomputes all times and the energy curve independently, and builds a
30 fps frame plan (section index, beat phase, energy), which is what a visualizer bridge would drive.
CTest: `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed`.

### Visual feed `midigenesis.visual-feed`, version 1 (MG-296)

`midigenesis av FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--fps N]` writes the MG-131 package and then
`visual_feed.json` next to it (API: `exportVisualFeed(avDir, fps)` in `include/midigenesis/export/visual_feed.h`).
The feed never overwrites an existing file and is not listed in `av_manifest.json`; instead it records the
SHA-256 of `preview.wav` and `visual_events.json`, so a changed file is detected (`verifyVisualFeedFiles`).

| Field | Content |
|---|---|
| `schema`, `version` | `"midigenesis.visual-feed"`, `1`; consumers refuse other values. |
| `fps` | 1..240 (default 30). |
| `audio` | `file`, `sha256`, `sampleRate` (8000..192000), `channels` (1..2), `samples` (per channel). |
| `events` | `file`, `sha256`, `schema`, `version` of the visual events document. |
| `frames` | smallest F with `start(F) >= samples`. |
| `frameClock` | `start(f) = floor(f * sampleRate / fps)`; frame f covers samples `[start(f), min(start(f + 1), samples))`. |
| `cueRule` | `sample = round(seconds * sampleRate)` (half away from zero, clamped to the audio) - the MG-131 alignment rule; `frame = floor(((sample + 1) * fps - 1) / sampleRate)`, i.e. the frame whose range contains the sample. |
| `sectionCues[]` | `index`, `label`, `type`, `tick`, `seconds`, `sample`, `frame`, `presetSlot`. |
| `beatCues[]` | `index`, `tick`, `seconds`, `sample`, `frame`, `bar`, `beatInBar`, `downbeat`, `energy`. |

All arithmetic is integer except the single rounding of `seconds * sampleRate`, so a consumer can re-derive every
value exactly. **Timestamp alignment test:** `mg_oracle_visual feed` (C++ standard library only)
re-derives all frame ranges from the WAV header and every cue from `visual_events.json`, checks the frames tile
the audio exactly and that section cues equal the `av_manifest.json` alignment points, with zero tolerance
(CTest `cli.av_package` + `oracle.visual_feed_alignment`). `core.visual_feed` covers the rules and negative cases.

### projectM host (MG-296, optional)

- **Driver (Qt-free core):** `driveProjectM(ProjectMApi, feed, pcm, options)` uses nine libprojectM 4.x C entry
  points held in a function-pointer table. Per frame it submits exactly that frame's samples
  (`projectm_pcm_add_float`), loads the section preset on its cue frame (`presets[k mod count]`, last cue in a frame
  wins, presets locked so projectM never switches on its own), renders and calls a per-frame callback. The
  instance is always destroyed.
- **Runtime loader (service layer):** `mg::qt::ProjectMLibrary::load(absolutePath)` accepts only an absolute path
  to a `.dll` PE (Portable Executable) image (validated before loading, so Windows never shows a "Bad Image" dialog; system error
  dialogs are also suppressed while loading), loads it with `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
  LOAD_LIBRARY_SEARCH_SYSTEM32` (never the current directory or PATH), resolves all entry points or names the
  missing ones, and records the file SHA-256 and reported version. There is no link-time dependency.
- **Host tool:** `midigenesis_visualhost probe --projectm ABS` and
  `midigenesis_visualhost render --projectm ABS --package AV_DIR --report FILE.json [--preset-dir DIR] [--frames N] [--width W] [--height H] [--sample-every K]`.
  It creates an OpenGL 3.3 core context on a never-shown window (libprojectM 4.1.8 renders into the default
  framebuffer), initializes the GLEW runtime that libprojectM uses on Windows, renders, reads back every Kth
  frame and the last, and writes a `midigenesis.projectm-run` v1 report (library path/SHA-256/version, GL strings,
  frames, per-frame ms min/median/p95/max, sampled-frame SHA-256 and non-blank pixel counts, preset loads).
  Pass = all requested frames rendered, at least one non-blank and at least two distinct sampled frames. Exit
  codes: 2 usage/path, 3 load, 4 package, 5 graphics, 6 criteria not met. Not installed by the package.
- **Opt-in test:** configure with `-DMIDIGENESIS_PROJECTM_LIBRARY=<absolute path to projectM-4.dll>` (and
  optionally `-DMIDIGENESIS_PROJECTM_PRESETS=<dir of .milk files>`), then `ctest -L real-projectm`. Without the
  option the tests are not registered; the default build and suite never need projectM or a graphics adapter
  (stub libraries `projectm_stub*.dll` exercise the loader in `test_projectm_loader`).
- **Acquisition (owner):** projectM is not downloaded by MidiGenesis. The verified host install is recorded in
  `.autonomy/evidence/MG-296/third-party-acquisition.md` (official release v4.1.8 source, LGPL-2.1, plus the
  official GLEW 2.3.1 Windows binaries); see `docs/licenses/dependencies.json`.

### VisualCore (not performed)

An adapter would map `tracks[].onsets` to per-role event channels (drums to pulses, lead to particles, etc.),
`sections` / `sectionCues` to scene changes, and `energy` to a global intensity parameter. VisualCore is not
available on the development host, so no compatibility claim is made.

### Research note: fractal-animation bridge (design only)

Goal: drive a procedural fractal renderer from the interchange without encoding video in MidiGenesis.

- Parameter mapping: section maps to a fractal family or palette (e.g. Mandelbrot or Julia), beat phase maps to
  a zoom/rotation step, energy maps to iteration depth or colour saturation, lead-pitch onsets nudge the Julia
  constant `c` along a path, drum onsets add short brightness pulses.
- Determinism: derive every parameter from the interchange plus a seed, so a frame `f` at `f / fps` seconds
  is reproducible and stays aligned to the WAV by the shared clock.
- Rendering stays outside `mg_core`: an optional external tool (GPU shader or CPU renderer) reads the frame
  plan and writes images. Muxing images and WAV into a video file would use a separately installed encoder
  chosen and licence-checked by the owner. No codec is bundled, invoked or claimed here.
- Open questions: frame budget at 4K, colour-space handling, and whether zoom precision needs
  arbitrary-precision arithmetic for long pieces.

## Reference: Songs on the lanes of a DAW set

A lane layout is a small file that names the tracks of your DAW set: number, name, and which parts belong there. Every
song exported with the same layout arrives on the same tracks in the same order, so one saved set with its instruments
serves a whole album. Everything here works offline and never changes a song.

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset ambient --form a:4,b:4 --seed 9 --out song.mid --project song.mgproj
wrote song.mid bars=8 ...
$ midigenesis lanes list
industrial-26...
general-14...
$ midigenesis lanes copy industrial-26 --out my-set.json --name my-set
wrote my-set.json name=my-set lanes=26
$ midigenesis lanes export song.mid --layout my-set.json --out "song lanes.mid"
lanes-export song lanes.mid layout=my-set ...
$ midigenesis lanes export song.mid --layout my-set.json --dir exports --name song
lanes-export ...song layout=my-set ...
```

| Shipped layout | Lanes |
|---|---|
| `industrial-26` | drums on six lanes, metal hits, impacts, three basses, five guitars, synths, pads, choir, strings, piano, drone, risers |
| `general-14` | drums on four lanes, bass, guitar, piano, chords, pad, strings, brass and winds, arpeggio, lead, other |

They name lanes and roles only. Which instrument sits on a lane is your choice, made once in your set.

### Where a part goes

The first rule that fits decides:

Drum parts come before the others, so a kit always gets its lanes. A drum part and another part never share a lane, unless you
assign them to one.

1. `--assign "VOICE LINE=18,3=9"`: the part with this name, or with this number in the song, goes to this lane.
   A name may hold a comma: an entry ends at the comma after its number.
2. **Words.** A phrase of a lane occurs in the part's name ("gtr l" in `GTR L MUTE`). The phrase with the most words wins;
   of two equal ones, the lane that fits the part's sound. "bell" and "bells" are the same word.
   Parts recognised by the same phrase share the lane; a part that another phrase brings to a taken lane goes on to the next rules.
3. **Drums.** The notes of a drum part are divided: kick, snare, hats, cymbals, toms, percussion.
4. **Sound.** A free lane whose words name the family of the part's program: bells, choir, pad, strings, bass, effects.
5. **Role.** The first lane of the part's role (bass, pad, lead, ...) that is still free.
6. Otherwise the part gets its own track after the layout's lanes.

No part is dropped silently. The command prints what needs attention: parts on their own track, notes out of range, and what
is not written. `--verbose` prints every part and every lane, and `--report FILE.json` saves all of it. An existing file is
written over only with `--replace`, and the song and the layout never. For each lane it says what is really on it: a `part`, a `drum split`, a `double` of another
lane (the same notes) or `empty`. Where two parts of one lane play the same key together, the note is written once, as long as the longer
one and in the playing style of the louder one; the report counts whose style stayed. To keep both a muted and an open note,
give the muted ones keys of their own (below).

### What is in the files

- `--out` writes one MIDI file: tempo, metre and markers first, then one named track per lane with music.
- `--dir` writes a folder: the same file, `stems/` with one file per lane, `tempo.mid`, `stems.json` with the report, and the
  import checklist. Every file starts at bar 1 with its silence, so the clips line up.
- The lane files hold no tempo and no metre. Take both from one source: the song file or `tempo.mid`. `tempo.mid` has one very
  quiet note over the whole song to carry the tempo map; mute its track.
- One lane holds one course of each controller. Where two parts of a lane differ, the first part's course is written, and the
  report names what is not written and what now acts on both parts. A bank select and its program belong together.
- Program changes and bank selects are left out, because the sounds live in your set. So are a volume and a pan that a part
  sets once, at its start: they would work against the mixer of your set. Fades stay. `--keep-sounds` keeps all.
- `--keep-empty` also writes the lanes without music. `--exclude-muted` leaves muted parts out.
- MIDI has 16 channels, a DAW set has as many tracks as you like. With more than 15 lanes besides the drums the channels
  repeat, which is harmless where every track has its own instrument. One synthesizer playing the whole file would mix
  lanes; the report says so, and `--keep-sounds` refuses such a file.

A MIDI file holds no track colour; `color` in a layout is for you. No DAW is started or checked by MidiGenesis. Where Ableton
Live takes its tempo from, and whether every tempo change survives the import, is untested: compare the last tempo of the
checklist with your set.

### A whole album

```console mg-verify host=windows,linux,macos
$ midigenesis generate --preset ambient --form a:4 --seed 1 --out 01.mid --project 01.mgproj
wrote 01.mid ...
$ midigenesis generate --preset ambient --form a:4 --seed 2 --out 02.mid --project 02.mgproj
wrote 02.mid ...
$ midigenesis generate --preset ambient --form a:4 --seed 3 --out 03.mid --project 03.mgproj
wrote 03.mid ...
$ midigenesis lanes copy industrial-26 --out my-set.json --name my-set
wrote my-set.json name=my-set lanes=26
$ midigenesis lanes album 01.mgproj 02.mgproj 03.mgproj --layout my-set.json --dir album --report album/lanes.json
01 Untitled.mid tracks=26 ...
lanes-album album layout=my-set songs=3 lanes=26
```

writes `01 Title.mid`, `02 Title.mid` and so on. Every file has every lane, also the empty ones, so one DAW set with your
instruments fits all songs. Either every song is written or none; existing files are never replaced. An album has at most 999
songs; with more than 99 the names start with three digits, `001 Title.mid`. The file name holds the song's title: after a new title
the next export writes a new file and leaves the old one where it is. Export into an empty folder to see only this album.

A lane has the same MIDI channel in every song: drum lanes channel 10, the others 1 to 9 and 11 to 16 in turn. Drums that you
put on another lane are played on that lane's channel, and the report says so.

A part goes to the lane of its name, then to a free lane that suits its sound. So a part such as "Glow" can find a lane in one
song and have it taken in the next. The command prints one line for each such name, and `--assign` puts it on one lane in
every song:

```text mg-usage
"Glow": lane 17 in song 01, own track in song 03
midigenesis lanes album ... --assign "Glow=18"
```

`--assign` takes part names here, not part numbers. `--keep-sounds` works for an album only with a layout of at most 15
lanes besides the drums, such as `general-14`, because the empty lanes are written too.

A song workspace with an album can keep the layout: `studio album lanes --set my-set.json` stores a copy,
`studio album export-lanes --out DIR` exports every song with it, and `--clear` removes it. Changing the file later does not
change the album.

### Changing a layout

```console mg-verify host=windows,linux,macos
$ midigenesis lanes copy industrial-26 --out my-set.json --name my-set
wrote my-set.json name=my-set lanes=26
$ midigenesis lanes show my-set.json
...
$ midigenesis lanes set my-set.json --lane 12 --name "Left guitar" --words "gtr l,guitar left"
changed lane 12 in my-set.json lanes=26
$ midigenesis lanes set my-set.json --lane 27 --name "Voice guide" --words "voice line,vox"
added lane 27 in my-set.json lanes=27
$ midigenesis lanes remove my-set.json --lane 25
removed lane 25 in my-set.json lanes=26
$ midigenesis lanes check my-set.json
valid my-set lanes=26 warnings=0
```

### Notes that fit the instrument

Three settings of a lane belong to the instrument you put there. They apply to the exported file only.

```console mg-verify host=windows,linux,macos
$ midigenesis lanes copy industrial-26 --out my-set.json --name my-set
wrote my-set.json name=my-set lanes=26
$ midigenesis lanes set my-set.json --lane 1 --map 36=24,35=24
changed lane 1 in my-set.json lanes=26
$ midigenesis lanes set my-set.json --lane 12 --range C1-E5
changed lane 12 in my-set.json lanes=26
$ midigenesis lanes set my-set.json --lane 12 --switches "C0::Palm mute:mute,D0:normal:Open"
changed lane 12 in my-set.json lanes=26
```

- `--map` moves keys: the kick on key 36 is written on key 24. The shipped layouts use the General MIDI drum keys; look up
  the keys of your library and fill them in. `40=28:mute` counts only for parts with "mute" in their name, so muted notes can
  go to the keys where your instrument has them. When two keys of a part share one key afterwards, a later note ends the one
  that still sounds; the report counts these.
- `--range` names the keys the instrument can play. Notes outside it are counted in the report and still written. This helps
  with low tunings.
- `--switches` names the keys that change the way of playing, as `KEY:ARTICULATION:NAME:WORD` with either an articulation
  (normal, staccato, legato, accent, tenuto, marcato) or a word of the part's name. The switch is played a 32nd note before
  the first note it stands for, and again when the way of playing changes. Give a switch for both ways of playing: a part
  without one sounds like the note before it, and the report says so. After a short gap the switch waits until the note
  before has started. The report also counts switches that have no time before their note, notes that start together but need
  different switches, and notes of the music that lie on a switch key. Keys below the notes are the best switches.

Keys are numbers or names with middle C = C4. Ableton Live and some instruments call the same key C3.

`set` with a new number adds a lane; `none` empties a value. You can also edit the file by hand; `check` names the lane and
the field of a mistake.
