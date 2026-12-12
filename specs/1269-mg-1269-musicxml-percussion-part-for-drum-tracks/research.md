# Research: MusicXML percussion part

## R1 Notation of drum hits
- Decision: `<unpitched>` notes with `display-step`/`display-octave`, linked to a `score-instrument` by `<instrument id>`,
  percussion clef (`<clef><sign>percussion</sign></clef>`), `midi-unpitched` for playback.
- Rationale: this is MusicXML 4.0's model for unpitched percussion; notation programs import it as a drum staff and play
  the right sound.
- Alternatives: pitched notes on a treble staff (wrong reading); a five-line drum map per program (not portable).

## R2 Staff places
- Decision: common drum-set placement: kick F4 (35, 36), snare C5 (38, 40; side stick 37 and clap 39 with x heads),
  floor toms A4 (41, 43), low/mid toms D5 (45, 47), high toms E5 (48, 50), pedal hi-hat D4 x (44), hi-hat G5 x (42; 46
  open with circle-x), ride F5 x (51, 59; bell 53 diamond), crash/china/splash A5 x (49, 52, 55, 57); every other key E4
  normal head.
- Rationale: the widely used percussive-arts drum key; readable without a legend.

## R3 Key signature
- Decision: none (percussion staves carry no key); later key changes are not written in percussion parts.
