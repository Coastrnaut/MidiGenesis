# Research: MG-2587

## R1 AC-1 route
Decision: a free `announceTo` shared with AlertCenter, raised from the start screen's line. Rationale: one announcement path; the dialog's own label is the natural source. Alternative: `MainWindow::alertCenter()->post(Provider, ...)` (rejected: the source would be the main window behind a modal dialog, and its repeat guard drops a second identical failure).

## R2 AC-2 on Windows
The toolkit emits `activated` on Return in item views on Windows and Linux; macOS needs MAC-RUN-011's filter. The test is meaningful on every platform: it fails for a view that swallows Enter, and on macos-ci it fails if a call site loses its filter.

## R3 AC-4 measurement
Decision: share `renderedTextContrast` through a test header rather than copy it. Alternative: register backlog.r8_314.ac04 as an alias of test_contrast_audit's slot (rejected: that slot checks many controls and does not name Cancel's planted failure).
