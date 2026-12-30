# Contract: the line about changes without effect

- Label `aiSongUnusedLine`, accessible name "Changes that this song will not use", directly under `aiSongReviewLine`.
- Shown only in the review step, when approval would use the editor's content and at least one listed field is changed.
- Text: `These changes will not change this song: <fields>. To have them used, change the brief and ask for a new plan.`
- `<fields>`: comma-separated, in this order.

| Stored key | Text |
|---|---|
| `brief.prompt` | `Prompt` |
| `brief.genre` | `Genre` |
| `brief.mood` | `Mood` |
| `brief.targetSeconds` | `Target duration` |
| `brief.instruments` | `Instruments` |
| `brief.constraints` | `Constraints` |
| `songKinds`, `sectionKinds` | `Work to plan (<changed boxes, in the order of the boxes>)` |

The text holds no content of a field.
