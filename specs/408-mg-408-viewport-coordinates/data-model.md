# Data Model: MG-408 Viewport coordinates

Namespace `mg::roll`, Qt-free, not persisted.

| Entity | Fields | Rules |
|---|---|---|
| Zoom | num, den (int64) | 1 <= num <= 65,536; 1 <= den <= 16,777,216; pixels per tick = num/den |
| Viewport | width, height, scrollX, scrollY, rowHeight, zoom | width, height in 0..16,384; rowHeight 1..256; scrollX in [-16,384, absX(2^40)]; scrollY in [-16,384, 128 x rowHeight] |
| Pixel span | TickRange [firstTickAtX(x), firstTickAtX(x+1)) | empty when zoomed in past one tick per pixel |
| GridLine | kind (Bar, Beat), bar (int), tick, x (int64) | bar line tick = TimeMap::barToTick(bar); 0 <= x < width |
| GridLines | lines, barsThinned, beatsOmitted, outOfRange | count <= width + 2 bars + width beats |

Errors (`Status`): `pianoroll.viewport_size`, `pianoroll.row_height`, `pianoroll.zoom_out_of_range`,
`pianoroll.scroll_out_of_range`.

Scene: notes with start < 0 or end > 2^40 are rejected (counted in `rejected()`).
