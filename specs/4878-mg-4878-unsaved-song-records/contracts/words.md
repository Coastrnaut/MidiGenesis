# Words: MG-4878 (wait for the owner)

| Where | Words |
|---|---|
| Notice at the start, title | Model on this computer |
| one request | MidiGenesis ended before you had decided about an answer of the model on this computer, so the answer may have been lost: {model}, asked {time} UTC. The song had no song folder, and without one such answers aren't stored. It cost nothing, and nothing is sent again. |
| several | MidiGenesis ended before you had decided about answers of the model on this computer, so they may have been lost. The song had no song folder, and without one such answers aren't stored. They cost nothing, and nothing is sent again. (then one line each: {model}, {time} UTC; and {n} more) |
| Status line, once per window | The request to the model on this computer couldn't be noted ({place}). If MidiGenesis ends unexpectedly, the next start can't tell you that an answer may have been lost. |
| Notice about private parts, after "This song has no song folder, so sends of it aren't recorded under its name." | Requests to a model on this computer are recorded for all such songs together; the last one: {time} to {model}. |
| Privacy guide, row of `compose-calls` | Only for songs without a song folder: one record per request of **Generate > Compose** with Claude, and per request of the composer session to a model on this computer (model, time, tokens, cost), without the text ... At the end of the row: You can delete the folder. If it held requests to Claude, Compose with Claude then sends nothing for songs without a song folder until you choose **Start a new count**. If it held only requests to a model on this computer, Compose with Claude works as before |

## Proposed, not built: a damaged record without the sign file (ruling 596)

Tests of MG-5309 hold today's words, so these need a yes first.

| Where | Words |
|---|---|
| Refusal | Not sent: the record of requests from songs without a song folder ({file}) can't be read. Nothing shows that you used Compose with Claude for such songs before, but MidiGenesis can't be sure. Put a good copy back, or choose Start a new count beside your limits; the damaged file is kept. |
| Status line at the start | The record of requests from songs without a song folder ({file}) can't be read. Compose with Claude sends nothing for such songs until you put a good copy back or choose Start a new count beside your limits. A model on this computer still works. |
