# MG-1200 catalog sufficiency: before and after (slot-3, same build except catalog_check.cpp, test pool)

| | before (one pass, one process at a time) | after (two passes, 4 workers, one project template) |
|---|---|---|
| examples (midigenesis_ws) | 239/239 | 239/239 |
| examples (midigenesis_studio_core) | 207/207, skipped 32 | 207/207, skipped 32 |
| invalid inputs | 200/200 | 200/200 |
| schema-only ablation (reported) | 37/120 | 37/120 |
| time | 282.3 s (a gate ran on the machine) | 77.9 s |

Same counts; EXPECT lines are judged in catalog order after the pool, so their order is unchanged.
shell examples: 28 [stats paired] [stats paired] [stats paired] [stats paired] [stats proportion] [stats proportion] [stats proportion] [stats proportion] [stats association] [stats association] [stats association] [stats association] [stats adjust] [stats adjust] [stats adjust] [stats adjust] [stats bootstrap] [stats bootstrap] [stats bootstrap] [stats bootstrap] [stats power] [stats power] [stats power] [stats power] [stats power] [stats power] [stats multiverse] [stats multiverse]
(The 28 shell examples are the JSON `--params` arguments: they keep the old _popen path. runCommand also starts the
platform shell, so FR-010's "no command shell" is not met here; see the spec clarification of 2026-12-11.)
The keys examples (shared test key ring and its ledger) run on worker 0 in catalog order.

runCommand (FR-017/FR-018): core.platform_run_command_threads passes (5 rounds x 4 threads, each child saw its own
working directory and MG_RC_THREAD_VALUE, parent unchanged); core.r7_platform_seam and the kill census (which starts
children through runCommand with a working directory) pass.
Planted mutation (T023), 2026-12-11 ~18:20 EST on 13f3b8d40 (branch + origin/main): `jobs.front().want += 1` inserted before
the catalog-order judging, Release rebuilt, cli.r6_studio_catalog_sufficiency run alone through the test token. It failed
as wanted (112.6 s): "FAIL good [info example on midigenesis_ws.exe exit 0 want 1]", "FAIL exRun > 0 && exOk == exRun
[100% of examples]", "sufficiency (2 failures)"; the run still printed `shell examples: 28`. Reverted with git checkout and
rebuilt; the unplanted run is in targeted-tests (T025).
