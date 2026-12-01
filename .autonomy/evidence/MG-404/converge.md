# /speckit-converge MG-404 (2026-12-01)

Pass 1 findings (appended as Phase 7):

| ID | Gap | Severity | Source | Evidence | Task |
|---|---|---|---|---|---|
| F1 | partial | MEDIUM | spec Clarifications ("saved ... when another project is opened") | File > Open loaded the next .mgproj without storing the current song's pending (debounced) view | T013 (MainWindow::openProject stores the view first; the file test no longer saves explicitly) |

Pass 2: converged. Checked FR-001..FR-007, SC-001..SC-004, US1..US3, plan decisions (codec, store/service view
preferences, projectOpened, capture/apply/restore/save, legacy hash key), constitution II, V, VI, VII.
Known limit (documented): a failing view write (disk full, locked database) is shown as a status message; it is
exercised through the service refusals (limits, read-only) in core.shell_view_session, not by an induced I/O error.
