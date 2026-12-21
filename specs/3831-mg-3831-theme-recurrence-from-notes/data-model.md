# Data model

**HookMark**: `track` (id of a pitched part), `startBar`, `endBar` (from 0, end not included). Valid when the part exists, is not drums or percussion, the range is not empty and inside the song, and the range holds at least three note starts of the part. One per song; marking again replaces it; stored as metadata `hook.mark`.

**HookPlace**: part (index, id, name), first tick, end tick, bar (from 1), section (index or none), note ids, `semitones` (constant shift from the first place; absent for a move in the scale), `in_scale` (moved in the scale), `tagged` (every note carries the theme's tag).

**ThemeRecurrence**: theme name, notes, checkable and reason, places, sections with a place, `realised_interval_recurrence` (sections with a place / sections; absent without sections).

**DeclaredHook**: `source` (marked | theme_named_hook | first_theme | none), theme name when a theme, part and bars when marked, `state` (measured | not_declared | mark_empty | not_played), places, sections, `recurrence`, `return_match`, `distinctiveness`.

**RepeatedFigure**: part, notes (count), first pitches, places.

**HookRecurrenceReport**: themes, declared hook, `outcome` (repeated | not_repeated | unknown) with reason, figures (at most 32, the rest counted).
