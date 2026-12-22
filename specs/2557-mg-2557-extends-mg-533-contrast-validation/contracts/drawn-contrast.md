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
| backlog.r8_284.ac01 | paintedPages | 0 rows below 4.5 over every page and theme, rows > 0 per page |
| backlog.r8_284.ac01_planted | paintedPagesPlanted | planted faint label caught; MG-533 audit passes |
| backlog.r8_284.ac02 | focusSelectionReport | 0 indicator rows below 3:1; report file written |
| backlog.r8_284.ac02_planted | focusSelectionPlanted | planted focus-less control caught; MG-533 audit passes |
| backlog.r8_284.ac03 | tabBarLabels | 0 tab labels below 4.5, every tab bar, 3 themes, 2 schemes |
| backlog.r8_284.ac03_planted | tabBarLabelsPlanted | planted faint tab bar caught; MG-533 audit passes |
| backlog.r8_284.ac04 | composerTabsApprovals | labels >= 4.5, current tab marked, Approvals current |
| backlog.r8_284.ac04_planted | composerTabsUnmarkedPlanted | planted unmarked current tab caught; MG-533 audit passes |
| backlog.r8_284.ac05 | composerTabsBrief | unselected labels >= 4.5, Brief current |
| backlog.r8_284.ac05_planted | composerTabsFaintPlanted | planted faint unselected tabs caught; MG-533 audit passes |
