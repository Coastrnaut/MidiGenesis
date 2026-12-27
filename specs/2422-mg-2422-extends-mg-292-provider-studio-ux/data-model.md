# Data model: MG-2422

Nothing is stored. All entities are compiled-in tables or computed.

## JourneyStep
- `id`: start_compose_offline | open_provider_studio | provider_offline_status | new_song | generate_offline | play |
  save | export_midi (in this order).
- `surface`: start_screen | provider_studio | main_window.
- `control`: objectName of the control (for the GUI split), e.g. `studioMode`, `studioStatus`.
- `path`: a catalogue id (`action:actionSave`, `tab:dockProviders/providerStudio`, ...) or `start:compose_offline`;
  `extra` key parts after the catalogue path (for example the description and Ctrl+Enter, the file name and Enter).
- `spokenName`: accessible name (non-empty).
- `announcement`: opening words of the studio's own text when the step finishes (non-empty; no song content, paths or provider text).

## JourneyVerdict
- `ok`, or `code` in `journey.no_keyboard_path | journey.unnamed | journey.silent | journey.key_clash |
  journey.too_long | journey.unknown_path` with `step` id; `actions` (count per research R5).
