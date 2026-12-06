# Research: MG-884

## R1 Probe of the seven failures (2026-12-06)

A temporary instrumented build of `r6_mt_engines_check` printed every base/moved note pair of the failing cases
(the instrumented source was restored; nothing committed). Per engine and shift (base count, moved count, moved
requested range, what matched):

| engine | k | counts | timing | velocity | pitch | pitch range | tightest kind |
|---|---|---|---|---|---|---|---|
| bi_contrary_to_lead | -5 | 32/32 | same | same | not pc-equal | 31..55 in moved [23, 55] | grid_range (moved range) |
| ii_guitar_voicing | +3, -5 | 102/96, 102/112 | differs | 80 | re-voiced | 55..76 in [40, 76] | voicing [40, 76] |
| ii_string_divisi | +3, -5 | 68/68 | same | same | not pc-equal | 56..77 in [55, 103] | grid_range (fixed [55, 103]) |
| riser_build | -5 | 24/24 | same | same | k mod 12, octave 0 or +1 | 69..86 | pitch_class (1 octave) |
| sa_beat_accents | +3, -5 | 64/64 | same | 31..120 | exact | exact | velocity [30, 120] |
| vl_register_aware | +3, -5 | 32/32 | same | same | not pc-equal | in moved range | grid_range (moved range) |
| xenakis_sieve | +3, -5 | 64/64 | same | same | not pc-equal | in moved range | grid_range (moved range) |

(bi_contrary_to_lead and riser_build hold exactly at +3; the bound is checked on every applied case anyway.)

## R2 Reasons (source)

- bi_contrary_to_lead: the hidden guide lead uses a fixed register 67..84 starting at 72 or above
  (src/generators/bass_interaction.cpp, guideLead); contrary motion against it depends on absolute pitch.
- ii_guitar_voicing: fingerable voicings on standard tuning within fixed range [40, 76] (instrumentRange,
  guitarVoicings in src/generators/instrument_idioms.cpp); the chord shape changes with the key.
- ii_string_divisi: fixed instrument range [55, 103] (instrumentRange).
- riser_build: the riser transition ignores the requested range and uses a fixed register (src/generators/catalog.cpp,
  generateTransition "riser").
- sa_beat_accents: velocity 30 + round(90 * |cos(pi * phi)|), phi advanced by the beat frequency of absolute
  frequencies (src/generators/spectral_mappings.cpp); range [30, 120].
- vl_register_aware: absolute low-interval limit at MIDI 52 (src/generators/voice_leading.cpp, kLowIntervalPitch).
- xenakis_sieve: absolute residue classes p % 3 == 1 || p % 4 == 2 || p % 5 == 0 (src/generators/catalog.cpp).

Decision: exemption route for all seven (spec Assumptions). Rationale: each dependence on absolute pitch is the
engine's design. Alternative (engine fixes) rejected: changes outputs and goldens for no musical gain; a later MG id
may move bi_contrary_to_lead's guide with the requested range.

## R3 Recording format

Decision: optional `exemption` object on the verdict row, emitted only when set. Rationale: other rows and other suites
stay byte-identical (FR-005, FR-007). Alternative: a new verdict value `exempt`: rejected (clarification Q1, honest
record).
