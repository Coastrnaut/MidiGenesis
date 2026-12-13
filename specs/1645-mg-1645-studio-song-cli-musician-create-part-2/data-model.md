# Data Model: A length in time, a flag for every brief field, and notes that count in the metre

| Item | Rule |
|---|---|
| compoundBeats | request switch; written to the settings only when true; effective in bars with numerator 6, 9 or 12 (any multiple of 3 above 3) over 8 |
| `beats` in the song's metadata | `dotted`, only when the switch is on; read for every note made for the song later |
| duration | seconds or minutes:seconds; 2 to 1200 seconds |
| `brief` in the project | the brief fields that were given, in the text form of a brief; only when one of mood, constraints, layers, tuning is given |
