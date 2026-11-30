# Data model: MG-154

- **TrackStmt** (extended): `instrument?` (catalog name), `density?` (0..1), `overrides[]` (SectionOverride).
- **SectionOverride**: `section` id, `engine?`, `density?` 0..1, `params` id→number, `variation?` 0..1, `mute` (bool; JSON only `true`).
- **SectionStmt** (extended): `energyTo?` (0..1, requires `energy`).
- **ArrangementSection**: name, type, startBar, bars, startTick, endTick, startSeconds, endSeconds, energyStart?, energyEnd?, tension?, harmony?.
- **ArrangementTrack**: name, role, instrument, channel (1..16), program (0..127), engine, density?.
- **ArrangementCell**: track index, section index, engine, density?, params, variation?, muted, energyStart?, energyEnd?.
- **Arrangement**: sections, tracks, cells, endTick, endSeconds, barEnergy (per MGL bar from 1).
