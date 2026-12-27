# Data model: MG-2362

Section cadence row: section (string), last_bar (1-based int), planned {before, after} (authentic | half | plagal |
deceptive | none), ensemble {before, after} (PAC | IAC | HC | DC | PC | none | unknown) with reason (no_change | silent
| unlabelled | no_key | null), agrees {before, after} (bool), goal (authentic | half | plagal | deceptive | null),
goal_met {before, after} (bool | null), notes_changed (bool), note (string | null). At most 64 rows; `truncated` bool.
