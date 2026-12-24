# Converge draft (writer): MG-4180 (speckit-converge, 2026-12-22, by reading at bcf110e5e7)

Outcome (writer's draft; the outside converge after the build decides): one task appended (T012, Phase 7). Checked 5 FR, 4 SC, the 6 acceptance scenarios (US1 AC1-2, US2 AC1-2,
US3 AC1-2), the edge cases, the plan's touch-points and constitution I-VII. Judged by reading; no script. Not built or run:
no own build (lead); the tests run from the combined drop.
C = src/evolution/campaign.cpp, H = include/midigenesis/evolution/campaign.h, M = src/cli/main.cpp,
T = tests/cli/mg4180_rejected_job.cmake, G = tests/core_standalone/r6_campaign_guards_check.cpp.

| Item | Met by (code) | Assertion read | Gap |
|------|---------------|----------------|-----|
| FR-001 | C:167-196 (rejected entry: result.json with status, codes, guard block; cp.completed; persist; `continue`); H:57-60 | T:71 progress line of the rejected job, T:72 the third job runs, T:52-58 result file status rejected with codes and no song; G zero-ceiling case | not run (T011, T012) |
| FR-002 | C:234-250 (jobsCompleted, jobsRejected, rejected in job order), C:406-415 (report fields only when > 0); M:1503-1507, M:1544-1548 (summary `rejected=N`, one line per job with codes, exit 6) | T:73 summary, T:74 the end names the job with codes; T:60-66 report counts, id and status complete | not run |
| FR-003 | C:157-160 (`campaign.job_failed` for no candidate, unchanged); C:186 and the done path return write errors | T:81-84 write fault exit 3, later jobs absent | **partial**: the no-candidate stop (US2 AC2) has no test, it is unchanged code (T012) |
| FR-004 | rejected entries in cp.completed and `done` (C:189-190); C:388-390 (a rejected entry loads) | T:87-90 ran=0, exit 6, nothing runs again; T:91-96 `--max-jobs 2` then resume runs only the third job | not run |
| FR-005 | C:51-56 and C:406 (new fields only when rejected); C:388-390 (old entries load as before) | existing `cli.campaign_*`, tests/unit/test_campaign.cpp, `core.r7_campaign_identity` (no rejection: unchanged) | not run |
| SC-001 | as FR-001, FR-002 | T:70-76 | not run |
| SC-002 | as FR-004 | T:88 | not run |
| SC-003 | as FR-003 | T:81-84 | not run |
| SC-004 | G (header and the zero-ceiling case: ok, jobsRejected 1, codes, no best.mid, status rejected) | G | not run |
| Edge: all jobs rejected | C:426 (bestJob among done jobs only; none then) | none | by reading only (T012) |
| Edge: guard off | C:166 (`cfg.guard && selected.flagged`): unchanged | `cli.r6_campaign_guard_flag` | not run |
| Constitution I-VII | mg_core stays Qt-free; no provider; no repair or fallback song | by reading | none |

Planted faults (T011): (1) the old `return R::fail("campaign.job_failed", ...)` at C:167 -> T:70 exit 6 but T:72 fails;
(2) a write error treated as a rejection -> T:81 exit 6 instead of 3; (3) the rejected entry left out of cp.completed ->
T:90 sees the job run again.

## Addendum 2026-12-22 (reader's gaps)

- Docs: docs/guides/build.md (campaign guard) and docs/cli/README.md (Campaigns) now say a rejected job is recorded, the
  campaign goes on and ends with exit 6; the no-candidate stop keeps `campaign.job_failed`.
- New test cli.mg4180.rejectfault: the rejected job's own result.json cannot be written -> exit 3, the third job does
  not run, a resume runs the rejected job and the third job [planted: the write fault ignored].
- New test cli.mg4180.nocandidate: a job with no candidate (0-bar section) still stops with campaign.job_failed, exit 6,
  not recorded as rejected [planted: treated as a rejection].
- Not built or run here (second shared round); planted faults run then.

## Addendum 2026-12-23 (group-6 build agent, first look; brief rules 3b, 4, 5b)

Entry point: `midigenesis campaign FILE.json --dir OUT [--resume] [--max-jobs N]` (src/cli/main.cpp campaign ->
campaign.cpp:175-200). Input: a three-job campaign whose second job the guard rejects. Visible result: a progress line for
the rejected job with its codes, the third job runs, summary `rejected=1`, exit 6. Stored: OUT/jobs/ID/result.json with
status rejected and codes, checkpoint.json listing it, campaign_report.json jobsRejected. Kill-and-restart: cli.mg4180.resume
(`--max-jobs 2`, then resume runs only the third job; nothing runs twice).
Registered tests: cli.mg4180.run|fault|rejectfault|nocandidate|resume (cli/CMakeLists.txt:2370-2373, no history/full
label). Code plants of T011 as patches (outside the repository): planted-4180-rejection-stops.patch (fault 1),
planted-4180-not-recorded.patch (fault 3); fault 2 (write error read as rejection) stays the in-test case of
cli.mg4180.rejectfault. Open: T011, T012 (build and run). No new gap.
