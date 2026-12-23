# Converge: MG-3926 (joint branch, 2026-12-23)

Assessed by reading at 1a94018253 (big gate, the WAITING group, never built yet), the whole of
tests/gui/test_factory_claude_check.cpp included. No run yet: "shown by" names the tests the joint run must show green (T007).

| Criterion | Built | Shown by | Open |
|---|---|---|---|
| FR-001 | yes: MG-4116's `factoryProgramRefusal` in the Run page (src/gui/studio_shell.cpp:1123), the Ask view (src/gui/factory_ask_view.cpp:421, :441) and before every song (src/qt/factory_cli_route.cpp:32) | `unlistedEffortRefused`: level not listed, Run page Start and Ask `arm()` | T009 (help unread, no `--effort`), T012 (Ask `resolve`) |
| FR-002 | yes: src/qt/factory_cli_route.cpp:157-160 | the code in both views, one case | T011: the message |
| FR-003 | yes: the factory host (src/cli_ws/factory_host.cpp:87) and both views call the one check | by reading | - |
| FR-004 | yes: factory_cli_route.cpp:154 (only a named effort is checked for the effort; with no effort an unconfirmed flag still gives `cli.flags_missing`, MG-4116, shown by `bothPagesRefuseAMissingFlag`) | no effort named: Ask `arm()` and Run page Plan pass (`updatedProgramIsAskedAgain`) | T010: Run page Start/route and Ask `resolve` with no effort; a listed level in both views |
| FR-005 | yes | `nothingSent()` in `unlistedEffortRefused` | T009 for the other two refusals |
| SC-001 | partly | 1 of 3 cases, code only | T009, T011, T012 |
| SC-002 | yes by reading | - | T010 |
| SC-003 | - | cli.factory_cli_effort | the joint run (T007) |

Left out of the joint branch: the branch's own `factoryEffortRefusal` and its test `effortRefusedInBothViews` (the
integrator's merge of feat/reproduce-and-studio-effort, 891ad40950). New tasks T009-T012 are on the small-tests list
(C:/GIT/MidiGenesis-tmp/big-gate-1223/small-tests.md).
