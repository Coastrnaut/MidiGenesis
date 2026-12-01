# Contract: global transport (MG-396)

| Control | Command | Key | Result |
|---|---|---|---|
| `transportPlay` | `actionPlay` | Space | play the song (load if needed) / pause when the song plays |
| `transportStop` | `actionStop` | . | stop |
| `transportToStart` | `actionTransportToStart` | none (Transport > Return to start) | seek 0 when the song is loaded |
| `transportLoop` | `actionTransportLoop` | Ctrl+L | loop selected bars or whole song; off when on; `shell.transport.not_loaded` when the song is not loaded |
| `transportSeek` | (direct) | arrows/page keys on the slider | seek within the loaded song only |

Readout labels: `transportPosition`, `transportTempo`, `transportKey`, `transportMeter`, `transportState`.
Invariant: workspace or level changes never call play, stop, seek or load.
