# Contract: note origins in the study record

`result.json`, `fsd.windows[]`, added by MG-3819:

```json
{"note_origins": {"generator": [0, 1, 2], "generator_tools": ["generator_melody"],
                  "tool_selection": [3, 4], "selection_tools": ["score_notes"],
                  "answer": [5], "all_tool_calls_seen": true}}
```

- Numbers are places in the added notes of the accepted answer, counted from 0.
- `generator`: first seen in the result of a tool that composed it (`notes` and `provenance`), or composed by the native engine.
- `tool_selection`: first seen in what the model gave to a tool, or in the result of a tool that did not compose it. A whole answer
  (an object with `patch`) inside a call is ignored.
- `answer`: seen in no tool call.
- Only the study record has it; a run without the study options keeps its result.
