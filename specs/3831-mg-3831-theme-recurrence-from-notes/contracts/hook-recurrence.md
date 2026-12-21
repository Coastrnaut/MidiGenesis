# Contract: hook recurrence (`mg.hook_recurrence/1`)

Core: `analysis::hookRecurrence(song)`, `hookRecurrenceJson(song, report)`, `markHook(song, track id, first bar, end bar)`, `clearHookMark(song)`, `hookMarkOf(song)`.

Errors of `markHook`, nothing changed: `hook.mark_track` (no such part, or drums), `hook.mark_range` (empty or outside the song), `hook.mark_notes` (fewer than three starts).

JSON: `schema`, `sections`, `themes` [{`theme`, `theme_notes`, `checkable`, `reason`?, `places`, `sections_with_theme`, `realised_interval_recurrence`}], `declared_hook` {`source`, `theme`?, `mark`? {`track`, `track_name`, `first_bar`, `last_bar`}, `state`, `places`, `sections_with_hook`, `recurrence`, `return_match`, `distinctiveness`}, `outcome`, `reason`?, `figures` [{`track`, `track_name`, `notes`, `places`}], `figures_total`, `note`.
Each place: `track`, `track_name`, `bar`, `position`, `start`, `end`, `section`, `semitones` or `moved_in_scale`: true, `tagged`, `note_ids`.
Absent numbers are null.

Commands:

- `studio melody recurrence [--branch B]`: the report of the song's head. Reads only.
- `studio edit hook --track ID --start-bar N --end-bar N` (bars from 0, end not included) or `studio edit hook --clear`: writes one new version with the mark set or removed; `--base-revision` and `--dry-run` as for the other edit commands. Refusal: `studio.validation.hook`, nothing written.

Window: Edit > Mark selection as hook (the selected bars of the selected part), Edit > Remove hook mark. The status line names the part, the bars and in how many sections the hook plays. While a mark exists, the text of Remove hook mark names its bars and its part when the menu opens.

The metrics `longform.theme_recurrence`, `song.hook_recurrence`, `song.hook_distinctiveness` and the reports `mg.theme_check/1` and `mg.studio.melody_motifs/1` are unchanged.
