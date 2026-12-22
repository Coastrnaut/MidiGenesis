# Data Model: MG-3482

- **PartClipRequest**: part (track name, or the stable id as a number), section (label; first match in song order) or
  startBar (1-based, when given, wins), leadInSeconds >= 0 (default 1.0), tailSeconds >= 0 (default 1.0).
- **PartClip**: name ("<title or untitled> - <track name> - <section label>"), clip (Composition: one track, shifted
  notes), sectionStart (tick), sectionSeconds, audio (Buffer: leadIn + section + tail frames, lead-in all zero).
- Errors (nothing written): export.part_clip.part (unknown or ambiguous part), export.part_clip.section (unknown
  section), export.part_clip.bad_time (negative lead-in or tail), and the audio errors of the synthesizer.
