# Research: MG-500 A/B playback

- Decision: identical gains for A and B (same volume, pan, trims) rather than per-side loudness normalization.
  Rationale: S883 (ITU-R BS.1770, programme loudness and true-peak measurement) exists to measure level; matching by
  measurement would change B's level whenever its notes change, hiding a real difference. Identical settings keep the
  comparison fair while preserving note-driven level differences. Alternative: loudness-normalize each side (rejected,
  recorded as a possible later option with explicit labelling). Registered S038 (ITU-R BS.1116) is reused as the
  general context for careful comparison of small differences.
- Decision: switch at a transport boundary (stop, load, seek, play). Rationale: the MG-512 single owner and S480
  (QAudioSink stop releases buffers) mean nothing of the old side can keep playing. Alternative: crossfade (rejected:
  two sounds at once; not one sound source).
- Decision: external output switch sends the safe reset first (registered S151, S604). Alternative: rely on device
  note-offs only (rejected: stuck notes possible).
