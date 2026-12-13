# Contract: flags and reports

All fields are written only when there is something in them.

## Flag

`{"code", "counts_apart", "message", "section"?, "track"?, "bar"?}`

| Code | Counts apart | When |
|---|---|---|
| `song.no_notes` | yes | the song has no notes; the message says why (no section, no track, or N silent tracks) |
| `song.empty_section` | yes | no note sounds in a declared section (not listed when the song has no notes) |
| `song.one_pitch_class` | yes | every pitched track with notes holds one pitch class, and at least one repeats it |
| `song.pitched_drum_on_bass` | no | a tuned drum sounds with a bass note at 0, 12, 19, 24, 28, 31, 34 or 36 semitones |

Lists hold at most 32 flags of one code; the last one then names the total.

## Where

| Place | Field |
|---|---|
| `mgl validate --json`, `mgl.validate`, `mgl.lint`, `mgl.compile_candidate`, `score.summary` | `flags` |
| `mgl validate`, `mgl compile` | one line `flag: CODE: message` each; exit code unchanged |
| stored plan result event, `studio song create` and `status` (`plan`) | `flags`, `translation`, `repair` |
| Studio, Compose with AI, step Review | the status line: the first three messages of each kind and what the person can do; button "Ask for a new plan" while a flag counts apart |
| `aisong` result (`plan`, `final`), `fullsong` result (`final`) | `flags`, and `flagged` true when one of them counts apart; `plan.real_path` does not change |
| `fullsong-summary` cell / route | `flagged` true / number of completed, kept and checked songs that are flagged (then `qualified` does not include them) |
| context of an AI role | `song_flags` (one text with the first three flags and the number of the others) |
| benchmark cell / arm summary | `flags` / `flagged` (then `ok` does not include them) |
| `mgl.compile_candidate` | `motif_occurrences` (at most 200, with `motif_occurrences_total`) |

## Translation row

`{"part", "brief", "plan", "result"}` with result `kept`, `changed`, `dropped`, `brief_used` (the plan is silent, the brief's value is
used), `not_checked` (free text) or `default` (nobody chose the value; it is the program's own).

## Repair

`{"failed_checks": [{"code", "where", "message"}], "changes": [{"statement", "name", "change"}]}` with change `repaired`, `dropped` or
`added`.

## Motif occurrence

`{"motif", "track", "section", "bar", "statement", "operation", "notes"}`. Bars count from 1.
