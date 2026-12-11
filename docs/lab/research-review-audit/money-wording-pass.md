# Money wording pass on the manuscript (2026-12-09)

Scope: `docs/lab/paper/manuscript.md` only. Goal: write every money figure as "N USD" and name the later study
"400 USD study" everywhere. No number changed.

## Hashes

The three edits were picked up by commit d0266fbfe (a `git commit -a` on another task), so the before state is
`d0266fbfe~1` and the after state is d0266fbfe, which matches the working copy. Hashes are of the CRLF working-copy
form (the repository stores the file with LF under `core.autocrlf=true`; LF blob hashes `a09b7976...` before and
`0d40e5cf...` after).

| | State | sha256 (CRLF working copy) |
|---|---|---|
| Before | `d0266fbfe~1` | `7bf2b2c5d010ee7a4a9f39845e15169b7ab7bf163fe223f545902e58a0c59edc` |
| After | d0266fbfe and working copy | `648ee1e8db38ad17ded38affab4c47318682f60f6b059b32b10dfb63dcc325b5` |

## Changed lines (3, against d0266fbfe~1)

| Line | Before | After |
|---|---|---|
| 1103 | `... a fresh test set for the $400 study. ...` | `... a fresh test set for the 400 USD study. ...` |
| 1105 | `The "$400 study" is the later 400 USD study named in the abstract.` | `The "400 USD study" is the later study named in the abstract.` |
| 1109 | `## 10. What the $400 study should test` | `## 10. What the 400 USD study should test` |

Line 1105 drops the second "400 USD" so the sentence does not define the name by itself; the meaning is unchanged.

## Money figures checked (no change needed)

All other money figures already use "N USD": lines 11, 22, 69, 880, 1135, 1163 ("400 USD study" / "400 USD cap"),
843 ("1.00 USD margin"), 1145, 1149-1152 ("0 USD"), 1157-1158 ("about 45 USD per album pair", split across the line
break). After the pass the manuscript contains no `$` character.

## Invariants after the pass

- Lines: 1334 before and after; every line ends in CRLF (1334 CRLF, 1334 LF).
- Exactly one line equal to `## 5. Results`; zero `r6:` markers; zero HTML comments; zero `[@key]` citations.
- Identifier count with the DOI and arXiv regexes of `scripts/experiments/citations.py` (`DOI_RE` + `ARXIV_RE`;
  there is no `docs/lab/paper/tools/citations.py`): 158 before, 158 after.

## Not changed

The heading's old wording ("What the $400 study should test") still appears in the historical audit records
`rev06-16-internal-paper-plan.md`, `rev16-split-log.md` and `rev16-split-map.md` in this folder. They record the
earlier text and were left as written. No manuscript link uses the heading anchor.
