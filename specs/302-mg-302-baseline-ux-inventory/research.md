# Research: MG-302 Baseline UX inventory

Sources S300..S302 (docs/research/sources.json); notes in docs/round3/research/mg-302-baseline-ux-inventory.md.

## R1 Live enumeration vs source parsing
- Decision: enumerate the live widget tree of the constructed `MainWindow` (C++), source-scan only for dialogs that cannot be opened headlessly.
- Rationale: menus/docks/controls are built at runtime (lambdas, conditional Library dock); parsing C++ would miss runtime structure.
- Alternatives: regex over `mainwindow.cpp` (fragile, misses panel controls); UI Automation over a running process (needs desktop session, not CI-safe).

## R2 Screenshot method
- Decision: `QWidget::grab()` (S300: renders the widget and its children into a pixmap) on the main window and each dock's content widget; run once with `QT_QPA_PLATFORM=offscreen` and once with `windows` (S301: `-platform`/`QT_QPA_PLATFORM` select the QPA plugin), window never shown.
- Rationale: deterministic, no desktop interaction, works in CTest; each image labelled with the plugin actually reported by `QGuiApplication::platformName()`.
- Alternatives: `QScreen::grabWindow` (captures desktop pixels, needs a visible window, could capture other apps; rejected for privacy).
- Limitation: grab of a never-shown window uses the style/fonts but no window decorations; this is stated in each label.

## R3 Shortcut text
- Decision: record `QKeySequence::toString(PortableText)` plus the Windows native text (S302: PortableText is meant for files; standard keys are platform dependent).
- Rationale: deterministic text across locales for drift; native text shows what a Windows user sees.

## R4 Identifiers for unnamed controls
- Decision: see spec clarification (type + normalized text, else type#n in depth-first order).
- Rationale: stable for unchanged layouts; changes are exactly drift worth reviewing.

## R5 Accessible-name gaps
- Decision: flag controls whose `accessibleName` is empty and that have no visible text (S300: accessibleName is what assistive technologies announce, empty by default; important for controls without text).

## R6 Deviation recorded at convergence (plan R2)
- Observed: `offscreen` captures on this Windows host render text as empty boxes (no system font database for the offscreen plugin), so they are unreadable.
- Decision: committed captures default to the `windows` platform (window still never shown on the desktop); `--platforms windows,offscreen` remains available. The structural inventory and drift test still use `offscreen`.
