# Contract: claim audit file `docs/lab/paper/archive/reread-audit/reread-CXX.json`

UTF-8 JSON, 2-space indent, written by the claim's reader only. Field names are exact.

```text
{
  "claim": "CXX",
  "reader": "reread-CXX",
  "date": "YYYY-MM-DD",
  "pin": {"commit": "<40 hex>", "register_sha256": "<64 hex>"},
  "links": [
    {
      "reason": "CXX-Rn",
      "work_key": "<as in manifest>",
      "pdf": "<absolute path>",
      "sha256_expected": "<64 hex>",
      "sha256_actual": "<64 hex or empty when unreadable>",
      "hash_ok": true,
      "text_method": "pdftotext | page_images | none",
      "identity": {"result": "ok | defect", "note": ""},
      "locator": {"result": "ok | off_by_one | missing", "pages": "PDF p.N (printed p.M)", "note": ""},
      "numbers": [{"field": "finding | entailment | limitations | counterevidence", "value": "77.59%", "found": true, "page": "8", "note": ""}],
      "quotes": [{"field": "finding | entailment", "text": "...", "found": true, "page": "8"}],
      "entailment": {"result": "ok | defect", "note": ""},
      "directness": {"recorded": "direct", "result": "ok | defect", "note": ""},
      "music_domain": {"recorded": true, "result": "ok | defect", "note": ""},
      "manuscript": [{"line": 151, "sentence": "...", "verdict": "ok | minor | major | false_match", "note": "", "fix": ""}],
      "not_cited": false,
      "reference_entry": {"line": 2101, "result": "ok | defect | absent", "note": ""},
      "defects": [{"n": 1, "field": "identity | locator | finding | entailment | directness | music_domain | limitations | counterevidence | manuscript | reference | full_text", "line": null, "severity": "minor | major", "current": "...", "problem": "...", "fix": "...", "fix_kind": "replace_text | replace_locator | uncount_via_review | refetch", "changes_counted": false}],
      "verdict": "ok | minor | major",
      "changes_counted": false
    }
  ],
  "totals": {"links": 0, "ok": 0, "minor": 0, "major": 0, "hash_failed": 0, "changes_counted": 0, "manuscript_checks": 0, "manuscript_non_ok": 0},
  "engineering_opportunities": [{"title": "...", "sources": [{"work_key": "...", "locator": "..."}], "gap": "...", "proposal": "..."}]
}
```

Rules checked by `reread_audit.py check`:

1. `links` holds exactly the manifest entries of the claim (same reason and work_key), each once.
2. `sha256_expected` equals the manifest `sha256`; `hash_ok` is true iff `sha256_actual == sha256_expected`.
3. `verdict` is `ok` iff `defects` is empty, else the worst defect severity (`major` > `minor`).
4. `changes_counted` equals any defect's `changes_counted`; a defect with `changes_counted` true has severity `major`.
5. Every defect has non-empty `current` (may be "(missing)"), `problem` and `fix`.
6. `hash_ok` false implies a `full_text` defect of severity `major`.
7. Every manuscript check with verdict `minor` or `major` has a non-empty `fix` and a `manuscript` defect with the
   same `line`; every line printed by `cites` for that work appears in `manuscript` (any verdict, including
   `false_match`); `not_cited` is true iff no check has a verdict other than `false_match`.
8. `totals` equal the values recomputed from `links`.
9. `engineering_opportunities` has 0..3 items, each with >= 1 source carrying `work_key` and `locator`.
10. `claim`, file name and `reader` agree; `pin` equals the manifest `_pin` commit and digest.
