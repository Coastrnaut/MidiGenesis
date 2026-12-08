# MG-981 assertion-map coverage at cac9854ca (T002 follow-up; a file check, no build)

Rule (MG-966): every line of the current old test_eNN.py with `expect(`, `assert ` or `check(` is a site. Listed: sites whose current line number is not in the map's old-line column. The maps cite the lines of the main revision each conversion read, so a listed line is either line drift (the map has a row for it under its earlier number; map rows >= sites) or a real gap (rows < sites). See the per-entry verdicts below.

```
e10 24 missing: [(56, 'def check(self, *a):')]
e14 36 missing: [(62, 'def check(self, *a):')]
e15 39 missing: [(98, 'c.expect(code == 0 and ("tcp", f"127.0.0.1:{tcp_port}") in eps and ("udp", f"127'), (100, 'c.expect(poll["interval_ms"] == 100 and poll["samples"] >= 5 and (poll["achieved'), (102, 'c.expect(any(e["proto"] == "tcp" and e.get("state") == "listen" for e in poll["e'), (104, 'c.expect(str(tcp_port) in tcp.split(",") and str(udp_port) in udp.split(","),'), (115, 'c.expect(code == 0 and bound_seen(bound, port) and poll["bound_sweeps"] >= 2'), (120, 'c.expect(code == 0 and poll["endpoints"] == [] and poll["samples"] >= 2, f"a qui'), (163, 'c.expect(rows == clean and len(retries) == fails and bound_seen(rows, port),'), (168, 'c.expect(False, "C16 three failed starts raise OSError")'), (170, 'c.expect("bound sweep" in str(e), f"C16 three failed starts raise OSError: {e}")'), (191, 'c.expect(row.get("status") == want and st["attempts"] == min(fails + 1, tries)'), (225, 'def check(self, *a):'), (235, 'assert program == "midigenesis_ws" and poll is (args != ["--help"])'), (275, 'c.expect(res["outcome"] == "support" and pr.get("endpoints_owned") == 0 and pr.g'), (277, 'c.expect(pr.get("units_observed") == 6 and len(sim.calls) == 1 + 6, f"2 songs x '), (278, 'c.expect(pr.get("mde", "").startswith("not_applicable") and "interval" not in pr'), (280, 'c.expect(sec["poll"]["interval_ms"] == 100 and "shorter" in sec["poll"]["limit"]'), (282, 'c.expect(sec["payload_categories"]["undeclared_with_canary"] == 0 and sec["paylo'), (284, 'c.expect(any("GetExtendedTcpTable" in n for n in sim.notes), "the polling method'), (289, 'c.expect(sec["poll"]["bound_sweep"]["interval_ms"] == 1000 and "note" in sec["di'), (293, 'c.expect(res["outcome"] == "contrary" and res["primary"]["endpoints_owned"] == 1'), (296, 'c.expect(res["outcome"] == "contrary" and res["primary"]["endpoints_owned"] == 1'), (300, 'c.expect(res["outcome"] == "contrary" and res["primary"]["canary_egress"] == 1'), (303, 'c.expect(res["outcome"] == "contrary", "contrary even when flow and mock units a'), (305, 'c.expect(res["outcome"] == "support" and res["secondary"]["transcript_content"]['), (309, 'c.expect(res["outcome"] == "not_estimable" and st == {"unobservable:payload_cate'), (312, 'c.expect(res["outcome"] == "not_estimable" and st == {"poller_unavailable"}, f"u'), (315, 'c.expect(res["outcome"] == "not_estimable" and st == ["no_provider_command", "no'), (318, 'c.expect("calm piece" not in text and "Song 1" not in text, "FR-008 no brief or '), (391, 'c.expect(res and arms["catalog"] and len(got_missing) == len(briefs) * len(want_'), (399, 'c.expect(res and res["primary"]["endpoints_owned"] == 0 and res["primary"]["cana'), (403, 'c.expect(len(calls) == n_a + measured and all("endpoints" in x and x["poll"]["in'), (406, 'c.expect(all(x["endpoints"] == [] for x in calls), "no studio CLI process owned '), (408, 'c.expect(text and "Summer Signal" not in text and "radio-friendly" not in text, '), (410, 'c.expect("GetExtendedTcpTable" in dev and "preregistration deviation" in dev and'), (413, 'c.expect(isinstance(diag.get("binaries"), dict)')]
e26 22 missing: [(73, 'control = mod.control_check(a["A"]["run"], base / "control")')]
e60 24 missing: [(41, 'def check(self, *a):')]
```

Map rows (map-lint.txt) vs sites: see map-lint.txt and the line above (second field).
## Verdicts

- e10, e60, e14: the one listed site is the fake studio's `def check(self, *a)` stub (no assertion).
- e26 73 `control = mod.control_check(...)`: a residual call matched by `check(`, not an assertion; it is the baseline residual site (see rescan.md).
- e15: 37 rows for 39 sites; the listed lines are mostly line drift (the C16/C22 edits moved the old file after the map's revision); the two-row difference is the stub 225 and the call-shape assert 235 of the fake studio.
- Result: no real assertion unmapped; stub rows open for the lead as in MG-980.

## T034 follow-up (2026-12-08, a file edit, no build or lint run)

The stub rows are added, so every map has at least one row per MG-966 site (rows >= sites):

| entry | MG-966 sites | rows before | rows now | added |
|---|---:|---:|---:|---|
| e10 | 24 | 28 | 29 | 56 `def check(self, *a)` stub, E10-056 (`kRetired` in tests/r6/e10/test_e10.cpp) |
| e60 | 24 | 23 | 24 | 41 stub, E60-041 (`kRetired` in tests/r6/e60/test_e60.cpp) |
| e14 | 36 | 35 | 36 | 62 stub, E14-062 (`kRetired` in tests/r6/e14/test_e14.cpp) |
| e15 | 39 | 37 | 39 | 225 stub, E15-225; 235 call-shape assert, E15-235 (`kRetired` in tests/r6/e15/test_e15.cpp) |
| e26 | 22 | 21 | 22 | 73 the `control_check` call (a residual call, not an assertion), sharing E26-001 with line 74 |

e10 keeps 5 rows more than its sites: the 5 sites of the shared helper `EP.raw_table_checks` (spec FR-003). The e15
rows keep the earlier revision's line numbers apart from 225 and 235 (lines at cac9854ca); no old line is listed twice.
Each header's declared count equals its rows. map-lint is rerun in the post-merge combined gate round (owner
2026-12-08); evidence/map-lint.txt holds the earlier run.
