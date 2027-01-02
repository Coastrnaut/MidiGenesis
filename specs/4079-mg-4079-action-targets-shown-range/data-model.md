# Data model

View state only; nothing here is stored.

| Item | Values | Rule |
|---|---|---|
| Newest part | none, notes, bars | the last choice of the person; an empty part is never newest; the other part takes over |
| Cause | person, derived | derived never changes the newest part unless it empties it |
| Gesture count | a number | rises with each choice of the person that changed the selection or the newest part |
| Target context | notes, selected lanes, active track, bars, `widened`, newest part, the range's tracks | the last two aren't written to the stored request |
| Target offer | kind, usable or the reason, bars, chosen | chosen = the target of the newest part |

## Transitions

| Before | Event | After |
|---|---|---|
| notes newest | person selects bars (new or the same) | bars newest; notes kept |
| bars newest | person selects notes (new or the same) | notes newest; bars kept |
| notes newest | bars derived again | notes newest |
| bars newest | the roll drops notes it can't edit | bars newest; chosen notes untouched |
| notes newest | notes emptied by Esc or deletion | bars newest, or none |
| bars newest | bars cleared by Esc | notes newest, or none |
| any | another song | none |
