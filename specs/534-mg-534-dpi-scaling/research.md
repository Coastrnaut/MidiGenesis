# Research: MG-534 DPI scaling

## Decision 1: Toolkit scale factor per run
- **Decision**: `QT_SCALE_FACTOR` 1, 1.25, 1.5, 2, one CTest registration each, asserting the resulting device pixel ratio.
- **Rationale**: Windows per-monitor DPI awareness (S693) means the application lays itself out in logical units and paints at the device ratio; Qt does this for widgets (S428). The scale factor reproduces the same mapping without a monitor.
- **Alternatives**: Real monitors at each setting (owner-pending); changing the scale inside one process (not supported after startup).

## Decision 2: Font changes as a larger application font
- **Decision**: 1.5x application font at 100% and 200%.
- **Rationale**: Windows "Make text bigger" scales text only (100%..225%, S694); a larger application font reproduces the layout pressure.
- **Alternatives**: Reading the Windows text-scale setting (not available on the offscreen platform).

## Decision 3: Clipping = below minimum size hint or text wider than label
- **Rationale**: Qt layouts never shrink a widget below its minimum size hint unless the window is too small; a finding therefore means a fixed size or a too-small container.

## Sources
- S693 Microsoft Learn, High DPI Desktop Application Development on Windows (new).
- S694 Microsoft Learn, Text scaling (Windows apps) (new).
- S428 Qt High DPI; S424 Qt coordinate system (reused).
