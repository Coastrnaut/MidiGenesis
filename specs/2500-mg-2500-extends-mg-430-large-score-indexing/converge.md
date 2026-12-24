# Outside converge: MG-2500

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome gaps (4)

CLI chain used below ("C"): `studio bench run [--params JSON]` (studio command registry src/cli/studio/studio_commands.cpp:243
`addBenchCommand` -> src/cli/studio/studio_bench.cpp:932-938) -> cmdBenchRun (:768) -> part "large" (:834) ->
editLatencyJson (:332; called at :835 with `active_track_edit` param, default true) -> activeTrackEditJson (:293-330, added at
:396) -> roll::activeTrackEditTiming (src/pianoroll/edit_latency.cpp; include/midigenesis/pianoroll/edit_latency.h) ->
Scene::rebuild / Scene::build. Error entry `edit_latency/active_track_edit` at :838-839; params schema :891.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | C; block fields at studio_bench.cpp:295-327 | backlog.r8_227.ac01 (calls activeTrackEditTiming directly, not the report; tier_gate; Passed); backlog.cap_0315.ac01_edit_latency_three_numbers (bench,tier_gate; Passed) checks only that the `active_track_edit` key exists (tests/cli/bench/edit_latency_check.cmake:28-37), none of its fields | n/a | yes (partial: report fields untested) |
| FR-002 | C; rule at studio_bench.cpp:296 | none checks this rule text (edit_latency_check.cmake:38-41 checks the other rule, "separate numbers") | "one note edit on the active track to a rebuilt scene; the scene takes over every untouched track"; not checked | yes |
| FR-003 | n/a (test requirement): tests/core_standalone/mg2500_active_track_edit_check.cpp:38-46 (reuse 6..6 over 20 edits, full reuses 0, NDEBUG ordering and 250 ms) | backlog.r8_227.ac01; tier_gate; Passed | n/a | no |
| FR-004 | additive block only (studio_bench.cpp:396); no metric or registry code touched | backlog.cap_0315.ac01_edit_latency_three_numbers (other keys and budgets unchanged); cli.r6_bench_smoke; core.large_song_path; tier_gate; Passed | n/a | no |
| FR-005 | n/a (determinism of content; timings host-bound): `comparable` field :297 | backlog.r8_227.ac01; tier_gate; Passed | n/a | no |
| FR-006 | C; toggle at :835 (`active_track_edit` false leaves the block out, :396), part "large" and large_only both reach it (:818, :834) | default-on path covered by backlog.cap_0315.ac01_edit_latency_three_numbers (large_only); no test runs `active_track_edit: false` | schema text :891; not checked | yes (off path untested) |
| SC-001 | C (report shows active.p95_ms and full.p95_ms for notes1m) | no gate test reads the p95 fields from the report; backlog.r8_227.ac01 prints them from the library call | n/a | yes (as FR-001) |
| SC-002 | n/a (planted fault in the test): reuse assertion mg2500_active_track_edit_check.cpp:38 | backlog.r8_227.ac01; tier_gate; Passed | n/a | no |

## Gaps

1. FR-001 / SC-001: the report block's fields (and its p95 values) are not checked by any gate test; only the key's
   presence is. Task T008.
2. FR-002: the block's rule text is not checked. Task T008.
3. FR-006: the `active_track_edit: false` path is not tested. Task T009.

Tasks appended: Phase 5: Convergence, T008-T009. None touches money, privacy, lost work or notes.
Record note: every task box T001-T007 is still `[ ]` although the code and tests exist and pass.
