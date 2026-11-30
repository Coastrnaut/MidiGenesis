# Contract: ux_wireframes.py

- `python -I scripts/ux_wireframes.py render` writes docs/round3/ux/wireframes/*.svg and the generated section of docs/round3/ux/wireframes.md (between `<!-- wireframes:begin -->` and `<!-- wireframes:end -->`).
- `python -I scripts/ux_wireframes.py check [--root DIR]` exit 0 with last line `wireframes: 14 SVGs, N annotations, 0 defects`; exit 1 with `ERROR <class> <file>: <reason>` lines; classes: missing, size, label, header, callout, capability, keyword, font, colour, stale, doc.
- SVG conventions: `<title>` contains "Conceptual wireframe — not built UI"; a visible `<text id="conceptual-label">` with the same words; `<g class="callout" data-n="N">`; `<text class="annotation" data-n="N" data-capability="...">`; header items `<g class="header-item" data-item="...">`.
