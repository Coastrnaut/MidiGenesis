# /speckit-converge MG-470 (2026-12-01)

Pass 1: converged (no findings). Checked FR-001..FR-007, SC-001..SC-004, US1..US3, the five clarifications (whole-song
span, marker placement and stacking, no-track scopes, default session, unresolved clicks leave the selection unchanged),
plan decisions (separate strip sharing the timeline viewport and header; one geometry for drawing and hit testing;
MG-435 exact bar selection), constitution II, VI, VII.
Known limits (documented): task bars narrower than 24 px at far zoom-out are reached by keyboard; the strip follows the
view's `viewportChanged` (person scroll/zoom), its own resize and song changes - a host that changes the view's
viewport programmatically should call `update()`; not docked in the Studio 2.0 shell.
Test fix during implementation: the GUI test first destroyed the shared selection before the views that subscribe to
it (heap corruption at exit); the test now declares the selection first. No product code change was needed.
Release/core logs: build-release.log, ctest-release-targeted.log, core-build-release.log, ctest-core-release.log.
