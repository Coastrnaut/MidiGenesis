# Words: MG-4878 (wait for the owner)

| Where | Words |
|---|---|
| Notice at the start, title | Model on this computer |
| one request | MidiGenesis ended before you had decided about an answer of the model on this computer, so the answer may have been lost: {model}, asked {time} UTC. The song had no song folder, and without one such answers aren't stored. It cost nothing, and nothing is sent again. |
| several | MidiGenesis ended before you had decided about answers of the model on this computer, so they may have been lost. The song had no song folder, and without one such answers aren't stored. They cost nothing, and nothing is sent again. (then one line each: {model}, {time} UTC; and {n} more) |
| Status line, once per window | The request to the model on this computer couldn't be noted ({place}). If MidiGenesis ends unexpectedly, the next start can't tell you that an answer may have been lost. |
| Notice about private parts, after "This song has no song folder, so sends of it aren't recorded under its name." | Requests to a model on this computer are recorded for all such songs together; the last one: {time} to {model}. |
| `compose-calls-begun.txt` | MidiGenesis keeps the record of requests from songs without a song folder in the folder compose-calls beside this file: Compose with Claude, and requests of the composer session to a model on this computer. |
| Privacy guide, row of `compose-calls` | Only for songs without a song folder: one record per request of **Generate > Compose** with Claude, and per request of the composer session to a model on this computer (model, time, tokens, cost), without the text ... |
