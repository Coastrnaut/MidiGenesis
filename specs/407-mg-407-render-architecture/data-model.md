# Data Model: MG-407 Render architecture

Namespace `mg::roll`. All types Qt-free. None are persisted.

| Entity | Fields | Rules |
|---|---|---|
| NoteItem | noteId (StableId), trackId (StableId), start (Tick), duration (Tick), pitch (int), velocity (int), locked (bool: note or track locked) | duration > 0; pitch 0..127; built from `Track::notes`; noteId unique in scene |
| TickRange | begin, end (Tick) | half-open; empty when end <= begin |
| PitchRange | low, high (int) | inclusive; clamped to 0..127 |
| IntervalIndex | items sorted (start, pitch, noteId); blockMaxEnd per 64 items; maxDuration | query exact; reports examined count |
| TrackItems | trackId, trackLocked, items, index | one per `Composition::tracks` entry, song order |
| Scene | tracks (vector<TrackItems>), noteCount, rejected (invalid notes skipped) | build fails `pianoroll.duplicate_note_id`, `pianoroll.duplicate_track_id`, `pianoroll.too_many_notes` (> 2,000,000) |
| Zoom | num, den (int64) | pixels per tick = num/den; validated in MG-408 |
| Viewport | width, height (int), scrollX, scrollY (int64 absolute pixels), rowHeight (int), zoom | mapping in contracts; exact inverse in MG-408 |
| LayerView | trackId, visible, editable | MG-409 derives it from the layer model |
| LayerOrder | layers back-to-front (vector<LayerView>), active (StableId, 0 = none) | `LayerOrder::fromScene` default: all visible+editable, song order, first track active |
| HitResult | top (HitCandidate), candidates (front-to-back) | HitCandidate = noteId, trackId, part (None/Body/ResizeEnd), editable |
| DrawStyle | fill, outline (Rgba), pattern (Solid/Diagonal/Dots/CrossHatch), outline kind (None/Thin/Thick/Dashed) | equality defines style identity |
| DrawList | styles, batches (layer, kind, styleIndex, rect/line/text commands) | deterministic; `digest()` canonical text |
| RenderTheme | background, rowAlt, gridBar, gridBeat, text, selection (Rgba); trackColor callback; ghostAlpha | MG-410 supplies a token-based theme |

State: a Scene is created by `Scene::build` and never changes; a song change creates a new Scene.
