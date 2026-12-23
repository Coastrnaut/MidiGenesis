# Contract: revertVersion (core, Qt-free)

| Situation | Result |
|-----------|--------|
| later versions touched other tracks or bars | one new version; old change undone; later changes kept |
| later version touched a note the old version changed | `ws.revert.conflict`, 0 versions |
| old version changed tempo, key, sections, chords, motifs, title, seed, metadata, or added/removed a track | `ws.revert.unsupported_part`, 0 versions |
| first version, merge version, unknown or off-line version | `ws.revert.version`, 0 versions |
| old version changed a lock (track/note flag, region lock) | `ws.revert.unsupported_part` (locks), 0 versions |
| old version's song unchanged (plan-only change) | `ws.revert.nothing`, 0 versions |
| stale base token | `ws.service.stale`, 0 versions |
| a locked track/note or region lock would change | `ws.service.locked`, 0 versions |
| agent caller | `ws.service.not_permitted`, 0 versions |
