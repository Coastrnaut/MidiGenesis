# Research: MG-3916

- Decision: MIDI Tuning Standard real-time single-note tuning change, `F0 7F 7F 08 02 <program> <count> <key> <xx> <yy> <zz> F7`
  (device 7F = all), program 0, one key per message. The pitch is xx semitones plus (yy*128+zz)/16384 of a semitone.
  Rationale: it is the standard message that tunes one key without a bend. Its step of 100/16384 cents is far inside 1 cent.
  Alternatives: a bulk tuning dump (it changes all keys at once and breaks other notes); MPE (it needs zones and a synth set up
  for it). Both rejected.
- Decision: compensate for the channel's bend at the note's start (target = key*100 + shift - bend cents) and refuse a channel
  whose bend changes during the note. Rationale: a key-tuned note on a bending channel would otherwise sound at shift plus bend.
- Decision: restore the key (xx = key, yy = zz = 0) right after the note-off. Rationale: later notes of the key on that channel
  are bend-tuned and need the plain key.
- Decision: RPN 0x0003 = 0 (tuning program select) at tick 0 on each channel that carries key tuning. Rationale: this makes the
  real-time changes apply to the channel's active program.
- Synths that ignore the messages play the note as today. The report still says it was key-tuned (spec Assumptions).
- Goldens: songs without a tuning record never reach this code. Tuned songs whose notes all find a channel get no key tuning.
  No committed hash holds a tuned song with more voices than channels (T001 re-checks this).
