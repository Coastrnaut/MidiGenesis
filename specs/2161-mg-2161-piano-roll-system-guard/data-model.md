# Data model

- **Refusal**: code `pianoroll.active_track_changed`; message "The active track changed from <track> to <track> while the mouse
  button was held. The drag was given up and nothing was changed." A track is "track <number> <name>" or "a track that was removed".
- **Engine list line**: `<engine id><TAB><reason>`; empty lines and lines starting with `#` are ignored.
