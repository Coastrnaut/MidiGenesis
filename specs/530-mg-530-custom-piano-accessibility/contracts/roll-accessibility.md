# Contract: layered roll accessibility (UI contract)

## Roll interface (`mg::gui::LayeredRollWidget`)

| Property | Value |
|---|---|
| Role | List |
| Name | "Layered piano roll" (unchanged, MG-529) |
| Description | existing mode/grid/zoom/selection description (unchanged) |
| Value | "Note cursor: <note words>." or "No note cursor." then "<n> notes selected. Active track <N> <name>. <k> notes in view[; first 512 listed]." |
| Children | one ListItem per AccessibleNoteList entry, same order |

## Note item

| Property | Value |
|---|---|
| Role | ListItem |
| Name | `describeNote` wording, e.g. "C4 (60), bar 1 beat 1, length 1 beat (480 ticks), velocity 96, track 1 Piano, note cursor, selected" |
| States | selectable (not context/locked), selected, focusable, focused (cursor), readOnly (locked or context), offscreen (outside view) |
| Rect | note rectangle clipped to the roll, global coordinates |
| Valid | while its note is in the roll's current list |

## Events

| Trigger | Event |
|---|---|
| cursor move (Ctrl+arrows, Ctrl+Shift+Home/End) | Focus, child = cursor index |
| selection change | SelectionWithin on the roll |
| applied edit, scene change | ValueChanged on the roll; NameChanged per edited item in view |

## Keys added

| Key | Action |
|---|---|
| Alt+Down | next visible editable track becomes active (focus scope follows) |
| Alt+Up | previous visible editable track becomes active |
