# Contract: album panel (MG-1414)

Widget `mg::gui::AlbumPanel(StudioDocument*, QString projectDir)`, object name `albumPanel`.

| Action | Studio command | Parameters |
|--------|----------------|------------|
| Create | `album create` | title, keys |
| Add track | `album add-track` | mgl, id |
| Order | `album order` | apply = true |
| Check | `album check` | - |
| Export | `album export` | out |

Track list `albumTrackList`: one row per track in album order, "N. title (id): key, tempo BPM, slot[, no music yet]".
Result line `albumStatus`: done text, the check outcome, or "<command> refused (<code>): <message>".
Without a workspace: the list says so and every action is refused with the same text.
