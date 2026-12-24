# Converge draft (writer): MG-1140 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T040 dry-run fault found by the audit of MG-662; T041 code plants; T042 evidence logs in the
spec folder). Open from before: T001 (lead binding), T010 (research register: the register tool knows ids only up to
MG-993; a tool change for the lead). Nothing built or run on this commit; read at the level of entry points and tests.
The T040 dry-run fault is reserved as MG-4594 (lead, 2026-12-23); it is left unrepaired in this group.

| Story / items | Entry point and input | Visible result | Stored | Code | Tests (label listen, in the gate) |
|---|---|---|---|---|---|
| Build a packet: FR-001..FR-019, FR-011a, SC-001, SC-002, SC-004, SC-005 | `studio listen packet --config FILE --packet DIR --key-dir DIR --bin-manifest FILE --build-branch NAME --json` | selection/mapping hashes, packet id | packet DIR (WAVs, sheet.csv, m3u8, README, packet-manifest.json); key DIR (key.json, build.log, staging) | studio_listen.cpp:747-760 -> packet handler; listening_draw.cpp; listening_excerpt.cpp; export/loudness_bs1770.cpp | listen.cli_inputs, listen.cli_packet, listen.draw_unit, listen.draw_oracle, listen.excerpt_start, listen.excerpt_audio, listen.loudness_bs1770, listen.g7_render_paths |
| Refusals before output: FR-002, FR-004, FR-011, SC-006 | same, planted forbidden path / hash mismatch | refusal, exit != 0 | nothing | studio_listen.cpp:47, listening_draw.cpp:30-33, :408 | listen.cli_inputs, listen.cli_packet; plant planted-1140-forbidden-path.patch |
| Check: FR-020, FR-021, SC-003 | `mg_evidence listening-check --packet DIR --key-dir DIR --json` | `listening-check: OK N files, 0 leaks` or the defects | nothing (read-only) | tools/evidence/listening_check.cpp | listen.cli_check |
| Unblind: FR-022, FR-023 | `studio listen unblind --packet-id ID --key-dir DIR --sheet FILE --locked-sha256 H [--of-record] --json` | counts | results.csv, counts.json beside the key | studio_listen.cpp unblind; studio_core.cpp:1148 | listen.cli_unblind |
| FR-024 Qt-free | | | | src/analysis/listening, src/export (mg_core) | governance.qt_free_core |
| FR-025 offline, deterministic | | | | | listen.cli_packet (two builds byte-identical) - GAP T040: `--dry-run` still writes (audit MG-662) |
| FR-026 planted fixtures only | | | | make_listen_songs.cpp | listen.cli_* |

Kill-and-restart (brief 3b): FR-011a keeps every render in staging until all succeed; a killed build leaves no packet
file. Not re-run by this agent.
