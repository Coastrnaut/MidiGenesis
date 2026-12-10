# CLI contract: mg_evidence kit promote family (MG-1046)

Envelope `mg.evidence.cli/1`; exits 0, 2 usage, 3 io, 5 findings, 7 refused.

| Command | Result | Refusals |
|---|---|---|
| `kit corpus check --corpus FILE` | ok | `corpus_hash`, `corpus_size`, `corpus_dup_id`, `corpus_excluded` |
| `kit corpus diff --old FILE --new FILE --out FILE` | `mg.kit.corpus_change/1` | `corpus_same_version` |
| `kit regress --base-run DIR --candidate-run DIR --out FILE` | `mg.kit.regress/1`; exit 5 if candidate has findings | `not_comparable` |
| `kit promote --input FILE --out-dir DIR [--records DIR]` | `<sha256>.json` | `claim_too_broad`, `schema`, `evidence_missing`, `base_stale`, `record_exists` |
| `kit report --runs DIR... --out FILE` | `mg.kit.report/1` | none |

`kit plan` (MG-1043) gains the refusals `corpus_unknown` and `withheld_tuning`.
