# Data model: Citation integrity check (MG-663)

## Link use

| Field | Meaning |
|---|---|
| claim, reason | `C07`, `C07-R2` |
| kind | `link` or `contrary` |
| work_key | normalised (`norm_key`) |
| verdict | `counted`, `not_counted`, `partial`, `rejected`, `unreviewed`, `contrary` or a raw review verdict |

Rule: counted iff `countable(review)` and access `full_text` and the work is not yet counted in that reason.

## Register record (read from sources.json `works[]`)

`work_key`, `doi`, `arxiv`, `cache_file`, `cache_sha256`, `cache_sha256_all`, `cache_status`, `compared_system`,
`used_in[].verdict`.

Cache status (this check): `hash-verified` | `hash-mismatch` (fail) | `file absent` | `name-only` | `not-cached`;
whole check `cache absent` when no cache directory exists.

## Manuscript identifier

| Field | Meaning |
|---|---|
| kind | `doi`, `arxiv`, `key` |
| id | normalised identifier |
| lines | sorted manuscript line numbers |
| status | `ok`, `exempt` (with `reason`), `bib-gap` (fail), `register-gap` (fail), `missing` (fail) |

## Integrity report (`mg.r6.citation_integrity/1`)

```text
{schema, ok: true,
 result: {outcome: pass|fail,
          checks: {recount: {status, recomputed{...}, recorded{...}, sources_md_counted, differences[],
                             reference{brief, current, difference}, per_reason{}, provenance_gated{...},
                             orphan_reviews[]},
                   cache_hashes: {status: pass|fail|absent, cache_dir, counts{}, records[]},
                   keys: {status, counts{}, identifiers[]}}},
 inputs: [{path, sha256}], run: {paper_dir, pdf_dir, rule_file, rule_sha256, reference_counted}}
```

State: each check status is `pass` or `fail` (`absent` only for cache_hashes); outcome = `fail` iff any check is `fail`.
