# Contract: `lead_repetition` block (`mg.lead_repetition/1`)

`studio analyze --all --json` -> `result.lead_repetition`. Without `--all` the block is absent.

```json
{"schema": "mg.lead_repetition/1",
 "leads": [{"track": 0, "name": "Lead", "source": "lead", "bars": 8, "bar_copies": 7, "bar_copy_share": 0.875,
            "longest_exact_repeat_bars": 4, "max_consecutive_bar_copies": 7}],
 "findings": [{"code": "melody.looping", "severity": "advisory", "status": "violated", "evidence": "notes",
               "requested": "fewer than 3 bar copies in a row", "actual": "7 bar copies in a row (bars 1-8)",
               "location": {"track": 0, "...": "finding location"}, "message": "...",
               "first_bar": 1, "last_bar": 8, "bar_copies": 7}],
 "note": "exact repetition of whole bars; a loop of two or more different bars is not flagged; not a quality judgement"}
```

- `reason` is present and `leads` empty when the song has no melody line.
- `source` `melody_line`: no Lead track; `track` is -1 when the line is taken from several tracks, and `tracks` lists them.
- `longest_exact_repeat_bars` is searched in the first 4096 bars; the other numbers cover the whole song.
- Bars in `first_bar` and `last_bar` count from 1; the location follows the finding record (end exclusive).
