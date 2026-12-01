# Data model: MG-418 Zoom and pan

View state only.

- **Zoom ladder**: ascending exact rationals px/tick: for e = -20..4, 2^e then 1.5 x 2^e (up to 16 px per tick); all within MG-408 bounds (num <= 65536, den <= 2^24).
- **Row ladder**: 2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 20, 24, 28, 32, 40, 48, 56, 64.
- **WheelNavigator**: accumulators accZoomH, accZoomV (angle units), accScrollX, accScrollY (angle units x pixels); 120 units = 1 notch.
- **NoteBounds**: empty flag, tick range [begin, end), low and high pitch.
- **Viewport** (MG-408): scrollX/Y, rowHeight, zoom; invariants: clampScroll after every operation.
