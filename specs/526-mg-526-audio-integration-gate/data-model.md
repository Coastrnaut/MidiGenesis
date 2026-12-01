# Data model: MG-526 Audio integration gate

No persisted data. Test-only records:

- **RenderFingerprint**: frames (int64), sampleRate (int), channels (int), peak (double, 0..1), rms (double), sha256 (hex of little-endian int16 samples).
- **GateLine**: step (play, region, ab, meters, stream, preview, key, export, midi_out_loss, midi_in_loss), check text, label (ACTUAL | LOGICAL | MOCK), outcome (pass/fail). Printed one per line.
- **OwnerPending** (static list in the log and README): speaker listening, DAW import of the exported files, hardware MIDI output and input unplug, audio output device loss.

State transitions checked (from MG-512): None -> Song -> CandidateAudition (preempt) -> Song; Song stale after edit -> play refused -> reload. MIDI output: Off -> Connected -> playing -> Lost (no sends). MIDI input: Off -> Connected -> Lost (take kept).
