# MG-1200 timing, before and after (SC-002; measured only, from gate test logs)

Before: the gate figures recorded in spec.md and the first cost-data review (mg1200-slowest10.md): journal family
longest test 345 s, kill census 241 s (one test), catalog sufficiency 204-282 s.
After: three gates of 2026-12-20 on main (test logs under `.autonomy/evidence/<id>/<run>/test-*.log` of the main checkout).

| test | before (gate) | MG-1009 20261220T161104Z | MG-1834 20261220T144457Z | MG-3771 20261220T110633Z |
|---|---|---|---|---|
| cli.r6_studio_script_kill_census | 241 s (songs 1-24) | 77.5 s | 75.4 s | 119.9 s |
| cli.r6_studio_script_kill_census_2 | new | 82.6 s | 74.5 s | 118.1 s |
| cli.r6_studio_script_kill_census_3 | new | 79.6 s | 70.4 s | 114.4 s |
| cli.r6_studio_script_kill_census_4 | new | 77.0 s | 67.9 s | 111.5 s |
| cli.r6_studio_catalog_sufficiency | 204-282 s | 108.2 s | not in test-product | not in test-product |
| core.platform_run_command_threads | new | 0.7 s | 0.8 s | 1.1 s |

SC-002 is missed on both counts. The census shards take 68-120 s; the longest shard of each gate takes 75-120 s against a
bound of 70 s. The catalog check takes 108 s against 90 s. SC-002 allows a miss that is reported with its numbers. The
wall-clock saving is still about 160 s for the census (4 parallel shards of ~75 s against one of 241 s) and about
100-170 s for the catalog check.

Journal family (SC-001, SC-008): out of scope since the amendment of 2026-12-21, and not measurable. The journal kill-point family, its reference fixture
and governance.r6_journal_atomic were retired from every test list by the owner-approved phase 2 slim-down
(cf1b87619f, "Phase 2 D3: retire historical checks", 2026-12-15; its parent dd7b02569e keeps the registrations). Before
that retirement the 8-shard layout ran at 180-185 s per new shard and 427 s for the serial `_3` on a loaded slot
(journal-family-run1.txt), and was accepted 20/20 (repeat-20-serial.md, run 2). The gate saving of the journal part is
now the whole family (the tests no longer run), which this feature did not decide.
