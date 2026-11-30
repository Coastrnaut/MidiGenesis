# MG-294 separate real validation: status

| Check | Kind | Status |
|---|---|---|
| License review of FluidSynth 2.6.3 and FluidR3_GM | automated + recorded review (`docs/licenses/review-register.md` rows 14-15, `.autonomy/evidence/MG-098/real-fluidsynth/downloads.json`) | done |
| Real render through the installed FluidSynth with the approved SoundFont (non-silent, durations, hashes, determinism) | automated, real library | done (`real-fluidsynth/report.json`) |
| Same-instrument identity between preview and full render | automated, real library and mock/substitute | done (0 mismatches) |
| Audibility and sound quality of the renders | human listening | **PENDING (human-only; not claimed)** |
| Local speaker check (studio preview through the default output device) | human, on the owner's machine | **PENDING (human-only; not claimed)** |

Suggested human procedure: in the studio set the library/SoundFont paths, record the approval, Apply, open a
generated piece, preview each track and play the whole piece; note device, volume, whether each track's
instrument is recognisable and matches the export WAV. For render comparisons use a reference-based listening
design (S037/S038) rather than self-assessment.
