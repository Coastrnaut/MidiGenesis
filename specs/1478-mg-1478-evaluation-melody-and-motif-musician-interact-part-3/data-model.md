# Data model: MG-1478

New fields of the stored plan, all optional:

- themes[].pickup: a duration; unset = no upbeat. It ends where a note or rest ends and is shorter than the whole theme; not together with
  themes[].meter.
- Codes: warning `mgl.compile.upbeat_silent`, error `mgl.motif.upbeat` (both new).
