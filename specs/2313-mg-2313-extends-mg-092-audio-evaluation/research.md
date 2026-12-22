# Research: MG-2313

## R1 Silent threshold
- Decision: peak at or below -60 dBFS, or a track with no notes. Rationale: -60 dBFS is inaudible at normal monitoring
  and far above the -120 dBFS floor describe() reports for digital silence. Alternative: RMS threshold (rejected: a short
  quiet note has low RMS but is audible).

## R2 Rendering a track alone
- Decision: copy the song, set `muted = true` on every other track and `solo = false` everywhere, render with the
  caller's options and `respectMute = true`. Rationale: reuses the MG-092 renderer as is (same instrument set).

## R3 A/B matching
- Decision: RMS over all samples, gain = 10^((rmsQuiet - rmsLoud)/20) on the louder buffer only.
  Rationale: never raises a sample, so the match cannot clip. Alternative: match both to a target (rejected: may boost).
