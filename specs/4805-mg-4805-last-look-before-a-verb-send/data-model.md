# Data model: MG-4805

Nothing is stored.

| In memory | Life |
|---|---|
| last look of a request | from Send to the end of the send; never written, hashed or sent |
| Cancel mark of the panel | one per send |
| Stop mark of the Claude Code route | set by Stop, cleared at Send and at the end of a send |
