# Research: MG-234 Bass interaction

Concepts only; no transcribed bass line, method-book exercise, recording or artist style is used or imitated.

## Sources (register `docs/research/source-register.md`, feature map row MG-234: S002, S025)

- **S002** Huron (2001), *Tone and Voice* (abstract). Used for: the voice-independence principle behind contrary
  motion between outer voices (pitch-motion independence supports perceiving two separate parts). Limitation: Western
  practice; the article derives rules for polyphony, it does not prescribe bass lines. No numeric claim is used.
- **S025** Janata, Tomic & Haberman (2012) (abstract). Used for: motivation only - groove relates to sensorimotor
  coupling with the pulse; the anticipations and off-beat fills are pulse-referenced syncopations. Limitation:
  correlational study on commercial excerpts; no claim that these strategies increase groove ratings is made.
- General practice concepts (no specific text relied on): anticipation of a chord change tied over the barline,
  chromatic approach notes leading into a chord root in walking lines, pedal point, delayed resolution to the root,
  call and response between instruments.

## Decisions

1. **Guide lead** (Decision): the contrary bass needs a lead but the strategy input carries only the context; a
   documented deterministic guide lead is used and a direct interface takes any lead. Rationale: testable and honest;
   alternative (reading another track) rejected - the registry interface has no track access and MG-234 must not
   modify other tracks.
2. **Half-beat grid** for all onsets; the beat is the time-map beat (eighth in 6/8). Alternative: dotted-quarter pulse
   in 6/8 - rejected for uniform checks; documented as a limitation.
3. **Register span >= 15** so every pitch class fits inside [low + 2, high - 2].
4. **Two-note chromatic approach** (T -/+ 2, T -/+ 1) distinguishes the walk from the existing `bass_walking`, which
   uses a single approach tone.
5. **Exact properties** per strategy so each fails for comparable existing strategies (matrix test).

Alternatives considered: extending `generateBass` styles (rejected: frozen fingerprints and no per-strategy
contract); stochastic search for contrary motion (rejected: a greedy nearest-tone rule is exact and bounded).

## Provenance and licence

Original implementation, MIT; no code, data or notation consulted or copied.
