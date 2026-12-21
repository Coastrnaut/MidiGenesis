# Data Model: MG-1684

First-song journey (MG-394) plus one transition:

| From | Event | To |
|------|-------|----|
| Created, Listened | song emptied (no notes) | Ready when a brief is typed, else Empty; playback-unavailable note cleared |
| Empty, Ready, Creating, Failed, Cancelled | song emptied | unchanged |
