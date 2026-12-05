## Differential run: generated ledger pages (MG-839)

Python generators vs mg_ledger on separate scratch copies of the ledger; files compared by SHA-256 (first 16 hex digits shown). Revision `e410f4f3a4b369887e4a8912e76ac5d660e3e561`.

| Case | feature-evidence.md | owner-review.md | baseline.md | reconciliation.json | Verdict |
|---|---|---|---|---|---|
| real | `c016ca8cc2fe50bd` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 01-blocked-failed | `a79fd304bd3c09f8` | `2af567ec1befca4a` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 02-real-validation | `8feac3f1564c6b09` | `416cf128ea4fb7d0` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 03-evidence-missing | `f2f5cf7dd28f7438` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 04-notes | `f1cc5001c53e3741` | `49acfa25c9d4969e` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 05-checks | `4d087d660b7e5394` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 06-spec-and-names | `7390ba9d6972da29` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 07-no-round4 | `999f9ba5baec1f20` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 08-history-blocked | `35f0bf28bc443780` | `003d9984bfb81951` | `32fda8d7cea9fffa` | `27c0970bfb21bcc3` | SAME |
| 09-custom-state | `3545f0f001f4eb0b` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 10-header-fields | `8190106ff28e954c` | `0e5bfa36a30836b8` | `1232c1a04d56a0f9` | `09a94fcf1eb5a193` | SAME |
| 11-active-gap | `bce26d3378f8fd7c` | `0e5bfa36a30836b8` | `fb9e30e89863329e` | `bd47e7a452e35e24` | SAME |

| Mode (real tree) | Python exit | mg_ledger exit | stdout bytes | Verdict |
|---|---|---|---|---|
| evidence_check | 1 | 1 | 0 | SAME |
| evidence_stdout | 0 | 0 | 267126 | SAME |
| owner_review_check | 0 | 0 | 24 | SAME |
| owner_review_print | 0 | 0 | 35046 | SAME |
| owner_review_check_edited | 1 | 1 | 107 | SAME |

