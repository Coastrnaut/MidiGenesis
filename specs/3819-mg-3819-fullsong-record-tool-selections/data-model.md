# Data model

| Item | Fields | Rules |
|---|---|---|
| Seen note | start, duration, pitch, velocity; group; tool | the first appearance in the window stays |
| Origin record | `generator`, `tool_selection`, `answer` | note numbers in the accepted answer, counted from 0, ascending; each note in exactly one |
| | `generator_tools`, `selection_tools` | names of the tools that gave a listed note, sorted, each once; a native window has "native engine" |
| | `all_tool_calls_seen` | false when the loop reports more executed calls than were seen |

A window whose answer was not accepted has three empty lists.
