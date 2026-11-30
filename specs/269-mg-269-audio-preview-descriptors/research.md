# Research: MG-269 Audio preview descriptors

## Existing code inspected

- `src/export/audio.cpp` (MG-092/097/100): original oscillator renderer (`render`), `encodeWav16`, `parseWav`
  (header only) and `describe` (RMS/peak/clipping on float samples, 100 ms loudness, a 5 ms onset heuristic).
  `describe` is kept unchanged (used by export/playback code); the new family defines its own documented
  windows on the exported 16-bit samples so an independent checker can reproduce it from a WAV file.
- No symbolic family measures the render: the 103 registered metrics read notes only.

| Requested | Closest existing | Decision |
|---|---|---|
| RMS | `audio::describe().rmsDbfs` (float, not registered) | `audio.rms_dbfs` on the 16-bit preview |
| crest factor | none | `audio.crest_factor_db` = mono peak / mono RMS |
| silence fraction | `texture.empty_beat_rate` (no sounding note on a beat) | `audio.silence_fraction`: 10 ms windows under -60 dBFS, includes release tails and quiet instruments |
| transient density | `audio::describe().onsetsSeconds` (unregistered); symbolic onset counts | `audio.transient_density`: energy rises per second |
| peak / clipping | `audio::describe()` (float) | `audio.peak_dbfs`, `audio.clipping_ratio` on 16-bit samples |
| spectral centroid | none | `audio.spectral_centroid_hz`, 1024-point Hann |

## Sources

- **Peeters, Giordano, Susini, Misdariis & McAdams 2011**, "The Timbre Toolbox: Extracting audio descriptors
  from musical signals", JASA 130(5) 2902-2916, DOI 10.1121/1.3642604 (Crossref record checked
  2026-11-30). Claim used: spectral centroid as the amplitude-weighted mean frequency of a short-time
  spectrum, RMS energy envelope and temporal descriptors as standard signal descriptors; timbre descriptors
  are computed on the signal and differ from score properties. Limitation: perceptual correlates
  (brightness) are reported in listening studies with real instruments; we make no perceptual claim.
- **Bello, Daudet, Abdallah, Duxbury, Davies & Sandler 2005**, "A tutorial on onset detection in music
  signals", IEEE TSAP 13(5) 1035-1047, DOI 10.1109/TSA.2005.851998 (Crossref checked). Claim used: energy-
  envelope based detection with thresholding and peak picking is the simplest family of onset detectors;
  it works for percussive onsets and fails for soft (slow-attack) onsets. Our rule is a fixed-threshold
  energy-rise detector; limitation documented (pads with 0.4 s attack produce no transient).
- **Harris 1978**, "On the use of windows for harmonic analysis with the discrete Fourier transform", Proc.
  IEEE 66(1) 51-83, DOI 10.1109/PROC.1978.10837 (Crossref checked). Claim used: Hann window definition and
  leakage trade-off; a periodic Hann window on a non-bin-centred sine smears energy, so the centroid of a
  pure tone is within a small tolerance of its frequency, not exact.
- **ITU-R BS.1770-5 (2023)**, loudness and true-peak measurement (official page checked). Cited for what we
  do NOT measure: our RMS/peak are sample-domain dBFS without K-weighting, gating or oversampled true peak,
  so they are not loudness (LUFS) or true-peak values.

Register note: these four sources are cited here; adding them to `docs/research/source-register.md` is
left to the lead's register pass (out of this feature's file scope to avoid conflicts with parallel tracks).

## What a rendered-audio descriptor can and cannot say

- Can: properties of this preview with this instrument set and mix (level, headroom, clipping, silence,
  energy onsets, spectral balance), deterministic for given notes and settings.
- Cannot: perceived loudness or brightness, quality, how the music would sound on real instruments or a
  different synth, mixing intent, or anything about the composition independent of the instruments.
  Instrument changes alone move timbral descriptors (fixture), so audio values must never be read as
  compositional evidence; the symbolic families remain the composition description.

## Decisions

- Describe the 16-bit export (exact recomputation), mono fold-down for level/onset/spectrum.
- Silence threshold -60 dBFS; transient rise +6 dB above -40 dBFS with 50 ms refractory; 10 ms windows.
- 1024-point frames at 22050 Hz (46 ms, 21.5 Hz bins), non-overlapping for cost; mean over non-silent frames.
- Preview rate 22050 Hz: halves the render cost; spectral content above 11025 Hz is not described (documented).
- Alternatives rejected: describing float buffers (not reproducible from the exported file); LUFS
  (would need K-weighting + gating and still not be perception of this synth); spectral flux onsets
  (more parameters; energy rule suffices for a preview statistic).

## Worked values (analytic PCM at 22050 Hz)

- Sine 1000 Hz amplitude 0.5, 1 s: RMS 20 log10(0.5/sqrt 2) = -9.031 dBFS, peak -6.021 dBFS, crest 3.010 dB,
  silence 0, clipping 0, centroid ~1000 Hz (+/- 2%).
- Same sine for 0.5 s then 0.5 s silence: silence fraction 0.5, RMS -12.04 dBFS.
- Square wave at +/-1.0 (16-bit +/-32767): clipping ratio 1, crest 0 dB.
- Unit clicks every 0.25 s in 2 s of silence: 8 transients, density 4 /s.
