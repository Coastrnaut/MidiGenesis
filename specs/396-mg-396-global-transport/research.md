# Research: MG-396 Global transport

Sources S678, S679 (docs/research/sources.json); note docs/round3/research/global-transport.md.

- Decision: one transport bar in the global header, outside the workspace pages, bound to the single transport
  service. Rationale: S678 (Live 12 manual 3.1, 3.6) - one control bar holds transport and tempo, and switching the
  main views changes only the interface, not what plays. Alternatives: a transport per page (several controls for one
  state); menu-only transport.
- Decision: playback only on explicit Play; Stop and Play/Pause always reachable by key and button. Rationale: S679
  (WCAG 2.2 SC 1.4.2) - audio that plays by itself must be stoppable; we avoid auto-play entirely.
- Decision: position as bar.beat.tick via the song's tempo map (MG-513 format); tempo, key and meter at the playhead
  read-only (editing belongs to the document editors and their lock checks).
- Decision: Loop range = selected bars, else whole song rounded to bars; refused with a reason when the song is not
  loaded (no hidden load).
