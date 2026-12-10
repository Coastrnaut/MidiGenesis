# MG-1083f disposition of the slice-f files

Counting rule (FR-001): one site per source line holding a `self.assert*` or `self.fail(` call, a `check(`-style
call or an assert statement (test_citations.py), and each FAIL exit of residual_family_holm_once.py. Subject is judged
from the smallest enclosing def or class: a site of class PinTests (the pins group, chore C41, runs evidence.py release pins) is evidence.py;
every other test_citations.py site checks citations.py loaded in-process through importlib. No site has a subject
outside retained Python, so none is routed converted. test_citations.py stays whole in Python under lead rule T4
(citations.py's test is named there; citations exception, owner Q5). The residual observes stats.holm calls inside the
pre-MG-964 evidence copy by monkeypatching, which no native process can observe; its converted siblings already live
in tests/r6/paper/claims/family_holm_once.cpp (FHO ids).

| file | sites | kept-T4 | retires | converted |
|---|---|---|---|---|
| tests/r6/paper/citations/test_citations.py | 109 | 98 | 11 | 0 |
| tests/r6/paper/claims/residual_family_holm_once.py | 3 | 0 | 3 | 0 |
| total | 112 | 98 | 14 | 0 |

## tmpclean.py importers (20)

tests/r6/runner/tmpclean.py has no assertion; it stays while any importer stays (route: retires with its last importer).

| importer | census class and successor |
|---|---|
| tests/evidence/entries/m4/equiv_m4.py | pending MG-1083 |
| tests/r6/e04/test_e04_entry.py | pending MG-1083 |
| tests/r6/e17/test_e17.py | pending MG-1083 |
| tests/r6/e32/test_e32_entry.py | pending MG-1083 |
| tests/r6/e39/test_e39_entry.py | pending MG-1083 |
| tests/r6/e50/test_e50_entry.py | pending MG-1083 |
| tests/r6/e56/test_e56_entry.py | pending MG-1083 |
| tests/r6/e58/test_e58_entry.py | pending MG-1083 |
| tests/r6/paper/citations/test_citations.py | pending MG-1083 |
| tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py | pending MG-1083 |
| tests/r6/pipeline/orchestrator/pipeline_plant.py | pending MG-1083 |
| tests/r6/process/planted.py | pending MG-1083 |
| tests/r6/r7/cleanroom_check.py | pending MG-1083 |
| tests/r6/r7/test_helpers.py | pending MG-1083 |
| tests/r6/r7/test_recording_step.py | pending MG-1083 |
| tests/r6/runner/entry_m8.py | pending MG-1083 |
| tests/r6/runner/plant.py | pending MG-1083 |
| tests/r6/runner/test_unvalidated_method.py | pending MG-1083 |
| tests/r6/stats/test_null_wording.py | pending MG-1083 |
| tests/r6/stats/test_power.py | pending MG-1083 |

## Sites

| file | line | assertion | enclosing | subject | route |
|---|---|---|---|---|---|
| tests/r6/paper/citations/test_citations.py | 112 | `self.assertEqual(len(NETWORK_ATTEMPTS), before, "the check attempted a network connection")` | run_check | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 117 | `self.assertTrue((Path(out) / "citation-integrity.md").exists())` | run_check | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 158 | `self.assertIs(bool(rule.countable(rec)), want, rec)` | test_parity_with_paper_rule | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 162 | `self.assertNotIn("def countable", src)` | test_rule_is_loaded_not_copied | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 163 | `self.assertIn("spec_from_file_location", src)` | test_rule_is_loaded_not_copied | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 167 | `self.assertEqual(code, 0, self.stderr)` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 169 | `self.assertEqual(rc["status"], "pass", rc["differences"])` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 170 | `self.assertEqual(rc["recomputed"]["counted_links"], 3)` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 171 | `self.assertEqual(rc["recomputed"]["links_total"], 8)` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 173 | `self.assertEqual(v, {"contrary": 1, "counted": 3, "not_counted": 2, "partial": 1, "rejected": 1,` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 175 | `self.assertEqual(rc["sources_md_counted"], 3)` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 176 | `self.assertEqual(rc["per_reason"], {"C01-R1": 1, "C01-R2": 1, "C02-R1": 1})` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 178 | `self.assertEqual(uses[("C01-R1", "doi:10.1000/beta", 1)], "partial")  # verdict: partial is not counted` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 179 | `self.assertEqual(uses[("C01-R1", "doi:10.1000/alpha", 1)], "counted")` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 180 | `self.assertEqual(uses[("C01-R1", "doi:10.1000/alpha", 2)], "not_counted")  # duplicate counted once` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 181 | `self.assertEqual(uses[("C01-R1", "doi:10.1000/gamma", 1)], "unreviewed")` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 182 | `self.assertEqual(uses[("C01-R2", "arxiv:2401.00001", 1)], "not_counted")  # abstract_only` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 183 | `self.assertEqual(uses[("C01-R2", "doi:10.1000/delta", 1)], "counted")  # later round overrides` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 184 | `self.assertEqual(rc["provenance_gated"], {"counted": 2, "evidence_register_verified_links": 2, "match": True})` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 185 | `self.assertEqual(rc["orphan_reviews"], [{"reason": "C02-R1", "work_key": "doi:10.1000/orphan"}])` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 186 | `self.assertEqual(rc["reference"], {"brief": 366, "current": 3, "difference": -363})` | test_fixture_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 195 | `self.assertEqual(code, 0)` | test_planted_summary_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 197 | `self.assertEqual(rc["status"], "fail")` | test_planted_summary_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 199 | `self.assertEqual(fields["counted_links"], (4, 3))` | test_planted_summary_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 200 | `self.assertEqual(fields["verdicts.partial"], (0, 1))` | test_planted_summary_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 201 | `self.assertEqual(rep["result"]["outcome"], "fail")` | test_planted_summary_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 202 | `self.assertIn("counted_links: recorded 4, recomputed 3",` | test_planted_summary_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 217 | `self.assertEqual(rc["status"], "fail")` | test_counting_rule_violation_would_show | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 218 | `self.assertIn("sources_md.counted_links", {d["field"] for d in rc["differences"]})` | test_counting_rule_violation_would_show | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 223 | `self.assertEqual(code, 0, self.stderr)` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 224 | `self.assertEqual(tree_hash(REAL_PAPER), before, "the check changed docs/lab/paper/")` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 228 | `self.assertEqual(rc["differences"], [])` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 230 | `self.assertEqual(rc["status"], "fail")` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 231 | `self.assertTrue(rc["differences"], "values differ but no difference is listed")` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 232 | `self.assertEqual(rc["reference"]["brief"], 366)` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 233 | `self.assertEqual(rc["reference"]["current"], recorded["counted_links"])` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 234 | `self.assertEqual(rc["reference"]["difference"], recorded["counted_links"] - 366)` | test_real_paper_recount | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 240 | `self.assertEqual(code, 2)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 242 | `self.assertEqual(code, 2)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 243 | `self.assertFalse((FIXTURE / "out").exists())` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 246 | `self.assertEqual(self.run_check(paper=paper)[0], 3)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 247 | `self.assertIn("sources.json", self.stderr)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 251 | `self.assertEqual(self.run_check(paper=paper2)[0], 4)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 258 | `self.assertEqual(code, 4)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 262 | `self.assertEqual(code, 3)` | test_exit_codes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 267 | `self.assertEqual(tree_hash(FIXTURE), before)` | test_fixture_unchanged | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 279 | `self.assertEqual(ch["status"], "pass")` | test_all_verified | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 280 | `self.assertEqual(ch["counts"]["hash-verified"], 3)` | test_all_verified | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 282 | `self.assertNotIn("doi:10.1000/alpha", recs)  # verified records are counted, not listed` | test_all_verified | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 283 | `self.assertEqual(recs["doi:10.1000/gamma"]["status"], "name-only")` | test_all_verified | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 284 | `self.assertEqual(recs["doi:10.1000/eta"]["status"], "file absent")  # ../escape.pdf never opened` | test_all_verified | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 285 | `self.assertEqual(ch["counts"]["not-cached"], 5)` | test_all_verified | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 290 | `self.assertEqual(code, 0)` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 292 | `self.assertEqual(ch["status"], "fail")` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 294 | `self.assertEqual(r["status"], "hash-mismatch")` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 295 | `self.assertEqual(r["recorded"], [sha(CACHE_BYTES["beta.pdf"])])` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 296 | `self.assertNotEqual(r["recomputed"], sha(CACHE_BYTES["beta.pdf"]))` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 297 | `self.assertEqual(rep["result"]["outcome"], "fail")` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 298 | `self.assertIn("cache_hashes fail", self.stdout)` | test_changed_byte_is_hash_mismatch | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 302 | `self.assertEqual(code, 0)` | test_cache_absent_is_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 304 | `self.assertEqual(ch["status"], "absent")` | test_cache_absent_is_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 305 | `self.assertIn("cache absent", (self.tmp / "out" / "citation-integrity.md").read_text(encoding="utf-8"))` | test_cache_absent_is_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 306 | `self.assertNotEqual(rep["result"]["checks"]["keys"]["status"], "absent")  # other checks still decide` | test_cache_absent_is_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 307 | `self.assertEqual(rep["result"]["outcome"], rep["result"]["checks"]["keys"]["status"])` | test_cache_absent_is_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 313 | `self.assertEqual(ch["status"], "pass")` | test_missing_file_is_listed_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 314 | `self.assertEqual(self.records(rep)["doi:10.1000/delta"]["status"], "file absent")` | test_missing_file_is_listed_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 315 | `self.assertEqual(ch["counts"]["hash-verified"], 2)` | test_missing_file_is_listed_not_failure | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 320 | `self.assertEqual(rep["result"]["checks"]["cache_hashes"]["counts"]["hash-verified"], 3)` | test_first_existing_pdf_dir_wins | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 325 | `self.assertEqual(code, 0, self.stderr)` | test_real_paper_without_cache | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 326 | `self.assertEqual(rep["result"]["checks"]["cache_hashes"]["status"], "absent")` | test_real_paper_without_cache | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 327 | `self.assertEqual(tree_hash(REAL_PAPER), before)` | test_real_paper_without_cache | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 337 | `self.assertEqual(code, 0)` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 339 | `self.assertEqual(k["status"], "fail")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 340 | `self.assertEqual(rep["result"]["outcome"], "fail")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 342 | `self.assertEqual(ids[("doi", "10.9999/nowhere")]["status"], "missing")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 343 | `self.assertEqual(ids[("doi", "10.9999/nowhere")]["lines"], [9])` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 344 | `self.assertEqual(ids[("doi", "10.2000/system")]["status"], "exempt")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 345 | `self.assertIn("compared system", ids[("doi", "10.2000/system")]["reason"])` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 346 | `self.assertEqual(ids[("doi", "10.1000/epsilon")]["status"], "exempt")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 347 | `self.assertEqual(ids[("doi", "10.1000/bibonly")]["status"], "register-gap")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 348 | `self.assertEqual(ids[("doi", "10.1000/registeronly")]["status"], "bib-gap")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 349 | `self.assertEqual(ids[("key", "Ghost2019ghost")]["status"], "missing")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 350 | `self.assertEqual(ids[("key", "Zeta2023zeta")]["status"], "ok")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 352 | `self.assertEqual(ids[("doi", "10.1000/alpha")], {"kind": "doi", "id": "10.1000/alpha", "lines": [3, 9],` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 354 | `self.assertEqual(ids[("doi", "10.1000/delta")]["status"], "ok")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 355 | `self.assertEqual(ids[("arxiv", "2401.00001")]["status"], "ok")` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 356 | `self.assertEqual(k["counts"], {"bib-gap": 1, "exempt": 2, "missing": 2, "ok": 6, "register-gap": 1})` | test_fixture_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 363 | `self.assertEqual((k["status"], k["identifiers"]), ("pass", []))` | test_empty_manuscript_passes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 364 | `self.assertEqual(rep["result"]["outcome"], "pass")` | test_empty_manuscript_passes | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 373 | `self.assertEqual(got, want, "fixture report differs from report-golden.json")` | test_golden_report | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 378 | `self.assertEqual(code, 0, self.stderr)` | test_real_paper_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 379 | `self.assertEqual(tree_hash(REAL_PAPER), before)` | test_real_paper_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 382 | `self.assertEqual(k["status"], "fail" if bad else "pass")` | test_real_paper_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 385 | `self.assertTrue(i["lines"])` | test_real_paper_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 386 | `self.assertIn(i["id"], md)` | test_real_paper_identifiers | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 392 | `self.assertIsNone(re.search(rf"^\s*(import\|from)\s+{mod}\b", src, re.M), mod)` | test_no_network_modules_and_no_secrets | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 393 | `self.assertNotIn("os.environ", src)` | test_no_network_modules_and_no_secrets | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 396 | `self.assertNotRegex(text, r"(?i)(api[_-]?key\|bearer\|password\|sk-ant-)")` | test_no_network_modules_and_no_secrets | citations.py (in-process) | kept-T4 |
| tests/r6/paper/citations/test_citations.py | 408 | `self.assertEqual(p.returncode, 0, p.stderr)` | git | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 425 | `self.assertEqual(code, 0)` | generate | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 439 | `self.assertEqual(rep["run"]["source_commit"], head)` | test_fresh_record_passes | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 440 | `self.assertIn(head, (self.root / self.REL / "citation-integrity.md").read_text(encoding="utf-8"))` | test_fresh_record_passes | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 443 | `self.assertEqual((code, doc.get("outcome"), doc.get("records")), (0, "verified", 1), doc)` | test_fresh_record_passes | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 444 | `self.assertEqual(doc["inputs"], len(rep["inputs"]))` | test_fresh_record_passes | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 454 | `self.assertEqual((code, doc.get("outcome")), (5, "defects"), doc)` | test_stale_record_fails_until_regenerated | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 455 | `self.assertEqual([(d["code"], "bibliography.bib" in d["detail"]) for d in doc["defects"]],` | test_stale_record_fails_until_regenerated | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 457 | `self.assertEqual(self.pins("--commit", old)[0], 0)  # the record verifies against the tree it was made from` | test_stale_record_fails_until_regenerated | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 459 | `self.assertEqual(self.pins("--commit", new)[0], 0)` | test_stale_record_fails_until_regenerated | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/citations/test_citations.py | 468 | `self.assertEqual((code, [d["code"] for d in doc.get("defects", [])]), (5, ["no_source_commit"]), doc)` | test_record_without_source_commit_fails | evidence.py release pins (subprocess) and the citations record | retires-with-MG-1084 (file kept whole under T4) |
| tests/r6/paper/claims/residual_family_holm_once.py | 20 | `print("FAIL residual: usage residual_family_holm_once.py <planted root>")` | main | oracle_evidence.py / stats.holm (in-process observation) | retires with oracle_evidence.py (MG-1083c) and evidence.py (MG-1084) |
| tests/r6/paper/claims/residual_family_holm_once.py | 26 | `print("FAIL residual: evidence.family_table not found")` | main | oracle_evidence.py / stats.holm (in-process observation) | retires with oracle_evidence.py (MG-1083c) and evidence.py (MG-1084) |
| tests/r6/paper/claims/residual_family_holm_once.py | 36 | `print(f"FAIL stats.holm calls {calls} (one per family, one round level)")` | main | oracle_evidence.py / stats.holm (in-process observation) | retires with oracle_evidence.py (MG-1083c) and evidence.py (MG-1084) |
