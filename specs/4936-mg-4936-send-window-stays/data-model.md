# Data model

No stored form changes.

| Item | Meaning | Rule |
|---|---|---|
| Shared outcome | what became of the send | empty until the send has ended; filled also when the window is destroyed during a send |
| Remembered Stop | a Stop since the last press of Send | cleared by the next press of Send and by the end of the send |
| Send state | open, preparing, running, ended | preparing → ended (Stop: nothing started, no call); counted → ended (Stop: Claude Code ended without the text, the call counts); running → ended (answer, Stop, network mode, window destroyed) |
