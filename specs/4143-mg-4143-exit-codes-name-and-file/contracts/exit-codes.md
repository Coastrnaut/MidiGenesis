# Contract: exit codes of the routes (MG-4143)

| Route | Input | Exit | stderr contains |
|---|---|---|---|
| analyze F --melody-track NAME | no track named NAME, or NAME empty | 2 | `no track named 'NAME'` |
| analyze F --melody-track NAME | two tracks named NAME; drum, percussion or silent track | 5 | today's text |
| chart-write REQ --notes-from-midi M --track NAME | no track of M named NAME | 2 | `no MIDI track named 'NAME'` |
| chart-write REQ --notes-from-midi M [--track NAME] | NAME silent; no --track and several sounding tracks | 5 | today's text |
| chart-morph REQ --base C --strategy ID | ID not a catalog id (also empty, or not a string in the request) | 2 | `[chart.morph.strategy_name]`, `ID` |
| chart-morph REQ --base C --strategy ID | ID disabled or not an existing-part performance strategy; bad seed | 5 | `[chart.morph.strategy]` |
| chart-write REQ | dialect D not funk/industrial | 2 | `[chart.write.dialect]`, `D` |
| chart-write REQ | lane L not in the dialect | 2 | `[chart.write.lane]`, `L`, the lane codes |
| chart-morph REQ --base C | dialect D unknown | 2 | `[chart.extract.request]`, `D` |
| chart-morph REQ --base C | lane L unknown | 2 | `[chart.extract.lane]`, `L`, the lane codes |
| chart-replace REQ --base C | dialect D unknown | 2 | `[chart.replace.dialect]`, `D` |
| occurrences (5 forms) | a JSON input missing or unreadable | 3 | the path |
| occurrences (5 forms) | a JSON input empty or not JSON | 4 | `--OPTION is not JSON` |
| chart-extract F (and the chart-morph lane form) | F empty, unreadable at all, or no PAT and no SECTION line | 4 | `[chart.extract.unreadable]` |
| chart-extract F | sections present but strict check fails, no END OF SONG, section past the end | 5 | `[chart.extract.base]` |
| chart-extract F --source-sha256 X | X differs | 5 | `[chart.extract.stale]` |
| chart-extract F --lane CLAV --section 1 (funk-002) | crossing note, no preserve | 5 | `[chart.extract.straddle]` |
| chart-morph ... --approve-sha256 X --out P | X differs from the preview | 5 | `Approval must match` |

MCP: `chart.extract`, `chart.write` and `chart.morph` return the same refusal codes and messages for the same inputs.
No request or response schema changes. Every refused call writes no file.
