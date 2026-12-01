# MG-429 speckit-analyze report (2026-12-01, read-only pass)

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| U1 | Underspecification | MEDIUM | FR-003 "On" vs software renderer | Whether "On" may use a software GL renderer was only in the plan | Plan rule kept: On skips only the software_renderer rule (explicit opt-in); remote/no_context/gl_too_old/context_lost still refuse; T003 asserts it |
| F1 | Inconsistency | LOW | SC-002 "pixel-wise" vs clarification tolerance | Spec text says "within a documented tolerance"; clarification gives the numbers | Consistent; T007 uses the clarification numbers |
| C1 | Coverage | MEDIUM | Offscreen CTest platform has no GL context | Accelerated path cannot be exercised in CTest offscreen | Command-log equality is exercised by the tee through the GL surface's paint routine in a QImage; real GL image comparison runs in the native benchmark/evidence run and is reported "not available" in CTest |
| D1 | Dependency | LOW | T002 optional modules on CI | VS 2022 CI kit may lack OpenGLWidgets | find_package QUIET; module_unavailable path tested |

Coverage: FR-001 T008/T009; FR-002 T005/T006; FR-003 T003/T005/T007; FR-004 T006/T007; FR-005 T007; FR-006 T006/T007;
FR-007 T006/T010; NFR-001 T005; NFR-002 T008/T009; NFR-003 T002/T010. SC-001 T003/T007; SC-002 T007; SC-003 T009; SC-004 T007.
Constitution: no conflicts; honest-claims rule enforced by default Off and recorded measurements only.
Metrics: 10 FR/NFR, 10 tasks, 100% coverage, 0 critical, 0 high, 1 ambiguity, 0 duplications.

# MG-429 speckit-converge (2026-12-01)

Checked FR-001..FR-007, NFR-001..NFR-003, SC-001..SC-004 and edge cases against src/pianoroll/backend_select.cpp,
src/gui/pianoroll_accel.*, src/gui/pianoroll_raster.* and tests/tools/roll_render_bench.cpp. Two findings appended:
T011 (SC-004 overlay survival asserted; done) and T012 (OPEN): the GL path's image differs from raster beyond the
clarified 2% tolerance on this host's llvmpipe software OpenGL (4.2% / 12.7%); the command stream is identical and hits
are identical, but pixel equivalence is not demonstrated. Needs investigation and a hardware-GPU host (owner).
Hardware GPU measurement and a deliberate owner remote desktop check remain owner-pending (real-validation.md).
