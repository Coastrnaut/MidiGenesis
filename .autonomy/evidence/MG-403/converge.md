# /speckit-converge MG-403 (2026-12-01)

Pass 1 findings (appended as Phase 7):

| ID | Gap | Severity | Source | Evidence | Task |
|---|---|---|---|---|---|
| F1 | partial | MEDIUM | FR-003 | Follow system theme re-read the system only on the colour-scheme hint; a Windows high-contrast switch need not change it | T016 (MainWindow::changeEvent on QEvent::ThemeChange; test sends the event) |

Pass 2: converged. Checked FR-001..FR-007, SC-001..SC-005, US1..US3, plan decisions (core theme and icons, embedded
icons, icon engine, application palette, shell canvases, header icon, artwork check), constitution II, V, VI, VII.

Found while running the regression set (fixed in this feature, recorded in MG-402's spec and docs): with the token theme
applied at start the shell's own minimum width rose above 800, so MG-402's 800x360 automatic-fold threshold could no
longer act; it is now 960x420 (core.shell_responsive tables updated), and the splitter restore test compares the strip
and lanes exactly and the stretch part within 16 px.
