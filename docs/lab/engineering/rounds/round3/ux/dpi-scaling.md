# Display scaling and text size (MG-534)

CTest runs `test_dpi_scaling` four times. Each run uses the toolkit scale factor on the offscreen platform at 100%,
125%, 150% or 200% (`test_dpi_scaling`, `_125`, `_150`, `_200`), and first checks that the window's device pixel
ratio equals the requested scale. Each run then checks the following:

- **No clipped critical controls**: the default layout is checked at the normal font and at a 1.5x application font,
  in a 1280x800 logical window (a 1920x1200 laptop at 150%), with every tabbed panel raised in turn.
  - A control fails when it is narrower or lower than its own minimum size hint.
  - A label that neither wraps nor elides fails when it is narrower than its text.
  - The window fails when its default layout needs more than 1280x800.
- **Hit tests and drawing positions**: clicks on the legacy piano roll, the piano key strip, and the arrangement
  timeline's markers and lane headers must select the item drawn there. The rendered pixel at the item's position,
  multiplied by the device pixel ratio, must show the item.

Result (2026-12-01): at all four scales and both font sizes, 407 controls were judged and 0 were clipped. The window
stays at 1280x800. Every hit probe selects the drawn item, and every pixel probe shows it. Logs are in
`.autonomy/evidence/MG-534/`.

What the first run found (red phase):
- The default layout's minimum height was 1,675 logical pixels at the normal font and 2,060 at 1.5x, so the window
  could not fit any common screen. The tall panels were Models (1,027 px), Provider studio (853), Composer workbench
  (606) and Composer session (588), each stacked in the right dock area.
  - Fix: every panel now sits in a frameless scroll area inside its dock. A panel never shrinks below its minimum
    size; it scrolls inside the dock instead.
  - Consequence: in the 1400x900 default window, some Composer workbench controls now start scrolled out of view.
    Before the fix they were "visible" only because the window was taller than the screen. The MG-314 usability
    baseline was re-recorded for this reason (`docs/lab/engineering/rounds/round3/ux/usability-baseline.*`).
- A tab bar's own scroll arrows, sized by the style, appeared as below their minimum size, and their shared name
  "Scroll Right" showed up as a duplicate in the MG-529 naming scan. They are now treated as parts of their tab bar,
  as spin-box arrows already were.

Limitations: the runs use toolkit scaling, not real monitors. Font hinting, moving the window between monitors of
different scale, changing the scale while the studio runs, and the real Windows "Make text bigger" setting are
owner-pending. The layered piano roll is not in the default layout; its hit tests are covered by its own module tests
(concurrent MG-530 work).
