# evidence.py slimming: equivalence log (MG-964)

Status: T001-T012 and T014 applied on feat/mg-963-965-wrappers (2026-12-08); T013 (the test run) is the lead's batch
gate (owner rule 2026-12-08: one build per agent, no agent test run).

- Old revision: 23a10f5ba8ec7addeca1dad2179ce9da08afff64 (tests/r6/evidence_slim/old_rev.txt). evidence.py, stats.py,
  freeze.py, validity.py, smf.py and corpus.py are unchanged from it up to MG-964 (`git diff 23a10f5ba c72cb49a4` of
  those files is empty; c72cb49a4 is the branch head before MG-964), so it is also the `evidence.r7_oracle_runner` revision (tests/r6/runner/slim/old_rev.txt).
- Removal gate (T001): equivalence-report.md has a row for every entry and `Path-map commit: 1467907d82f5`; its
  `Removal gate:` line lets MG-963..965 remove old Python now (every oracle is a git export) and records the group
  `pass` only after `Report status: complete` (today `in-progress`). Every command of plan.md's verb table is on
  main (`mg_evidence --help` of the slot build lists registry, run-all, bundle, selfcheck, result wording, results,
  cards, lineage, claims, tables, cleanroom, reproduce, release and build), so no verb is a missing-command exemption.
- Old dev `run-all --dry-run` wall time (T002): not measured by hand (owner rule: no agent test run); the driver logs
  both sides' times of the run-all plan rows and fails above 2x when the old side took at least 60 s (SC-006).

## Command forms (FR-001, T002)

| evidence.py form | mg_evidence | exits today (cases.txt) |
|---|---|---|
| `check` | `registry check` | 0, 3 missing registry, 5 malformed or cyclic registry |
| `registry --write` (without --write: usage) | `registry write` | 0, 2 |
| `run-all ...` | `run-all` (+ `--runner` beside evidence.py when absent) | 0 plan, 2 usage (two builds, --resume with --dry-run, --jobs 0, unknown --only, no build) |
| `bundle RUN [--out]`, `verify BUNDLE` | `bundle write`, `bundle verify` | 0, 2 no target, 3 missing run or unreadable zip; `verify` 5 on a mismatch since MG-5170 (the old form: 0) |
| `selfcheck RUN --phase P` (`--test-probe-cmd` -> `--probe-cmd`) | `selfcheck` | 2 usage, 3 missing run |
| `wording FILE...` | `result wording` | 0, 3 unreadable, 5 violation |
| `results write|check`; `results` alone | `results write|check`; usage | 0, 2 |
| `validity write|check|summary-check` | `cards fold`, `cards check`, `cards check --summary-only` | 0, 2 no --studio, 3 missing studio |
| `lineage write|query|check` | `lineage ...` | 2, 3 |
| `claims holm|table` | `claims holm|table` | 0, 2 |
| `tables`, `drift-check` | `tables render`, `tables drift` | 0, 3 |
| `cleanroom` | `cleanroom` | 0 (verdict in the report), 2 |
| `reproduce --build-dir` | `reproduce` (+ `--runner`) | 2 without --build-dir |
| `release assemble|check` | `release` (+ `--runner`) | 2 usage, 3 empty release folder; `check` 5 when it lists defects since MG-5170 (the old form: 0) |
| `build-freeze --check-only`, `build-check X` | `build freeze --check-only`, `build check X` | 0, 2 |
| `cli-reference ...` | none: exit 2 naming the catalog page target (MG-916) | 2 (new-only row) |

Every forwarded form gets `--root <repository>` when the form had that default and the caller gave none (lineage,
bundle and verify take no root). Analyses started through mg_evidence run with this interpreter (`MG_EVIDENCE_PYTHON`,
set only when unset). mg_evidence absent: exit 3 `error: mg_evidence not found (looked in: ...)` (new-only row).

Kept Python (named exemptions, tests/governance/r7/thin_wrappers_retained.txt, region `# BEGIN kept evidence.py`
through `# END kept evidence.py`): `build-freeze` without --check-only (tests/r6/evidence_build/evidence_build.cpp and
the owner's freeze run), `release pins` (tests/r6/paper/citations/test_citations.py), `results self-test|test`,
`validity test`, and the names scripts/experiments/e26/analysis.py (not edited, MG-948 not migrated) and tests/r6/e26
import (EVIDENCE_BUILD, EXIT_IO, NOT_INPUT, bundle, compare_bundles, cleanroom_build, checkout_state, git, sha256_file,
step, Fail) and math_runtime (tests/r6/stats/r7/make_pins.py). evidence.py goes from 4,350 to about 1,770 lines.

Removed (141 names, the closure of the kept forms and imported names computed over the old file's top-level
definitions): CHECK_SCHEMA
 CITATIONS
 CLAIM_SCHEMA
 CLEANROOM_DIR
 CLEANROOM_SCHEMA
 CLI_PLANT
 CLI_REFERENCE
 CLI_REFERENCE_SCHEMA
 COMMITTED_RUN_FILES
 CONFIG_FIELDS
 Compare
 DEPENDENCIES
 DONE
 DRIFT_COMMENT
 DRIFT_HEADING
 DRIFT_NUM
 DRIFT_NUMERAL
 DRIFT_OPEN
 DRIFT_SCHEMA
 DRIFT_TOKEN
 FAMILY_SCHEMA
 HEX40
 HOLDOUT
 HOLDOUT_USERS
 HOLM_BOUND
 ID_MAP
 INVENTORY
 Journal
 LINEAGE_CHECK_SCHEMA
 LINEAGE_SCHEMA
 MANUSCRIPT
 MAX_JOBS
 NUMBER_FIELDS
 NUMERIC_FIELDS
 PIPELINE_FILES
 PIPELINE_OUT
 PLAN_SCHEMA
 PROMPTS
 PROV_ENDPOINTS
 PROV_PREFIX
 PROV_SECTIONS
 REANALYSIS_LABEL
 RECORD_FIELDS
 REGISTRY_SCHEMA
 RELEASE_CHECK_SCHEMA
 RELEASE_OUT
 RELEASE_SCHEMA
 REPRODUCE_COMMAND
 REPRODUCE_OUT
 REPRODUCE_SCHEMA
 REPRODUCE_VOLATILE
 RESUME_SCHEMA
 REUSE_KEY
 ROUND_THRESHOLD
 RUNNER
 RUN_OUTCOMES
 SAMPLING_WEIGHTS
 SELFCHECK_SCHEMA
 SLASH_PATH
 SUMMARY_SCHEMA
 TABLE_FIELDS
 TABLE_LIST_SCHEMA
 TABLE_SPECS
 TABLE_SPEC_SCHEMA
 TIMING_ENTRIES
 TIMING_KEYS
 absolute_paths
 adjust
 build_check
 build_input
 bundle_json
 captured
 check
 check_after_products
 check_configurations
 check_record
 checksum
 claim_table
 claim_table_md
 claims_inputs
 cleanroom
 cleanroom_md
 cli_reference_defects
 current_key
 drift_check
 drift_fragments
 drift_numerals
 family_table
 generate
 host_of
 inventory_reasons
 lineage_chain
 lineage_check
 lineage_hashes
 lineage_query
 lineage_record
 lineage_write
 load_registry
 match_command
 member
 open_bundle
 order
 outputs_of
 plan
 postflight
 preflight
 previous
 prov_structure
 readme_md
 record_name
 record_problems
 reference_commands
 release_assemble
 release_check
 release_rows
 render_cli_reference
 render_value
 reproduce
 reuse_check
 rule_threshold
 run_all
 run_entry
 run_facts
 selfcheck_doc
 shadow_root
 stage_inputs
 status_after
 studio_catalog
 studio_program
 studio_steps
 summarize_status
 table_fragment
 table_items
 table_list
 table_numbers
 table_rows
 table_specs
 tables_render
 used_studio_commands
 violates
 wording
 

## Declared differences

- stdout line ends: the old forms printed through text-mode stdout (CRLF on Windows); mg_evidence writes LF. Content
  is identical (checked by hand on `check`: 171 and 163 bytes, equal after CRLF -> LF). The driver reads CRLF as LF.
- error texts of usage errors: argparse's usage lines are mg_evidence's usage lines now; the exit code (2) is the same.
  `registry` without --write prints mg_evidence's unknown-command line instead of `registry needs --write`.
- secret-like arguments: mg_evidence refuses a credential-like word with exit 5 before anything runs (MG-908 FR-008,
  MG-950); the old forms had no such check (new-only row `secret-like`).
- 5.3 code-identity fields: none added. evidence.py's own hash or argv enters no journal or bundle field (the journal
  and bundle are mg_evidence's since MG-950/910; the manifest `scripts_r6_sha256` was declared by MG-907).

## Condition 10 and condition 5 (T011)

evidence.py now reads no key (stdout passes through), so its own class table is empty. The 125 silent defaults of the
removed code (`.get(..., d)`, `(x or {})`, `or []`, `or ""`, `or 0`), counted from the old revision with their
owning C++ function; class 1 (the same default, kept) for every row by the port contracts of MG-908..955, whose
oracles (tests/evidence/*/oracle.py and tests/r6/r7/*_check.py, now on the old file) compare the two on planted inputs.
The per-line reading of each port beside its row is in "Per-line reading (T018)" below:

| Old line | Function | Default (old text) | C++ owner (the port of the function) |
|---|---|---|---|
| 217 | generate | `idmap = {f["r6"]: f["mg"] for f in (read_json(root / ID_MAP) or {}).get("features", [])}` | tools/evidence/registry.cpp:112 |
| 223 | generate | `deps, why = DEPENDENCIES.get(eid, ([], ""))` | tools/evidence/registry.cpp:112 |
| 254 | load_registry | `if not isinstance(e, dict) or not freeze.ENTRY_ID.match(str(e.get("id", ""))) or \` | tools/evidence/registry.cpp:176 |
| 255 | load_registry | `not isinstance(e.get("depends_on", []), list):` | tools/evidence/registry.cpp:176 |
| 259 | load_registry | `for d in e.get("depends_on", []):` | tools/evidence/registry.cpp:176 |
| 272 | check | `seen[e["id"]] = seen.get(e["id"], 0) + 1` | tools/evidence/registry.cpp:214 |
| 296 | order | `deps = {e["id"]: set(e.get("depends_on", [])) for e in reg["entries"]}` | tools/evidence/registry.cpp:254 |
| 316 | current_key | `cfg = (rec.get("configurations") or {}).get("release") or next(iter((rec.get("configurations") or {}).values()` | tools/evidence/registry.cpp:287 |
| 317 | current_key | `fm = read_json(root / FIXTURE_MANIFEST) or {}` | tools/evidence/registry.cpp:287 |
| 319 | current_key | `"compiler": cfg.get("compiler"), "seeds": fm.get("run_seeds") or [],` | tools/evidence/registry.cpp:287 |
| 358 | plan | `todo += by_id[e].get("depends_on", [])` | tools/evidence/runall.cpp:103 |
| 363 | plan | `e, v = by_id[eid], idx.get(eid) or {}` | tools/evidence/runall.cpp:103 |
| 364 | plan | `row = {"id": eid, "depends_on": e.get("depends_on", []), "cost": e.get("cost")}` | tools/evidence/runall.cpp:103 |
| 366 | plan | `blockers = [d for d in e.get("depends_on", []) if decided.get(d) not in ("run", "reuse")]` | tools/evidence/runall.cpp:103 |
| 403 | summarize_status | `out = {"id": row["id"], "runner_exit": code, "result_outcome": (res or {}).get("outcome"),` | tools/evidence/runall.cpp:254 |
| 404 | summarize_status | `"reason": (res or {}).get("reason")}` | tools/evidence/runall.cpp:254 |
| 411 | summarize_status | `out["songs"] = (man or {}).get("songs")` | tools/evidence/runall.cpp:254 |
| 686 | violates | `remote = host_of(ep.get("remote") or "")` | tools/evidence/selfcheck.cpp:168 |
| 690 | violates | `return listening and not loop(host_of(ep.get("local") or ""))` | tools/evidence/selfcheck.cpp:168 |
| 694 | previous | `old = read_json(run / "selfcheck.json") or {}` | tools/evidence/selfcheck.cpp:75 |
| 695 | previous | `return next((c.get("observed") for c in old.get("checks", []) if c.get("check") == check_name), None)` | tools/evidence/selfcheck.cpp:75 |
| 707 | preflight | `obs = {"sha256": sha256_lf(fm_path) if fm_path.is_file() else None, "set_sha256": (fm or {}).get("set_sha256")` | tools/evidence/selfcheck.cpp:186 |
| 719 | preflight | `fields = {n: c.get("version_json") for n, c in ((prov.get("release") or {}).get("clis") or {}).items()}` | tools/evidence/selfcheck.cpp:186 |
| 725 | preflight | `missing = [k for k, _ in RX.VERSION_FIELDS if k not in (doc or {})]` | tools/evidence/selfcheck.cpp:186 |
| 729 | preflight | `old = previous(run, "evidence_build") if (read_json(run / "selfcheck.json") or {}).get("mode") == "dev" else N` | tools/evidence/selfcheck.cpp:186 |
| 743 | preflight | `hits = [e for e in poll.get("endpoints", []) if violates(e)]` | tools/evidence/selfcheck.cpp:186 |
| 745 | preflight | `"non-loopback endpoint(s): " + ", ".join(f"{e.get('local')}->{e.get('remote', '')}" for e in hits) if hits` | tools/evidence/selfcheck.cpp:186 |
| 755 | postflight | `entries = (read_json(run / "summary.json") or {}).get("entries")` | tools/evidence/selfcheck.cpp:312 |
| 760 | postflight | `folders = {f"E-{e['id'][1:].zfill(2)}" for e in (read_json(run / "plan.json") or {}).get("entries", [])` | tools/evidence/selfcheck.cpp:312 |
| 761 | postflight | `if isinstance(e, dict) and str(e.get("id", "")).startswith("E")}` | tools/evidence/selfcheck.cpp:312 |
| 773 | postflight | `prim = (res or {}).get("primary") if isinstance(res, dict) else None` | tools/evidence/selfcheck.cpp:312 |
| 794 | postflight | `if isinstance(res, dict) and n != res.get("exclusions", 0):` | tools/evidence/selfcheck.cpp:312 |
| 795 | postflight | `logs.append(f"{eid}: {n} exclusion record(s), result counts {res.get('exclusions', 0)}")` | tools/evidence/selfcheck.cpp:312 |
| 867 | Journal | `self.seq = max(self.seq, rec.get("seq", 0))` | tools/evidence/journal.cpp:97 |
| 875 | Journal | `rec.update(outputs=dict(sorted((outputs or {}).items())), status=status or {})` | tools/evidence/journal.cpp:97 |
| 1007 | run_all | `inp = stage_inputs(eid, base, [produced["plan"]] + [produced.get(d, {}) for d in rows[eid]["depends_on"]])` | tools/evidence/runall.cpp:286 |
| 1025 | run_all | `if rows[eid].get("reuse", {}).get("field"):` | tools/evidence/runall.cpp:286 |
| 1498 | cleanroom | `sha = (git(root, "rev-parse", "--verify", "--quiet", f"{a.commit}^{{commit}}") or "").strip()` | tools/evidence/cleanroom.cpp:236 |
| 1554 | cleanroom_md | `f"- Reference content root: {(doc.get('reference') or {}).get('content_root')}",` | tools/evidence/bundle.cpp:682 |
| 1555 | cleanroom_md | `f"- Candidate content root: {(doc.get('candidate') or {}).get('content_root')}"]` | tools/evidence/bundle.cpp:682 |
| 1563 | cleanroom_md | `for d in doc.get("content_differences", [])] or ["- none"]` | tools/evidence/bundle.cpp:682 |
| 1565 | cleanroom_md | `lines += [f"- {d['path']}: {', '.join(d['fields'])}" for d in doc.get("environment_differences", [])] or ["- n` | tools/evidence/bundle.cpp:682 |
| 1566 | cleanroom_md | `for inv in doc.get("invalid", []):` | tools/evidence/bundle.cpp:682 |
| 1643 | run_facts | `for cfg, c in sorted(((raw or man).get("configurations") or {}).items()):` | tools/evidence/lineage.cpp:73 |
| 1644 | run_facts | `for prog, info in sorted((c.get("clis") or {}).items()):` | tools/evidence/lineage.cpp:73 |
| 1646 | run_facts | `"r6:version_json": info.get("version_json") or {}}` | tools/evidence/lineage.cpp:73 |
| 1648 | run_facts | `cmds = [[a.get("program"), *a.get("args", [])] for a in` | tools/evidence/lineage.cpp:73 |
| 1716 | table_items | `items = [{"kind": "table", "id": t.get("id"), "results": t.get("results") or []} for t in lst.get("tables", []` | tools/evidence/lineage.cpp:241 |
| 1718 | table_items | `for x in lst.get("numbers", [])]` | tools/evidence/lineage.cpp:241 |
| 1726 | table_items | `if i["kind"] == "number" and i["field"] not in (json.loads(entries["content/" + i["results"][0]]) or {}):` | tools/evidence/lineage.cpp:241 |
| 1751 | prov_structure | `ents, acts = doc.get("entity") or {}, doc.get("activity") or {}` | tools/evidence/lineage.cpp:347 |
| 1753 | prov_structure | `for rid, r in sorted((doc.get(rel) or {}).items()):` | tools/evidence/lineage.cpp:347 |
| 1763 | lineage_chain | `ents, acts = doc.get("entity") or {}, doc.get("activity") or {}` | tools/evidence/lineage.cpp:384 |
| 1764 | lineage_chain | `gen = {g.get("prov:entity"): g.get("prov:activity") for g in (doc.get("wasGeneratedBy") or {}).values()}` | tools/evidence/lineage.cpp:384 |
| 1766 | lineage_chain | `for u in (doc.get("used") or {}).values():` | tools/evidence/lineage.cpp:384 |
| 1776 | lineage_chain | `results = sorted(e for e in used.get(render, []) if ents.get(e, {}).get("prov:type") == "r6:Result")` | tools/evidence/lineage.cpp:384 |
| 1782 | lineage_chain | `if acts.get(run, {}).get("prov:type") != "r6:Run":` | tools/evidence/lineage.cpp:384 |
| 1785 | lineage_chain | `inputs = sorted(used.get(run, []))` | tools/evidence/lineage.cpp:384 |
| 1786 | lineage_chain | `types = [ents.get(e, {}).get("prov:type") for e in inputs]` | tools/evidence/lineage.cpp:384 |
| 1793 | lineage_chain | `man = next((e for e, a in gen.items() if a == run and ents.get(e, {}).get("prov:type") == "r6:RunManifest"),` | tools/evidence/lineage.cpp:384 |
| 1803 | lineage_hashes | `ents, acts = doc.get("entity") or {}, doc.get("activity") or {}` | tools/evidence/lineage.cpp:479 |
| 1826 | lineage_hashes | `used = {u.get("prov:entity") for u in (doc.get("used") or {}).values() if u.get("prov:activity") == run}` | tools/evidence/lineage.cpp:479 |
| 1828 | lineage_hashes | `a = ents.get(eid, {})` | tools/evidence/lineage.cpp:479 |
| 1849 | lineage_check | `rid = ((doc.get("bundle") or {}).get("r6:record") or {}).get("id") or p.name` | tools/evidence/lineage.cpp:546 |
| 1874 | lineage_query | `pool = dict(doc.get("entity") or {}, **(doc.get("activity") or {}))` | tools/evidence/lineage.cpp:609 |
| 1876 | lineage_query | `"chain": [dict(pool.get(i, {}), id=i) for i in chain]}` | tools/evidence/lineage.cpp:609 |
| 1928 | rule_threshold | `m = HOLM_BOUND.search(rule or "")` | tools/evidence/claims.cpp:35 |
| 1939 | claims_inputs | `want = (frozen.get("claim_table_rules") or {}).get("sha256")` | tools/evidence/claims.cpp:75 |
| 2017 | claim_table | `fams = {f["family"]: f for f in ft.get("families", [])}` | tools/evidence/claims.cpp:286 |
| 2018 | claim_table | `level = {m["id"]: m for m in ft.get("round_level", {}).get("members", [])}` | tools/evidence/claims.cpp:286 |
| 2039 | claim_table | `and any(level.get(m["id"], {}).get("rule_holds") for m in x["members"]))` | tools/evidence/claims.cpp:286 |
| 2129 | table_specs | `if s.get("id", p.stem) != p.stem:` | tools/evidence/tables.cpp:143 |
| 2145 | table_specs | `nums = s.get("numbers") or []` | tools/evidence/tables.cpp:143 |
| 2163 | table_rows | `adjusted = {m["id"]: m for fam in family.get("families", []) for m in fam.get("members", [])}` | tools/evidence/tables.cpp:208 |
| 2167 | table_rows | `res = read_json(root / RESULTS / f"E-{e.number}" / "result.json") or {}` | tools/evidence/tables.cpp:208 |
| 2174 | table_rows | `n=(res.get("primary") or {}).get("n_units"),` | tools/evidence/tables.cpp:208 |
| 2307 | Compare | `self.note(where, sub, old.get(k, "<absent>"), new.get(k, "<absent>"), timing)` | tools/evidence/reproduce.cpp:69 |
| 2362 | reproduce | `ok, why, _ = RX.check_evidence_build(record, build, sorted(record.get("configurations") or {}))` | tools/evidence/reproduce.cpp:213 |
| 2611 | render_cli_reference | `needs = c.get("needs", {})` | src/cli/studio_cli_reference.cpp:21 |
| 2614 | render_cli_reference | `need.append(f"base revision {needs.get('base_revision', 'none')}")` | src/cli/studio_cli_reference.cpp:21 |
| 2615 | render_cli_reference | `fields = sorted((c.get("output_schema") or {}).get("properties") or {})` | src/cli/studio_cli_reference.cpp:21 |
| 2619 | render_cli_reference | `"any object (" + (c.get("output_schema") or {}).get("description", "see the catalog") + ")"),` | src/cli/studio_cli_reference.cpp:21 |
| 2632 | used_studio_commands | `for e in reg.get("entries", []):` | tools/evidence/release.cpp:210 |
| 2633 | used_studio_commands | `for step in e.get("studio_steps") or []:` | tools/evidence/release.cpp:210 |
| 2664 | match_command | `"""The longest command id the words start with, or ''."""` | src/cli/studio_cli_reference.cpp:21 |
| 2830 | release_rows | `status = {s["id"]: s for s in summary.get("entries", [])}` | tools/evidence/release.cpp:370 |
| 2831 | release_rows | `fam = {m["id"]: m for f in ft.get("families", []) for m in f.get("members", [])}` | tools/evidence/release.cpp:370 |
| 2832 | release_rows | `level = {m["id"]: m for m in ft.get("round_level", {}).get("members", [])}` | tools/evidence/release.cpp:370 |
| 2835 | release_rows | `eid, fe, r, s = e["id"], frozen.get(e["id"]), results.get(e["id"], {}), status.get(e["id"], {})` | tools/evidence/release.cpp:370 |
| 2837 | release_rows | `result = {"ran": "re-run", "reused": "reused"}.get(st, "not_run")` | tools/evidence/release.cpp:370 |
| 2838 | release_rows | `reason = (s.get("rerun_because") or s.get("reason") or "") if result != "not_run" else \` | tools/evidence/release.cpp:370 |
| 2844 | release_rows | `"p_raw": r.get("p_raw"), "adjusted_p": fam.get(eid, {}).get("adjusted_p"),` | tools/evidence/release.cpp:370 |
| 2845 | release_rows | `"round_adjusted_p": level.get(eid, {}).get("adjusted_p"),` | tools/evidence/release.cpp:370 |
| 2912 | release_assemble | `for s in summary.get("entries", []):` | tools/evidence/release.cpp:471 |
| 2932 | release_assemble | `str(work / "reproduce")])["doc"] or {}` | tools/evidence/release.cpp:471 |
| 2955 | release_assemble | `steps.append({"name": "citations", "exit": code, "outcome": ((cdoc or {}).get("result") or {}).get("outcome"),` | tools/evidence/release.cpp:471 |
| 2957 | release_assemble | `citations_ = {"outcome": steps[-1]["outcome"], "ok": (cdoc or {}).get("ok")} if cdoc else \` | tools/evidence/release.cpp:471 |
| 2961 | release_assemble | `ft = read_json(out / "family-table.json") or {}` | tools/evidence/release.cpp:471 |
| 2962 | release_assemble | `ct = read_json(out / "claim-table.json") or {}` | tools/evidence/release.cpp:471 |
| 2963 | release_assemble | `sc = read_json(run / "selfcheck.json") or {}` | tools/evidence/release.cpp:471 |
| 2964 | release_assemble | `e26 = read_json(root / RESULTS / "E-26" / "result.json") or {}` | tools/evidence/release.cpp:471 |
| 2965 | release_assemble | `rec = read_json(root / EVIDENCE_BUILD) or {}` | tools/evidence/release.cpp:471 |
| 2966 | release_assemble | `cfg = (rec.get("configurations") or {}).get("release") or {}` | tools/evidence/release.cpp:471 |
| 2967 | release_assemble | `bm = read_json(run / "bundle-manifest.json") or {}` | tools/evidence/release.cpp:471 |
| 2972 | release_assemble | `"source_commit": (git(root, "rev-parse", "HEAD") or "").strip() or None,` | tools/evidence/release.cpp:471 |
| 2976 | release_assemble | `"verify": (ver["doc"] or {}).get("outcome")},` | tools/evidence/release.cpp:471 |
| 2978 | release_assemble | `"failed": [c_["check"] for c_ in sc.get("checks", []) if c_.get("status") == "fail"]},` | tools/evidence/release.cpp:471 |
| 2981 | release_assemble | `for f in ft.get("families", [])],` | tools/evidence/release.cpp:471 |
| 2982 | release_assemble | `"round_level": {"m": ft.get("round_level", {}).get("m"),` | tools/evidence/release.cpp:471 |
| 2983 | release_assemble | `**{k: (ct.get("round_level") or {}).get(k) for k in ("count", "threshold", "met")}}},` | tools/evidence/release.cpp:471 |
| 2987 | release_assemble | `"claim_statuses": {r["id"]: r["after"] for r in ct.get("reasons", [])},` | tools/evidence/release.cpp:471 |
| 3064 | release_check | `ids = [r.get("id") for r in m.get("entries", [])]` | tools/evidence/release.cpp:809 |
| 3070 | release_check | `z = Path(a.bundle).resolve() if a.bundle else root / (m.get("bundle") or {}).get("path", "")` | tools/evidence/release.cpp:809 |
| 3073 | release_check | `b = m.get("bundle") or {}` | tools/evidence/release.cpp:809 |
| 3088 | release_check | `for name, h in sorted((m.get("outputs") or {}).items()):` | tools/evidence/release.cpp:809 |
| 3092 | release_check | `if (m.get("selfcheck") or {}).get("outcome") != "pass":` | tools/evidence/release.cpp:809 |
| 3093 | release_check | `bad("selfcheck_failed", f"failed checks: {(m.get('selfcheck') or {}).get('failed')}")` | tools/evidence/release.cpp:809 |
| 3097 | release_check | `got = {r["id"]: r["after"] for r in ct.get("reasons", [])}` | tools/evidence/release.cpp:809 |
| 3102 | release_check | `if (ct.get("round_level") or {}).get(k) != want["round_level"][k]:` | tools/evidence/release.cpp:809 |
| 3103 | release_check | `bad("claim_status_mismatch", f"round level {k} {(ct.get('round_level') or {}).get(k)} where the frozen "` | tools/evidence/release.cpp:809 |
| 3108 | release_check | `return {(f["family"], x["id"]): x.get("adjusted_p") for f in t.get("families", []) for x in f["members"]} \| \` | tools/evidence/release.cpp:809 |
| 3109 | release_check | `{("round", x["id"]): x.get("adjusted_p") for x in t.get("round_level", {}).get("members", [])}` | tools/evidence/release.cpp:809 |
| 3118 | release_check | `rp = (m.get("reproduce") or {}).get("outcome")` | tools/evidence/release.cpp:809 |
| 3120 | release_check | `bad("reproduce_differs", f"reproduce {rp}: {(m.get('reproduce') or {}).get('reason')}")` | tools/evidence/release.cpp:809 |
| 4179 | check_configurations | `if pi.get("prompt_key_parser_fix", {}).get("decision") != "merged" and "prompt_key_parser_fix" not in undecide` | tools/evidence/build_record.cpp:261 |

Raise map: `Fail(code, msg)` -> the same exit code from mg_evidence's `EvidenceError` with the same message text
(load_registry 3/5, bundle 3, verify 3/5, cleanroom 2/3, lineage 2/3, tables 2/3, drift 3, release_check 3,
build_freeze 2); `ValueError` and JSON decode errors -> exit 5 validation; `OSError` -> exit 3 io; anything else ->
exit 1 (internal; listed, not planted). The cases.txt rows plant one exit of every class but 1.


### Per-line reading (T018, 2026-12-08, lead)

Each of the 125 rows above, read against the line of its C++ port on main 01d40fa51 (the line that applies the default,
not the function start). The owner column above was written at an earlier revision: its release.cpp anchors moved
(release_rows 370 -> 372, release_assemble 471 -> 483, release_check 809 -> 821) and cleanroom_md moved
(bundle.cpp 682 -> 691), and used_studio_commands and match_command name no port. The helpers keep the Python default:
`mg::Json` `operator[]` gives null for a missing key and `asArray()`/`asObject()` of null give an empty list or object
(src/core/json.cpp:51), which is `.get(k, [])`/`.get(k, {})`; `readOr` (release.cpp:99), `orEmpty` (release.cpp:98,
lineage.cpp:47) and `dictOr` (lineage.cpp:332) are `read_json(p) or {}` and `(x or {})`; `pyGet`/`getOr`/`at` give
null or the stated fallback for a missing key. Result: 122 rows class 1 (the same default, kept), 2 rows of a retired
function, 1 row that is not a default. No row needs a code change. Two out-of-schema edges are noted (rows 319 and
867); both are inputs the schemas exclude, so condition 10 holds on every schema-valid input.

| Old line | Function | C++ line | Class | Note |
|---|---|---|---|---|
| 217 | generate | `tools/evidence/registry.cpp:116` | 1 |  |
| 223 | generate | `tools/evidence/registry.cpp:131` | 1 |  |
| 254 | load_registry | `tools/evidence/registry.cpp:194` | 1 |  |
| 255 | load_registry | `tools/evidence/registry.cpp:195` | 1 |  |
| 259 | load_registry | `tools/evidence/registry.cpp:205` | 1 |  |
| 272 | check | `tools/evidence/registry.cpp:219` | 1 |  |
| 296 | order | `tools/evidence/registry.cpp:258` | 1 |  |
| 316 | current_key | `tools/evidence/registry.cpp:295` | 1 |  |
| 317 | current_key | `tools/evidence/registry.cpp:299` | 1 |  |
| 319 | current_key | `tools/evidence/registry.cpp:309` | 1 | `or []` also maps 0, "" and {} to []; C++ maps only null and []: outside the fixture-manifest schema |
| 358 | plan | `tools/evidence/runall.cpp:128` | 1 |  |
| 363 | plan | `tools/evidence/runall.cpp:131` | 1 |  |
| 364 | plan | `tools/evidence/runall.cpp:128` | 1 |  |
| 366 | plan | `tools/evidence/runall.cpp:128` | 1 |  |
| 403 | summarize_status | `tools/evidence/runall.cpp:259` | 1 |  |
| 404 | summarize_status | `tools/evidence/runall.cpp:260` | 1 |  |
| 411 | summarize_status | `tools/evidence/runall.cpp:279` | 1 |  |
| 686 | violates | `tools/evidence/selfcheck.cpp:177` | 1 |  |
| 690 | violates | `tools/evidence/selfcheck.cpp:177` | 1 |  |
| 694 | previous | `tools/evidence/selfcheck.cpp:76` | 1 |  |
| 695 | previous | `tools/evidence/selfcheck.cpp:78` | 1 |  |
| 707 | preflight | `tools/evidence/selfcheck.cpp:205` | 1 |  |
| 719 | preflight | `tools/evidence/selfcheck.cpp:221` | 1 | fields come from checkEvidenceBuild's version documents (the same clis of the release configuration) |
| 725 | preflight | `tools/evidence/selfcheck.cpp:234` | 1 |  |
| 729 | preflight | `tools/evidence/selfcheck.cpp:241` | 1 |  |
| 743 | preflight | `tools/evidence/selfcheck.cpp:296` | 1 |  |
| 745 | preflight | `tools/evidence/selfcheck.cpp:300` | 1 |  |
| 755 | postflight | `tools/evidence/selfcheck.cpp:316` | 1 |  |
| 760 | postflight | `tools/evidence/selfcheck.cpp:316` | 1 |  |
| 761 | postflight | `tools/evidence/selfcheck.cpp:323` | 1 |  |
| 773 | postflight | `tools/evidence/selfcheck.cpp:348` | 1 |  |
| 794 | postflight | `tools/evidence/selfcheck.cpp:402` | 1 |  |
| 795 | postflight | `tools/evidence/selfcheck.cpp:402` | 1 |  |
| 867 | Journal | `tools/evidence/journal.cpp:157` | 1 | a non-number `seq` raises TypeError in Python and is skipped in C++: outside the journal schema |
| 875 | Journal | `tools/evidence/journal.cpp:173` | 1 |  |
| 1007 | run_all | `tools/evidence/runall.cpp:433` | 1 |  |
| 1025 | run_all | `tools/evidence/runall.cpp:458` | 1 |  |
| 1498 | cleanroom | `tools/evidence/cleanroom.cpp:242` | 1 |  |
| 1554 | cleanroom_md | `tools/evidence/bundle.cpp:694` | 1 |  |
| 1555 | cleanroom_md | `tools/evidence/bundle.cpp:694` | 1 |  |
| 1563 | cleanroom_md | `tools/evidence/bundle.cpp:706` | 1 |  |
| 1565 | cleanroom_md | `tools/evidence/bundle.cpp:712` | 1 |  |
| 1566 | cleanroom_md | `tools/evidence/bundle.cpp:719` | 1 |  |
| 1643 | run_facts | `tools/evidence/lineage.cpp:82` | 1 |  |
| 1644 | run_facts | `tools/evidence/lineage.cpp:85` | 1 |  |
| 1646 | run_facts | `tools/evidence/lineage.cpp:88` | 1 |  |
| 1648 | run_facts | `tools/evidence/lineage.cpp:110` | 1 |  |
| 1716 | table_items | `tools/evidence/lineage.cpp:257` | 1 |  |
| 1718 | table_items | `tools/evidence/lineage.cpp:265` | 1 |  |
| 1726 | table_items | `tools/evidence/lineage.cpp:289` | 1 |  |
| 1751 | prov_structure | `tools/evidence/lineage.cpp:355` | 1 |  |
| 1753 | prov_structure | `tools/evidence/lineage.cpp:362` | 1 |  |
| 1763 | lineage_chain | `tools/evidence/lineage.cpp:386` | 1 |  |
| 1764 | lineage_chain | `tools/evidence/lineage.cpp:389` | 1 |  |
| 1766 | lineage_chain | `tools/evidence/lineage.cpp:392` | 1 |  |
| 1776 | lineage_chain | `tools/evidence/lineage.cpp:433` | 1 |  |
| 1782 | lineage_chain | `tools/evidence/lineage.cpp:443` | 1 |  |
| 1785 | lineage_chain | `tools/evidence/lineage.cpp:448` | 1 |  |
| 1786 | lineage_chain | `tools/evidence/lineage.cpp:450` | 1 |  |
| 1793 | lineage_chain | `tools/evidence/lineage.cpp:466` | 1 |  |
| 1803 | lineage_hashes | `tools/evidence/lineage.cpp:481` | 1 |  |
| 1826 | lineage_hashes | `tools/evidence/lineage.cpp:514` | 1 |  |
| 1828 | lineage_hashes | `tools/evidence/lineage.cpp:483` | 1 |  |
| 1849 | lineage_check | `tools/evidence/lineage.cpp:571` | 1 |  |
| 1874 | lineage_query | `tools/evidence/lineage.cpp:619` | 1 |  |
| 1876 | lineage_query | `tools/evidence/lineage.cpp:623` | 1 |  |
| 1928 | rule_threshold | `tools/evidence/claims.cpp:36` | 1 |  |
| 1939 | claims_inputs | `tools/evidence/claims.cpp:90` | 1 |  |
| 2017 | claim_table | `tools/evidence/claims.cpp:294` | 1 |  |
| 2018 | claim_table | `tools/evidence/claims.cpp:300` | 1 |  |
| 2039 | claim_table | `tools/evidence/claims.cpp:302` | 1 |  |
| 2129 | table_specs | `tools/evidence/tables.cpp:153` | 1 |  |
| 2145 | table_specs | `tools/evidence/tables.cpp:180` | 1 |  |
| 2163 | table_rows | `tools/evidence/tables.cpp:219` | 1 |  |
| 2167 | table_rows | `tools/evidence/tables.cpp:232` | 1 |  |
| 2174 | table_rows | `tools/evidence/tables.cpp:242` | 1 |  |
| 2307 | Compare | `tools/evidence/reproduce.cpp:104` | 1 |  |
| 2362 | reproduce | `tools/evidence/reproduce.cpp:229` | 1 |  |
| 2611 | render_cli_reference | `src/cli/studio_cli_reference.cpp:45` | 1 |  |
| 2614 | render_cli_reference | `src/cli/studio_cli_reference.cpp:50` | 1 |  |
| 2615 | render_cli_reference | `src/cli/studio_cli_reference.cpp:53` | 1 |  |
| 2619 | render_cli_reference | `src/cli/studio_cli_reference.cpp:53` | 1 |  |
| 2632 | used_studio_commands | none | retired | used_studio_commands served `cli-reference check`, retired by MG-916 (catalog page target; this log's new-only exit-2 row): no port |
| 2633 | used_studio_commands | none | retired | used_studio_commands served `cli-reference check`, retired by MG-916 (catalog page target; this log's new-only exit-2 row): no port |
| 2664 | match_command | none | not a default | the docstring of match_command (retired with cli-reference, MG-916), counted by the text match |
| 2830 | release_rows | `tools/evidence/release.cpp:376` | 1 |  |
| 2831 | release_rows | `tools/evidence/release.cpp:376` | 1 |  |
| 2832 | release_rows | `tools/evidence/release.cpp:376` | 1 |  |
| 2835 | release_rows | `tools/evidence/release.cpp:376` | 1 |  |
| 2837 | release_rows | `tools/evidence/release.cpp:391` | 1 |  |
| 2838 | release_rows | `tools/evidence/release.cpp:394` | 1 |  |
| 2844 | release_rows | `tools/evidence/release.cpp:411` | 1 |  |
| 2845 | release_rows | `tools/evidence/release.cpp:412` | 1 |  |
| 2912 | release_assemble | `tools/evidence/release.cpp:560` | 1 |  |
| 2932 | release_assemble | `tools/evidence/release.cpp:597` | 1 |  |
| 2955 | release_assemble | `tools/evidence/release.cpp:504` | 1 |  |
| 2957 | release_assemble | `tools/evidence/release.cpp:504` | 1 |  |
| 2961 | release_assemble | `tools/evidence/release.cpp:661` | 1 |  |
| 2962 | release_assemble | `tools/evidence/release.cpp:661` | 1 |  |
| 2963 | release_assemble | `tools/evidence/release.cpp:661` | 1 |  |
| 2964 | release_assemble | `tools/evidence/release.cpp:674` | 1 |  |
| 2965 | release_assemble | `tools/evidence/release.cpp:675` | 1 |  |
| 2966 | release_assemble | `tools/evidence/release.cpp:676` | 1 |  |
| 2967 | release_assemble | `tools/evidence/release.cpp:677` | 1 |  |
| 2972 | release_assemble | `tools/evidence/release.cpp:694` | 1 |  |
| 2976 | release_assemble | `tools/evidence/release.cpp:504` | 1 |  |
| 2978 | release_assemble | `tools/evidence/release.cpp:561` | 1 |  |
| 2981 | release_assemble | `tools/evidence/release.cpp:668` | 1 |  |
| 2982 | release_assemble | `tools/evidence/release.cpp:725` | 1 |  |
| 2983 | release_assemble | `tools/evidence/release.cpp:725` | 1 |  |
| 2987 | release_assemble | `tools/evidence/release.cpp:561` | 1 |  |
| 3064 | release_check | `tools/evidence/release.cpp:836` | 1 |  |
| 3070 | release_check | `tools/evidence/release.cpp:849` | 1 |  |
| 3073 | release_check | `tools/evidence/release.cpp:849` | 1 |  |
| 3088 | release_check | `tools/evidence/release.cpp:877` | 1 |  |
| 3092 | release_check | `tools/evidence/release.cpp:869` | 1 |  |
| 3093 | release_check | `tools/evidence/release.cpp:884` | 1 |  |
| 3097 | release_check | `tools/evidence/release.cpp:836` | 1 |  |
| 3102 | release_check | `tools/evidence/release.cpp:898` | 1 |  |
| 3103 | release_check | `tools/evidence/release.cpp:898` | 1 |  |
| 3108 | release_check | `tools/evidence/release.cpp:836` | 1 |  |
| 3109 | release_check | `tools/evidence/release.cpp:836` | 1 |  |
| 3118 | release_check | `tools/evidence/release.cpp:869` | 1 |  |
| 3120 | release_check | `tools/evidence/release.cpp:922` | 1 |  |
| 4179 | check_configurations | `tools/evidence/build_record.cpp:312` | 1 |  |

## Importer dispositions (T009, T010, FR-010)

| Importer | Old use | Now |
|---|---|---|
| tests/evidence/{bundle,cards,claims,registry,results}/oracle.py | `import evidence as EV` (in process, the oracle) | `EV = oracle_evidence.load()` (tests/r6/runner/oracle_evidence.py: the pre-MG-964 file; load path only) |
| tests/r6/pipeline/orchestrator/pipeline_plant.py (`EVIDENCE`, the python tool) | the repository's evidence.py | the oracle launcher (`oracle_evidence.launcher()`), so every pipeline test's python pass and the MG-950/953/954/955 r7 checks stay old against new |
| tests/r6/pipeline/cleanroom/cleanroom_common.py, test_cleanroom_compare.py | `EVIDENCE`, `cleanroom_presets` | `PP.EVIDENCE`; `oracle_evidence.load().cleanroom_presets` |
| tests/r6/r7/cleanroom_check.py (commit mode) | copied the repository's scripts/experiments/*.py into the planted root | copies the old revision's (`oracle_evidence.library()`) |
| tests/r6/paper/claims/residual_family_holm_once.py | `evidence.family_table`, `evidence.stats` | the oracle module's (the C++ count is family_holm_once.cpp's) |
| tests/r6/release/test_release.py | `evidence.release_rows` | the oracle module's (assertions unchanged) |
| tests/evidence/build_record/build_record.cmake, tests/evidence/registry/selfcheck.cmake (live python side) | `scripts/experiments/evidence.py` | the launcher printed by `python -I tests/r6/runner/oracle_evidence.py` |
| tests/r6/pipeline/bundle/test_bundle_volatile_split.py | `VOLATILE_KEYS`, `ABS`, `ISO` | unchanged: the constants are in the kept region (bundle's closure) |
| scripts/experiments/e26/analysis.py, tests/r6/e26/test_e26.py, test_e26_entry.py | bundle, compare_bundles, cleanroom_build, ... | unchanged (kept names; tests/r6/e26 is the slot-5 agent's area and was not edited) |
| tests/r6/stats/r7/make_pins.py | `evidence.math_runtime` | unchanged (kept) |
| tests/r6/cli_reference/cli_reference.cmake, cmake/regen_generated.cmake | `evidence.py cli-reference check|deterministic|write` | the catalog page target (cli_reference_check.cmake; same test names, a planted page missing one command must fail) |
| tests/r6/stats/test_null_wording.py, tests/r6/experiments.cmake command lines, release.cmake, registry.cmake | `evidence.py <form>` as a subprocess | unchanged: the forms forward (they now exercise mg_evidence through the wrapper) |
| tests/r6/paper/tables/test_tables.py (OLD_HARNESS of a converted test, not registered) | `C.EVIDENCE` | unchanged |

The test plan's in-process importers test_pipeline_plan.py, test_pipeline_reuse.py, test_evidence_build_configurations.py,
test_family_holm_once.py and test_drift.py no longer exist (converted to C++ by MG-971..973 before MG-964).

Known residue: the generated cli.md still says "Generated by `python -I scripts/experiments/evidence.py cli-reference
write`" (the C++ generator src/cli/studio_cli_reference.cpp writes that line); changing it rewrites cli.md and the
generator, so it is left for a follow-up chore. e26/analysis.py runs a clean-room checkout's evidence.py run-all,
which now forwards and needs mg_evidence beside the --dev-bin build (it is built there since 23a10f5ba).

## Registration (T014, FR-014, SC-005)

`git diff --stat 23a10f5ba HEAD -- scripts/experiments/frozen.json scripts/experiments/multiplicity_registry.json
scripts/experiments/evidence_registry.json docs/lab/experiments scripts/experiments/freeze.py scripts/experiments/stats.py
scripts/experiments/citations.py docs/lab/round6/experiments-r6.md docs/lab/paper/deviations.md` is empty on
feat/mg-963-965-wrappers (2026-12-08); no deviation log was edited.
