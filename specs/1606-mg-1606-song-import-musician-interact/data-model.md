# Data model: MG-1606

- **ImportWarning** (existing, include/midigenesis/midi/smf.h:152): code `import.channel_instrument_change`; message
  "channel <C> changes instrument; its notes stay in one part" (C 1-based); track = file track index (0-based, printed 1-based); tick = the change's
  tick; value "instrument <old> -> <new>" (1-based).
- Rules: one warning per change with `tick > first note start` and new instrument != current; a change to the same instrument is none; changes
  before the first note set the current instrument silently. Parts without notes give no warning.
- **Part** (existing Track): unchanged fields; role from `inferRole(channel, first program)`.
