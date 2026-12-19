# Research: MG-1308

- Decision: no product change. The import (MG-353/355) already keeps protected transcripts byte for byte and the vault
  (MG-492) refuses a wrong key with ws.transcript.decrypt without writing. Rationale: the item's acceptance is a guard
  on this behaviour. Alternative: a passphrase scheme (rejected: not in the product; would be a new capability needing
  its own id and owner decision).
- Decision: "music plays" = MIDI export of the main head with every note (compositionToSmf V3 + writeSmf; note-on count
  equals the score's note count). Rationale: playback in the studio sends exactly this stream; no audio device in CTest.
- Decision: one verification function used for the real import and the plant, so the plant shows that the check
  can fail.
