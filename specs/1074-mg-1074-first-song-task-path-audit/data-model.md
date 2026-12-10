# Data model: First-song task path audit (MG-1074)

## FirstSongFlow (Qt-free, existing; additions)
- `exportAvailable() -> bool`: true iff state is Created or Listened (including after `playbackUnavailable`); false in
  Empty, Ready, Creating, Failed, Cancelled.
- No new state; `next()` and `statusText()` unchanged.

## GuideStep (existing)
- New step id `export`: text "Then Tab to Export MIDI and press Space to write a MIDI file; listening is optional."
  (no key: the page button has no global shortcut).

## Task path inventory (document + fixture)
- Path: `id` (start_screen | quick_start_wizard | simple_compose | level_switch), `steps[]`.
- Step: `n`, `action`, `control_or_key`, `required` (bool), `disposition` (kept | merged | removed), `reason`,
  `replacement` (required when merged/removed).
- Fixture `task_paths.json`: per path `before` and `after` required interaction counts.

## Task log (`midigenesis.first_song_task/1`)
See [contracts/task-log.md](contracts/task-log.md).

## Validation rules
- `removed` never applies to a Professional action/dock/shortcut (checked against the before list).
- `after <= before` for the simple_compose path.
