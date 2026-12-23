# Contract: drawn contrast measure (Qt-free)

Header `include/midigenesis/pianoroll/drawn_contrast.h`, namespace `mg::roll`.

```cpp
struct PixelGrid { int width = 0, height = 0; std::vector<Rgba> px; Rgba at(int x, int y) const; };
struct DrawnLabel { Rgba face{}, text{}; double ratio = 1.0; bool measured = false; };
DrawnLabel drawnLabelContrast(const PixelGrid& g, int inset = 4);
struct IndicatorMeasure { int changed = 0, atTarget = 0; double medianRatio = 1.0; bool pass = false; };
IndicatorMeasure indicatorContrast(const PixelGrid& before, const PixelGrid& after, double target = 3.0);
struct TabMarkMeasure { double faceRatio = 1.0, rowCoverage = 0.0; bool marked = false; };
TabMarkMeasure currentTabMark(const PixelGrid& currentTab, Rgba unselectedFace, double target = 3.0);
Rgba dominantColour(const PixelGrid& g, int inset = 0);
```

Rules: ratios unrounded (`contrastRatio`); grids of different size give an IndicatorMeasure with pass false;
`drawnLabelContrast` on a grid under `2 * inset + 2` in either direction returns measured false.

# Contract: tests (product-facing names)

| Test | Slot(s) | Pass |
|------|---------|------|
| backlog.r8_284.ac01 | paintedPages | 0 rows below 4.5 over every page and theme, rows > 0 per page; each widget measured inside its own text area (check box and radio label rectangle, group box title, label contents) |
| backlog.r8_284.ac01_planted | paintedPagesPlanted | planted faint label, faint check box (beside its dark indicator) and faint group box title caught; MG-533 audit passes (review 2026-12-22) |
| backlog.r8_284.ac02 | focusSelectionReport | 0 indicator rows below 3:1; report file written |
| backlog.r8_284.ac02_planted | focusSelectionPlanted | a cue-less control in a window without the ring caught; MG-533 audit passes; the same control in the studio is ringed |
| backlog.r8_284.ac02_ring | focusRingHiddenFromAccessibility | the keyboard focus ring is not in the accessibility tree (focused button has 0 accessible children); planted: a plain overlay child is found (review 2026-12-22) |
| backlog.r8_284.ac03 | tabBarLabels | 0 tab labels below 4.5, every tab bar, 3 themes, 2 schemes |
| backlog.r8_284.ac03_planted | tabBarLabelsPlanted | planted faint tab bar caught; MG-533 audit passes |
| backlog.r8_284.ac04 | composerTabsApprovals | labels >= 4.5, current tab marked: AI composer at Professional (Run controls current) and the Review hub's Approvals views |
| backlog.r8_284.ac04_planted | composerTabsUnmarkedPlanted | a plain (passed-state) bar with the composer labels, every tab drawn alike, caught; MG-533 audit passes; the product bar is marked |
| backlog.r8_284.ac05 | composerTabsBrief | unselected labels >= 4.5, Brief current |
| backlog.r8_284.ac05_planted | composerTabsFaintPlanted | planted faint unselected tabs caught; MG-533 audit passes |

# Product additions (presentation only)

- `src/gui/marked_tabs.h/.cpp`: `MarkedTabWidget` / `MarkedTabBar` draw a 3 px line in the palette's highlight role at the
  current tab's page edge; used by the AI composer and AI providers docks.
- `src/gui/focus_ring.h/.cpp`: `FocusRing::install(root)` draws a 2 px frame in the focused control's highlight role
  while the window has seen keyboard navigation (`Qt::WA_KeyboardFocusChange`); installed by the main window. It is a
  `QFocusFrame`, which Qt leaves out of every widget's accessible children (no nameless child in the accessibility tree).
