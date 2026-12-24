# Outside converge: MG-2329

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome gaps (8)

The feature is not implemented at fc642405e1. No `--no-gl` or `--smoke-roll` switch in src/gui/main.cpp (smoke modes at
:24-32 are --smoke-test, --smoke-offer-pending, --smoke-window only); no `RenderProbe::glTurnedOff` or `gl_turned_off`
reason (include/midigenesis/pianoroll/backend_select.h, src/pianoroll/backend_select.cpp:50); `probeRendering`
(src/gui/pianoroll_accel.cpp:44) and `applyRenderDecision` (src/gui/pianoroll_raster.cpp:260) are unchanged; no
src/gui/roll_smoke.h/.cpp; `kLaunch` (tools/repo_check/checks/check_package.cpp:75) has no `--smoke-roll --no-gl` start;
`backlog.r8_056.ac01` is not registered. Every task box is `[ ]`.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 --no-gl turns OpenGL off, no context | not reached: no switch in main.cpp | backlog.r8_056.ac01 not registered | - | yes: missing |
| FR-002 reason "OpenGL turned off at start" | not reached: no gl_turned_off in backend_select.cpp | none; core.pianoroll_backend (tier_gate, Passed) has no such case | "OpenGL turned off at start" absent | yes: missing |
| FR-003 --smoke-roll check, exit 0 only on a drawn software frame | not reached: no runRollSmoke | none | "piano roll: <path> (<reason>), frames <n>, contexts <k>" absent | yes: missing |
| FR-004 packaged-start check runs the roll start | `mg_repo_check check-package` check_package.cpp:75 kLaunch lacks the entry | backlog.cap_0270.ac05_packaged_start_smoke; tier_gate,windows_only; Passed (without the new start) | - | yes: missing |
| FR-005 starts without the switch unchanged | n/a: nothing changed, trivially met | test_layered_roll_accel; tier_gate; Passed; test_render_fallback; tier_gate; Passed | - | no |
| FR-006 planted faults fail the test | n/a (test) | no test | - | yes: missing |
| SC-001 launch plan lists the roll start, check passes | as FR-004 | as FR-004 | - | yes: missing |
| SC-002 0 OpenGL contexts with the switch | as FR-001 | none (no probeContextAttempts counter) | - | yes: missing |
| SC-003 each planted fault fails | as FR-006 | none | - | yes: missing |

## Gaps

1. Nothing of T002-T011 is in the code: no `--no-gl`, no `--smoke-roll`, no `gl_turned_off` reason, no launch-plan entry,
   no `backlog.r8_056.ac01`. MG-123's packaged piano-roll start without OpenGL is still unproven.
