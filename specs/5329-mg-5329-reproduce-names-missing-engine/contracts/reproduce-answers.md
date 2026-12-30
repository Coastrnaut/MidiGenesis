# Contract: answers of `midigenesis reproduce` with exit code 5

Every answer starts with `not reproduced: `. The first line that fits is used.

| Settings | Answer |
|---|---|
| an engine starting with `neural:` or `llm:`, or with `mock` in its name | `neural/LLM or mock engines are nondeterministic; exact reproduction is not expected` |
| no request | `no compose request recorded` |
| one engine not in the catalogue | `engine missing: 'NAME' is not in this program's engine list, so the song cannot be made again exactly` |
| several | `engines missing: 'A', 'B' are not in this program's engine list, so the song cannot be made again exactly` |
| more than five | `engines missing: 'A', 'B', 'C', 'D', 'E' and N more are not in ...` |
| a track without an engine name | `a track names no engine, so the song cannot be made again exactly` |
| marked "not deterministic", no reason above, no engine listed as missing | the first sentence |
| the song made again is another one | `MIDI differs (expected ..., got ...)`, as before |

Names come in alphabetical order, each once, on one line, at most 80 bytes each. Exit codes 0, 3, 4 and 5 are unchanged.
