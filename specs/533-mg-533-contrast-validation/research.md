# Research: MG-533 Contrast validation

## Decision 1: Audit the live palette, not only the tokens
- **Decision**: Measure the colours the studio window holds after a theme is applied.
- **Rationale**: The tokens pass their checker, but the studio did not use them; only the live palette is what people see.
- **Alternatives**: Token check only (rejected: misses the studio's own values).

## Decision 2: Targets and rounding
- **Decision**: 4.5:1 for normal text (S692, SC 1.4.3), 3:1 for focus, selection and boundaries (S389, SC 1.4.11), unrounded.
- **Rationale**: SC 1.4.3 states the ratios are thresholds and must not be rounded up.
- **Alternatives**: High-contrast-only thresholds (7:1) everywhere (rejected: MG-312 sets those for the HC theme tokens; the studio audit keeps the WCAG targets as minimums).

## Decision 3: Highlight role carries the focus token
- **Decision**: Highlight = focus, HighlightedText = textOnAccent.
- **Rationale**: MG-528 draws the canvases' focus outline with Highlight; the pale selection token would make focus nearly invisible.

## Sources
- S692 Understanding SC 1.4.3 Contrast (Minimum), W3C (new).
- S389 Understanding SC 1.4.11 Non-text Contrast; S395 Windows contrast themes (reused).

## Baseline palette (replaced by MG-533)

`MainWindow::applyTheme` before MG-533 (commit 34fe5d0a, `src/gui/mainwindow.cpp` lines 659-672), kept here as the
record the MG-308 contrast rows C01-C07 and C13 cite:

```cpp
void MainWindow::applyTheme(const QString& name) {
    QPalette p = QStyleFactory::create("Fusion") ? QStyleFactory::create("Fusion")->standardPalette() : QApplication::palette();
    if (name == "dark") {
        p.setColor(QPalette::Window, QColor(37, 37, 38)); p.setColor(QPalette::WindowText, Qt::white);
        p.setColor(QPalette::Base, QColor(30, 30, 30)); p.setColor(QPalette::Text, Qt::white);
        p.setColor(QPalette::Button, QColor(53, 53, 53)); p.setColor(QPalette::ButtonText, Qt::white);
        p.setColor(QPalette::Highlight, QColor(42, 130, 218)); p.setColor(QPalette::HighlightedText, Qt::black);
    } else if (name == "high-contrast") {
        p.setColor(QPalette::Window, Qt::black); p.setColor(QPalette::WindowText, Qt::white);
        p.setColor(QPalette::Base, Qt::black); p.setColor(QPalette::Text, Qt::yellow);
        p.setColor(QPalette::Button, Qt::black); p.setColor(QPalette::ButtonText, Qt::white);
        p.setColor(QPalette::Highlight, Qt::cyan); p.setColor(QPalette::HighlightedText, Qt::black);
        p.setColor(QPalette::Mid, Qt::white);
    }
```

The light theme was the Fusion default palette; the dark and high-contrast themes set only the roles above, which is
why the MG-533 red-phase audit found alternate rows, placeholder text and links at light-theme values.
