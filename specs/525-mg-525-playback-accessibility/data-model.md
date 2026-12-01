# Data model: MG-525 Playback accessibility

## Transport status (in memory, derived)

| Field | Source |
|---|---|
| state | TransportService snapshot (Playing, Paused or Stopped). The text "Out of date" is used when the snapshot is stale. |
| owner | The snapshot owner. It is "song" for the song. Any other owner is named instead of a bar position. |
| bar, beat | `musicalPosition()` gives a 0-based bar and beat. The status shows both 1-based. |
| total bars | `Composition::totalBars()` of the current song. |
| track | The display name of the piano roll's active track, or "no track". |

## Text format

`<State> · bar <b>, beat <n> of <total> · track <name>`

Two cases use a different text:

- When an audition holds the transport: `<State> · <owner name> · track <name>`.
- When the song is empty: `Stopped · nothing to play`.

## Announcement rule

Send a NameChanged event only if the text changed, and then only if either of these holds:

- the state changed since the last announcement, or
- at least 1,000 ms have passed since the last announcement.

Each NameChanged event increments the announcement counter. Announce position always sends exactly one announcement.

Nothing in this model is persisted.
