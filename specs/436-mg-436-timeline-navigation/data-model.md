# Data model: MG-436 Timeline navigation

| Entity | Fields | Rules |
|---|---|---|
| FitResult | viewport, fits (bool) | usable W = width - 2 x kNavMargin (8 px, at least 1); zoom = W/T reduced (T = span ticks, at least 1); den > 2^24 -> den = 2^24, num = max(1, floor(W x 2^24 / T)), fits = (absX(T) <= W); scrollX = absX(begin) - kNavMargin |
| Zoom step | in: den even & > 1 -> den/2 else num x 2; out: num even & > 1 -> num/2 else den x 2 | refused (unchanged, atLimit) beyond num <= 65,536, den <= 2^24; anchored with zoomedAt(z, anchorX) |
| Scroll extent | [min, max] | min = -kNavMargin; max = max(min, absX(endTick) - width + kNavMargin) |
| Overview | width, height, zoom, scrollX = -kStripMargin(2), window PixelRect | zoom = fitZoom(endTick or one bar, width - 4); window.x = strip x of main visible begin; window.w = max(2, strip x(visible end) - window.x) |
| SharedPlayhead | tick, follow, serial, listeners | setTick clamps to >= 0; notify once per change; setFollow same |
| Follow | page when xOfTick(t) < 0 or >= width: scrollX = absX(t) - width / 10 | then clampToSong |

Empty song: endTick treated as one bar of the song's first meter.
