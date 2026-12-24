# Converge draft (writer): MG-4138 (first look by the group-6 build agent)

Date: 2026-12-23. Commit: the group-6 branch commit that adds this file (feat/group-6-evaluation, from integ/gate-2 50da34ec22).
Outcome (writer's draft; the outside converge after the build decides): tasks_appended (T018: code plants; no product gap found by reading). Open from before: T014 (build and run).

Entry point for every row: `midigenesis campaign FILE.json --dir OUT [--resume]` (src/cli/main.cpp campaign command ->
src/evolution/campaign.cpp parse :332-345, report :251; standard error note src/cli/main.cpp:1571).
Input: a small campaign file (synthetic, offline). Visible result: `campaign note: ...` lines on standard error, or the
refusal `campaign.seed_ignored` with exit 5. Stored: OUT/campaign.json, checkpoint.json, jobs/*/best.mid and result.json,
campaign_report.json `notes` (v1); nothing in OUT (v2 refusal).

| Item | Code | Test (ctest name; default product tier, no history/full label) |
|---|---|---|
| FR-001, SC-001 v1 note, also on --resume | campaign.cpp:342, :251; main.cpp:1571 | cli.campaign_seed (v1_note, both, v1_resume); plant planted-4138-v1-silent.patch |
| FR-002, SC-003 v1 bytes; MG-986 pins | parse only adds notes | cli.campaign_seed (same_bytes), core.r7_campaign_identity |
| FR-003, SC-002 v2 refused, nothing written | campaign.cpp:338-340 (parse, before any write) | cli.campaign_seed (v2_refuse, both); plant planted-4138-v2-accepts.patch |
| FR-004 v2 written without request seed | campaign.cpp storedRequest (T015) | cli.campaign_seed (rejected, report keys) |
| FR-005 same best.mid v1/v2 without seed | | cli.campaign_seed (same_bytes) |
| FR-006 docs | docs/guides/build.md:470-480 | read |
| FR-007, SC-004 planted answers | | cli.campaign_seed (six in-test plants) plus the two code plants |
| FR-008 offline CLI | | cli.campaign_seed |

Kill-and-restart (brief 3b): the resume case (v1_resume) reruns the stored campaign and gives the note again; no provider is involved.
