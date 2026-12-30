# Contract: refusals for a locked track

| Case | Code before | Code now | Message now |
|---|---|---|---|
| click, the active track is locked | `pianoroll.no_edit_scope` | `pianoroll.track_locked` | Nothing can be edited here: track N is locked. |
| click, several tracks chosen, none editable, at least one locked | `pianoroll.no_edit_scope` | `pianoroll.track_locked` | Nothing can be edited here: track N is locked. |
| click on a note of a chosen, locked track | `pianoroll.ghost_not_editable` | `pianoroll.track_locked` | Track N is locked. |
| delete, move, resize, louder, softer, duplicate, typed velocity, quantize; nothing selected, nothing editable because of a lock | `pianoroll.empty_selection` | `pianoroll.track_locked` | Nothing can be edited here: track N is locked. |
| direct move, new note or controller edit on a locked track | `pianoroll.out_of_scope` | `pianoroll.track_locked` | track N is locked |

Next step for `pianoroll.track_locked` (unchanged words): "Unlock the track in Track controls, or choose another track with Alt+Down."

Unchanged: `pianoroll.scope_changed` comes first; hidden, not editable, not chosen and missing tracks; the draw tool; pasting; copying; the edit mode line; the
velocity and controller lanes.
