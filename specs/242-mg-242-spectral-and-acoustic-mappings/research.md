# Research: MG-242 Spectral and acoustic mappings

All computations are original implementations of published, idealised physics; no recording, audio analysis,
corpus or listening is used. New sources were located and their bibliographic records verified on 2026-11-30 via the
Crossref API (claims limited to title, venue and standard attribution of the stated formulas; no article or book text
was read or reproduced). Added to the register as S112-S113.

## Sources (register; feature map MG-242: S055, S057, S112, S113)

| Id | Source | Used for |
|---|---|---|
| S055 | Voss and Clarke (1975) (existing) | context only: spectral descriptions of musical signals; not used for a parameter |
| S057 | Pearson (1993) (existing) | context only: fixed evaluation order and quantisation before musical mapping (same discipline applied here) |
| S112 | H. Fletcher (1964), J. Acoust. Soc. Am. 36(1):203-209, DOI 10.1121/1.1918933 | stiff-string partials f_n = n f0 sqrt(1 + B n^2) |
| S113 | N. H. Fletcher, T. D. Rossing (1998), The Physics of Musical Instruments, 2nd ed., Springer, DOI 10.1007/978-0-387-21603-4 | ideal fixed-fixed string modes sin(n pi x / L), harmonic series, beats of two close tones |

Equal temperament with A4 = 440 Hz (f = 440 x 2^((m - 69) / 12)) is the tuning convention already used by the
project's MIDI layer; it is a definition, not a claim.

## Decisions

1. **Controlled quantization.** Decision: nearest equal-tempered note, exact halves up; partials admitted only within
   30 cents. Rationale: rounding alone bounds error by 50 cents; the 30-cent cap makes the mapping selective and the
   bound testable. Alternatives: pitch bend for microtones (rejected: non-goal, changes export), scale snapping
   (rejected: would destroy the partial identity).
2. **Partial ranking** by an ideal 1/n amplitude envelope (strongest first) with velocity proportional to amplitude.
   Alternative: ranking by quantization error (rejected: not an acoustic ranking).
3. **Inharmonic mapping** with the stiff-string formula and three original stiffness values {0.0004, 0.0008, 0.0016}
   (chosen so the stretch is visible within 64 partials; not measured from any instrument).
4. **Modal contour**: ideal string mode shape sampled at slot centres, standing-wave time factor with an 8-bar period
   and half-bar phase offset (no zero-amplitude bar); displacement rounded to scale positions.
5. **Interference rhythm**: superposition of two pulse trains with coprime periods (original pair fixture); the union
   repeats every lcm(a, b) half beats; coincidences accented.
6. **Beat accents**: envelope |cos(pi delta-f t)| of two equal-amplitude sinusoids (sum-to-product identity);
   detuning fixture {3, 5, 8} cents, initial phase {0, 1/4, 1/2, 3/4}.
7. **Comparators**: `harmonic_series_melody`, `shepard_ascent`, `rg_cross_rhythm`, `polyrhythm_layers`,
   `fourier_contour`, `contour_wave`.

## Musically meaningful vs arbitrary (honest assessment)

| Strategy | Meaningful aspect | Arbitrary choices |
|---|---|---|
| Partial ranking | lines built from the chord root's harmonic series, strongest partials first, louder | 1/n envelope; 30-cent cap; prefix length 3-8 |
| Inharmonic partials | stretched (sharp) upper partials of a stiff string replace the harmonic ones | stiffness values; sweep order |
| Modal contour | contour follows a standing-wave shape whose sign alternates over bars | 8-bar period; mode numbers 1-3 |
| Interference rhythm | resultant rhythm of two pulse trains with accented coincidences | period pairs; pitch-class roles |
| Beat accents | dynamics follow the beating envelope of a detuned unison at the actual tempo | detuning and phase values |

No aesthetic or perceptual claim is made; no listening evaluation was run.

## Provenance and licence

Original implementation, MIT; formulas implemented independently from their standard statements; nothing copied.
