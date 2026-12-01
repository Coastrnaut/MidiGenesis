# Contract: MG-534 clip scan (`src/gui/clip_scan.h`) and DPI test registrations

```cpp
namespace mg::gui {
struct ClipFinding { QString path; QSize actual, needed; QString reason; };
QList<ClipFinding> clipFindings(QWidget* root);  // visible controls only; scroll-area contents skipped
}
```

CTest: `test_dpi_scaling_100`, `_125`, `_150`, `_200` run the same executable with `QT_SCALE_FACTOR` = 1, 1.25, 1.5, 2
(plus the usual offscreen environment), RUN_SERIAL. Each run prints `[scale <f>] dpr=<r> controls=<n> findings=<k>`
and the hit-probe results.
