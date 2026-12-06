#!/usr/bin/env python3
"""MG-672 (R6-160) governance.r6_critique_stored_corpus (standard library only, python -I).

The stored Round 5 critique subset (tests/r6/critique/stored/manifest.json) is regenerated through the R6-220 corpus
loader and must equal the committed manifest (CRLF-normalised). Every item must carry a non-empty fact list, a source
sha256 and an item sha256 that match the files the loader hands out, and a census row the loader yields; every MG-642
stage record and every census source is either selected or listed as not selected with a reason. Planted failures on
deep copies (empty facts, missing or wrong source hash, unknown record id) must be reported; a scan of the builder
finds no network or provider client use (a planted copy importing urllib.request must be caught); the single-reader
rule of MG-664 holds; the manifest carries no request id, reply, prompt or hand label field. Prints
"critique stored corpus: OK".
"""
import copy
import json
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(HERE))
import corpus as L  # noqa: E402
import stored_subset as S  # noqa: E402

MANIFEST = REPO / "tests" / "r6" / "critique" / "stored" / "manifest.json"  # data stays there (MG-866 moved the code)
CORPUS = None
FORBIDDEN_KEYS = {"request_id", "idempotency_key", "reply", "reply_text", "prompt", "prompt_text", "transcript",
                  "api_key", "support", "supported", "faithful", "verdict", "quality"}


def corpus():
    global CORPUS
    if CORPUS is None:
        CORPUS = L.load()
    return CORPUS


def committed() -> dict:
    return json.loads(MANIFEST.read_bytes().replace(b"\r\n", b"\n").decode("utf-8"))


def keys_of(obj):
    if isinstance(obj, dict):
        for k, v in obj.items():
            yield k
            yield from keys_of(v)
    elif isinstance(obj, list):
        for v in obj:
            yield from keys_of(v)


class Manifest(unittest.TestCase):
    def test_regenerated_equals_committed(self):  # US1-1, SC-003
        self.assertTrue(MANIFEST.is_file(), "manifest.json missing")
        text = MANIFEST.read_bytes().replace(b"\r\n", b"\n")
        self.assertEqual(S.dumps(S.build(corpus())).encode("utf-8"), text,
                         "manifest differs from its regeneration; run stored_subset.py write")

    def test_valid(self):  # US1-1, SC-001, SC-002
        self.assertEqual(S.validate(committed(), corpus()), [])

    def test_items_fields_and_count(self):  # US1-1, US1-2
        m = committed()
        self.assertEqual(m["n_items"], len(m["items"]))
        self.assertGreater(len(m["items"]), 0)
        self.assertEqual(m["n_critique_texts"], len({i["census_row"]["record_id"] for i in m["items"]}))
        self.assertTrue(m["small_n_note"].strip())
        self.assertEqual(m["provider_calls"], 0)
        self.assertEqual(m["usd"], 0)
        for it in m["items"]:
            for k in ("census_row", "source_path", "source_sha256", "item_sha256", "facts", "label", "redaction_note"):
                self.assertTrue(it.get(k), f"{it.get('id')}: {k} missing")
            self.assertTrue(it["label"].startswith("recorded "))

    def test_cited_ids(self):  # US1-3
        for it in committed()["items"]:
            ids = {f["id"] for f in it["facts"]}
            for c in it["cited_fact_ids"]:
                self.assertTrue(c in ids or c in it["unmatched_fact_ids"], f"{it['id']}: {c}")
            self.assertEqual(sorted(set(it["cited_fact_ids"]) - ids), it["unmatched_fact_ids"])

    def test_item_object_reads_and_verifies(self):  # contract item_object
        for it in committed()["items"]:
            obj = S.item_object(it, corpus())
            self.assertIsInstance(obj, dict)

    def test_not_selected_coverage(self):  # US2-1, US2-2
        m = committed()
        selected = {i["census_row"]["record_id"] for i in m["items"]}
        listed = {(r["level"], r["id"]) for r in m["not_selected"]}
        for r in m["not_selected"]:
            self.assertTrue(r["reason"].strip(), r["id"])
        for rec in corpus().iter_records("stage"):
            self.assertTrue(rec["id"] in selected or ("record", rec["id"]) in listed, rec["id"])
        sel_sources = {i["census_row"]["source"] for i in m["items"]}
        census = json.loads((REPO / L.CENSUS_FILE).read_text(encoding="utf-8"))
        for sid in census["sources"]:
            self.assertTrue(sid in sel_sources or ("source", sid) in listed, sid)

    def test_no_forbidden_fields(self):  # FR-007, FR-010
        bad = sorted(set(keys_of(committed())) & FORBIDDEN_KEYS)
        self.assertEqual(bad, [])


class Planted(unittest.TestCase):
    def _problems(self, mutate):
        m = copy.deepcopy(committed())
        mutate(m["items"][0])
        return m["items"][0]["id"], S.validate(m, corpus())

    def test_empty_facts(self):  # US3-1
        iid, probs = self._problems(lambda it: it.__setitem__("facts", []))
        self.assertTrue(any(iid in p and "fact" in p for p in probs), probs)

    def test_missing_source_hash(self):  # US3-2
        iid, probs = self._problems(lambda it: it.pop("source_sha256"))
        self.assertTrue(any(iid in p and "source_sha256" in p for p in probs), probs)

    def test_wrong_source_hash(self):  # US3-2
        iid, probs = self._problems(lambda it: it.__setitem__("source_sha256", "0" * 64))
        self.assertTrue(any(iid in p and "source_sha256" in p for p in probs), probs)

    def test_wrong_item_hash(self):
        iid, probs = self._problems(lambda it: it.__setitem__("item_sha256", "0" * 64))
        self.assertTrue(any(iid in p and "item_sha256" in p for p in probs), probs)

    def test_unknown_record(self):  # US3-3
        iid, probs = self._problems(lambda it: it["census_row"].__setitem__("record_id", "stage:MG-642:planted:S5z"))
        self.assertTrue(any(iid in p and "census" in p for p in probs), probs)

    def test_unknown_source(self):
        iid, probs = self._problems(lambda it: it["census_row"].__setitem__("source", "planted-source"))
        self.assertTrue(any(iid in p and "census" in p for p in probs), probs)

    def test_n_mismatch(self):
        m = copy.deepcopy(committed())
        m["n_items"] += 1
        self.assertTrue(any("n_items" in p for p in S.validate(m, corpus())))


class Offline(unittest.TestCase):
    def test_builder_has_no_network(self):  # US3-4, FR-011
        self.assertEqual(S.network_uses(Path(S.__file__)), [])

    def test_planted_network_import_caught(self):  # US3-4
        src = Path(S.__file__).read_text(encoding="utf-8")
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "planted.py"
            p.write_text("import urllib.request\n" + src, encoding="utf-8")
            self.assertIn("urllib.request", S.network_uses(p))

    def test_single_reader_rule(self):  # FR-001
        self.assertEqual(L.single_reader_violations(REPO), [])
        self.assertNotIn(".autonomy/evidence", Path(S.__file__).read_text(encoding="utf-8").replace("\\", "/"))


if __name__ == "__main__":
    _missing = L.missing_local_sources()
    if _missing:  # owner 2026-12-05: recorded evidence is local only (not in git)
        print(f"critique stored corpus: SKIPPED (local evidence not available: {len(_missing)} recorded source(s), "
              f"first {_missing[0]})")
        sys.exit(0)
    res = unittest.main(exit=False, verbosity=1).result
    ok = res.wasSuccessful()
    if ok:
        print("critique stored corpus: OK")
    sys.exit(0 if ok else 1)
