# Research: MG-418 Zoom and pan

Full notes: docs/round3/research/zoom-and-pan.md. Sources: S564, S565 (new); S428 (Qt High DPI, existing) background.

## Decision 1: Modifier mapping

- Decision: plain wheel vertical scroll, Shift horizontal, Ctrl time zoom, Alt row zoom; Z fit selection, X fit
  song, Page Up/Down octave (S564).
- Rationale: matches a documented DAW convention, so habits transfer; keyboard equivalents exist for every action.
- Alternatives: Ctrl for vertical zoom; zoom buttons only.

## Decision 2: Exact ladders and anchored zoom

- Decision: fixed rational zoom ladder and integer row ladder; anchored via MG-408 zoomedAt.
- Rationale: every level is exact, so the anchor invariant and pan round trips can be proven with integers.
- Alternatives: continuous multiplicative zoom (floating drift, no exact round trip).

## Decision 3: Wheel accumulation and DPI

- Decision: accumulate angleDelta per action (S565); floor fractional logical positions; tests at Qt scale factors.
- Rationale: high-resolution wheels and fractional positions at 125%/150% scale must give the same result as notched
  wheels at 100%; Qt reports logical coordinates (S428).
- Alternatives: per-event action (drift on fine wheels); rounding positions (anchor can move to the next pixel).
