# Data model: MG-1620

- **Song view** (MG-404, unchanged): canonical JSON text, at most 4096 bytes and 256 hidden tracks, stored per branch scope in the
  workspace's view_preferences table or, for untitled and classic songs, in the studio settings. Never a version, event or decision.
