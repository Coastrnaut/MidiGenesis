# Research: MG-501 Loop region audition

- Decision: lead-in and lead-out as whole bars around the selected bars, looping the whole window. Rationale: S884
  (Steinberg WaveLab, Pre-Roll and Post-Roll) - playback can begin a set time before a point or range start and continue
  a set time after its end, so the passage is heard in context. Bars (not seconds) keep the musical grid across tempo
  changes. Alternative: seconds-based pre/post roll (rejected: would cut bars at tempo changes); loop only the selected
  bars (rejected: no context).
- Decision: seconds from the transport's own tick conversion. Rationale: loop bounds then coincide with the playhead's
  bar lines (MG-525 found a rounding issue when conversions differ). Alternative: exact rational microseconds (kept for
  the oracle tolerance; not used for the transport bounds).
- Decision: no reload or re-render when looping. Rationale: the loaded material is the same; changing only the loop
  range keeps everything else identical (design decision without an external source; checked by render and load
  counters and the PCM fingerprint).
