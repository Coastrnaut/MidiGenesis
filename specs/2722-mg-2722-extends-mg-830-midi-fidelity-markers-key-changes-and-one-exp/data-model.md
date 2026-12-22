# Data Model: MG-2722

Two ImportWarning codes (existing structure: code, message, track, tick, value):
- `import.duplicate_note`: track = file track, tick = the second note-on, value = pitch; message "pitch P struck again
  on channel C while it still sounds".
- `import.key_untrusted`: track -1, tick 0, value = share in percent; message "the C major key signature at tick 0 fits
  only S% of the note onsets; a DAW may have written it by default".
