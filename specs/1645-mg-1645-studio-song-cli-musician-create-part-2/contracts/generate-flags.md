# Contract: A length in time, a flag for every brief field, and notes that count in the metre

| Flag | Refused with | Effect |
|---|---|---|
| `--duration SECONDS` or `M:SS` | 2 (form, or with `--bars`), 5 (range) | nearest whole number of bars |
| `--instruments A,B` | 2 (empty), 5 (unknown word; whole words, plural s allowed) | parts of the song, printed |
| `--mood TEXT`, `--constraints "A;B"`, `--layers N`, `--tuning ID` | 2 (`--layers` not a number), 5 (rules of a brief) | kept in the project; no note changes |
| `--beats dotted` | 2 (another word), 5 (metre not 6/8, 9/8 or 12/8) | the pattern engines count dotted beats; the song keeps `"beats": "dotted"` in its metadata |

Lines: `parts: piano, winds (asked for); drums, bass, lead (kept from the profile house)`; `length: 88.9 seconds in 37 bars (asked for 90)`; `notice: --mood changed no note: the offline engines do not read it (kept in the project file)`.

A brief knows the ten historical presets only. With any other profile (`house`, `celtic_jig`) the stored brief has no `genre`; the stored request names
the profile.
