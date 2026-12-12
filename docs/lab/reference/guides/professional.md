# Professional guide

> The public guide [docs/guides/professional.md](../../../guides/professional.md) is the maintained one. This longer lab copy is kept for its
> detail and sources; where the two differ, follow the public guide.

MG-574. The piano roll, the arrangement timeline, versions and branches, alternatives and shortcuts for people who
edit in depth. Start with the [quickstart](../../../guides/quickstart.md) if you have not made a song yet. How songs are stored is in
the [workspace format guide](workspace-format.md); AI composer sessions with providers have their own guide (MG-575).

Every workflow below names the automated tests that exercise it. CTest `docs.round3_guide_mg574` fails when a
workflow cites no registered test, when a menu path is not in the studio's current command map, or when a key in a
key box is not in the [keyboard map](../../engineering/rounds/round3/ux/keyboard.md). The keyboard map has the complete key tables; this
guide gives the keys you need per task. Automated evidence only: no person has been observed using these workflows
(screen-reader and usability reviews are owner-pending, MG-540).

## Set up the studio for detailed work

### Professional level and workspaces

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

### Panel areas and extra windows

Fold the left, right or bottom panels with **View > Panel areas > Fold left panels** (<kbd>Ctrl+F7</kbd>),
**View > Panel areas > Fold right panels** (<kbd>Ctrl+F8</kbd>) and **View > Panel areas > Fold bottom panels**
(<kbd>Ctrl+F9</kbd>), or all three with **View > Panel areas > Focus on editor** (<kbd>Ctrl+F11</kbd>); the same
command brings back exactly the panels that were open. <kbd>F6</kbd> and <kbd>Shift+F6</kbd> move between panels.
**View > Undocked views > Editor window** and **View > Undocked views > Analysis window** open a second view of the same
song (at most two of each); closing one stops nothing else.

Tested by `test_responsive_layout`, `test_focus_traversal` and `test_aux_windows`.

### Transport

**Transport > Play/Pause** (<kbd>Space</kbd>), **Transport > Stop** (<kbd>.</kbd>), **Transport > Return to start**
(<kbd>Ctrl+Home</kbd>), **Transport > Previous bar** (<kbd>[</kbd>), **Transport > Next bar** (<kbd>]</kbd>) and
**Transport > Announce position** (<kbd>Ctrl+Shift+Space</kbd>). The header shows the position as bar.beat.tick and
the tempo, key and meter at the playhead; **Transport > Loop** (<kbd>Ctrl+L</kbd>) loops. When a button has focus,
<kbd>Space</kbd> presses the button instead.

Tested by `test_global_transport`, `test_transport_state` and `core.shell_transport`.

## Piano roll

The Edit workspace shows the layered piano roll with a piano keyboard strip on its left. It draws the notes of every
visible track in its palette colour; the active track is in front and is the only one you edit. Colour is never the
only cue: selected notes have a thick outline, locked notes a dashed outline and an L badge, context notes a thin
outline. Each gesture is one edit through the same lock and scope checks as every other change, so it is one undo
step.

### Choose the active track and the context

Activate a track in the Tracks panel (arrow keys, then <kbd>Enter</kbd>), or press <kbd>Alt+Down</kbd> and
<kbd>Alt+Up</kbd> in the roll to move to the next or previous visible, editable track. Other tracks are ghost context:
visible, never editable or selectable. Hiding a layer is not muting it, and layer changes leave the song unchanged.
Track colours are set in the Track manager panel and are a view preference, not part of the song. Choosing focus
mode or the multi-track scope has no studio control yet; in the multi-track scope the studio asks you to confirm the
tracks once with <kbd>Enter</kbd>, and every target track changes or none does.

Tested by `core.pianoroll_layers`, `core.pianoroll_ghosts`, `test_layered_roll_focus`, `test_layered_roll_multiedit`
and `core.pianoroll_palette`.

### Select notes

Drag a lasso (Shift adds, Ctrl toggles), Shift+click to add a note, Ctrl+click to toggle. With the keyboard,
<kbd>Ctrl+Right</kbd> and <kbd>Ctrl+Left</kbd> move the note cursor (and select it), <kbd>Ctrl+Up</kbd> and
<kbd>Ctrl+Down</kbd> move within a chord, <kbd>Ctrl+Space</kbd> toggles, <kbd>Ctrl+Shift+Home</kbd> and
<kbd>Ctrl+Shift+End</kbd> extend, <kbd>Ctrl+A</kbd> selects all and <kbd>Esc</kbd> clears. Where several notes
overlap, the roll asks which one you mean: Up and Down choose, Enter selects, Escape cancels; picking never edits.

Tested by `test_layered_roll_selection` and `test_layered_roll_overlap`.

### Create, move and resize

<kbd>B</kbd> toggles the draw tool: click to add a note to the active track, drag to set its length.
<kbd>Ctrl+Enter</kbd> adds a note after the note cursor. Drag a note to move it, or either edge to resize it;
<kbd>Esc</kbd> during a drag puts everything back exactly. With the keyboard: <kbd>Up</kbd> and <kbd>Down</kbd> move
the pitch (with <kbd>Shift</kbd> an octave), <kbd>Right</kbd> and <kbd>Left</kbd> move in time by one grid step,
<kbd>Alt+Shift+Right</kbd> or Left moves the end edge, <kbd>Alt+Ctrl+Right</kbd> or Left the start
edge, <kbd>Delete</kbd> removes. Locked notes and inactive tracks are never drawn
into or changed.

Tested by `test_layered_roll_create`, `test_layered_roll_move`, `core.pianoroll_create` and `core.pianoroll_move`.

### Copy, paste and duplicate

<kbd>Ctrl+C</kbd> copies, <kbd>Ctrl+V</kbd> pastes into the same tracks, <kbd>Ctrl+Shift+V</kbd> pastes into the
active track and <kbd>Ctrl+D</kbd> duplicates after the selection; the status line says what the clipboard holds.

Tested by `test_layered_roll_clipboard` and `core.pianoroll_clipboard`.

### Grid, snap, zoom and guides

The status line shows the grid and snap. Holding Alt while dragging bypasses snapping for that one gesture; there is
no separate snap switch yet. A quantize preview shows what would change and changes nothing. Zoom time with
<kbd>Ctrl+=</kbd> and <kbd>Ctrl+-</kbd>, rows with <kbd>Ctrl+Shift+=</kbd> and <kbd>Ctrl+Shift+-</kbd>; scroll an
octave with <kbd>Page Up</kbd> and <kbd>Page Down</kbd>, a view width with <kbd>Ctrl+Page Up</kbd> or
Down; <kbd>Z</kbd> fits the selection (or the song) and <kbd>X</kbd> fits the song. The mouse
wheel scrolls, Shift+wheel scrolls in time, Ctrl+wheel zooms time at the pointer. The view changes; the song and the
selection do not. Scale and chord guides (both off at first) and the drum-lane view of percussion tracks with General
MIDI drum names are switched in the roll itself (keys K, J and Ctrl+Shift+D, which the keyboard map does not list yet);
they only change the display.

Tested by `test_layered_roll_snap`, `test_layered_roll_navigation`, `test_layered_roll_guides` and
`test_layered_roll_drums`.

### Piano keyboard strip

Click a key to hear it. With focus on the strip, Up and Down move a semitone, Page Up and Page Down an octave, and
holding Space plays the key; a note never sticks and the song is not changed. Middle C can be labelled C3, C4 (the
default) or C5. Without an instrument output the strip says that audition is unavailable.

Tested by `test_layered_roll_keyboard` and `test_key_audition`.

### Velocity and expression lanes

At Professional level the velocity lane is below the roll: drag a bar, or use Up and Down (Shift for steps of ten);
Shift-drag or R draws a ramp. In the roll, <kbd>+</kbd> and <kbd>-</kbd> change the velocity of the selected notes in
steps of 8. The expression lane draws controller curves (drag to draw, Alt-drag to erase), switches lanes with [ and ]
while it has focus, and sets articulations with keys 1 to 6; reserved controllers are refused. Each gesture is one
edit, Escape cancels it.

Tested by `test_velocity_lane` and `test_expression_lane`.

### Proposals over the roll

When you compare a proposal, the roll overlays it on your notes: added notes are marked +, removed notes x, notes
that cannot be applied because they are locked L. The overlay never edits. If the song changes after the comparison
was made, the overlay is removed and the roll asks you to compare again.

Tested by `test_layered_roll_proposal` and `core.pianoroll_proposal`.

## Arrangement

### Navigate the timeline

The Arrange workspace shows the arrangement timeline (at Professional level it is also above the roll). It shares the
selection and the playhead with the roll and never edits by itself. With the timeline focused: Left and Right move
between section markers and Enter or Space selects a section's bars on every track; Up and Down move between track
lanes; <kbd>Ctrl+Left</kbd> and <kbd>Ctrl+Right</kbd> move the bar cursor and <kbd>Shift+Left</kbd> and
<kbd>Shift+Right</kbd> extend the range; <kbd>Esc</kbd> clears it; <kbd>+</kbd> and <kbd>-</kbd> zoom; F fits the song
and Shift+F the range or section; <kbd>Ctrl+L</kbd> reads the whole arrangement as text. Every pointer action has a
key; the full table is in the keyboard map.

Tested by `test_timeline_view`, `test_accessible_arrangement` and `core.timeline_navigation`.

### Edit sections

**View > Panels > Section inspector** chooses a section, an operation, the bars and a destination. Preview shows the
exact result; Commit applies exactly that preview as one undo step. If the song changed in between, the panel asks you
to preview again; a change that touches locked material is refused and the song stays as it was.

Tested by `test_section_edit_panel` and `core.section_edit`.

### Manage tracks

**View > Panels > Track manager** adds, renames, removes (after a confirmation), reorders, sets the instrument, the
group and the colour of a track. Cancel leaves the song unchanged; removing a track is one undo step.

Tested by `test_track_manager_panel` and `core.track_ops`.

### Harmony, motif and energy lanes

**View > Panels > Harmony lane** adds, changes, moves, resizes or deletes chords and sets the key, with Preview before
Commit; locked chords stay as they are. **View > Panels > Motif lane** shows where each motif appears. **View >
Panels > Energy curve** sets a target energy per section and can prepare a generation request for that section.

Tested by `test_harmony_lane_panel`, `test_motif_lane_panel` and `test_energy_curve_panel`.

## Versions and branches

These workflows need a song workspace: every change is a version, and nothing is ever deleted from the history.

### Undo across sessions

**Edit > Undo** (<kbd>Ctrl+Z</kbd>) and **Edit > Redo** (<kbd>Ctrl+Y</kbd>) move through versions and keep working after
you close and reopen the song; the History workspace has the same buttons and shows the versions of this session.

Tested by `test_workspace_versions`, `test_document_workspace` and `core.workspace_persistent_undo_standalone`.

### Switch branches

**Edit > Switch branch...** (<kbd>Ctrl+Alt+B</kbd>) makes another branch active, with its own versions, undo and pending
work; work prepared for other branches stays with them.

Tested by `test_studio_branch_switch` and `core.workspace_branch_switch_standalone`.

### Merge part of another branch

**Edit > Merge from branch...** picks the branch and what to merge (for example only the active track, or a bar
range), then Prepare merge. Where both branches changed the same thing, a table shows base, current and incoming
values and you choose Keep current, Take incoming, Take base or a manual value before Merge. The result is one version
with both branches as parents; locks are respected.

Tested by `test_studio_merge`, `core.workspace_selective_merge_standalone` and
`core.workspace_merge_conflicts_standalone`.

### Restore an older version

**Edit > Restore version...** shows what would change, then adds the chosen version again as a new version; every
earlier version stays in the history and undo returns to the state before the restore.

Tested by `test_studio_restore` and `core.workspace_revision_restore_standalone`.

### Search the history

**Edit > Search history...** (<kbd>Ctrl+Alt+H</kbd>) filters versions by author, assistant role, provider, model,
branch, instrument, section, decision and a time window. Searching never changes anything.

Tested by `test_studio_history_search` and `core.workspace_history_search_standalone`.

### Promote a candidate

**Edit > Promote candidate...** takes a stored candidate either as a named alternative (a new branch you name) or
stages it into the active branch after a confirmation. The candidate itself is kept unchanged; a conflict points you
to Merge from branch.

Tested by `test_studio_promotion` and `core.workspace_candidate_promotion_standalone`.

### Keep history storage in bounds

**Tools > Storage and cleanup...** sets a storage budget and a warning level, previews which stored candidates would
be removed and removes exactly the previewed ones, nothing else. Versions are not removed.

Tested by `test_studio_storage` and `core.workspace_storage_budget_standalone`.

## Alternatives

### Work with alternatives in the studio

Keep an alternative as its own branch with **Edit > Promote candidate...** (named alternative), switch between
alternatives with **Edit > Switch branch...**, bring parts over with **Edit > Merge from branch...**. In the composer
workbench (**View > Composer workbench**), Compare shows a proposal against the song, and Audition current and
Audition candidate play each one before you approve.

Tested by `test_studio_promotion`, `test_studio_branch_switch` and `test_composer_workbench`.

### Panels added to the pages in Round 4

These panels were built before Round 4 without a studio entry; since Round 4 the pages host them (at the professional
level), and the Panels tab lists them too ([panel reference](../../engineering/rounds/round4/panel-reference.md)).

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

## Shortcuts

### Find and change keys

**Help > Keyboard reference** (<kbd>F1</kbd>) lists every command with its current key and menu path, plus the piano
roll and focus keys, and filters as you type. **Tools > Keyboard shortcuts...** assigns, clears or resets keys; a key
that another command uses is refused with that command's name, and reserved keys (Tab, Esc, F6, F10, Alt+F4 and the
menu access keys) cannot be taken. Your keys are stored per user, never in a song. Every command has an access-key
path through the menus, so clearing a key never makes a command unreachable.

Tested by `test_shortcut_help`, `test_keyboard_action_map` and `test_shell_parity`.

### Run any command by name

**Tools > Command palette...** (<kbd>Ctrl+K</kbd>) finds commands by name, music term (loop, bounce, regen) or menu
path; Enter runs the selected command exactly as its menu does. Commands that are not available now are listed with
the reason and never run.

Tested by `test_command_palette` and `core.shell_palette`.
