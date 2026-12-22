# RP-291: commit ids in the research docs after the 2026-12-05 history rewrite

Research, 2026-12-22 (EST), branch research-rp291 from a84030bc2b (research/paper); `origin/main` at
e6a6f24ae1. This widens the 2026-12-12 check ([lane-d/commit-ids.md](lane-d/commit-ids.md)), which covered only the
files named by RP-187, to every research-owned file under docs/lab. Data: [rp291-commit-ids.tsv](rp291-commit-ids.tsv).

## Result

- Three old ids are left, in 11 places in 8 files. All 8 files are dated records, so no id was re-pointed and **no
  existing file was changed**.
- Two of the three have a known new id. The third (`d9ce8b0a`) has none.
- No research-owned frozen file cites an old id.

| Old id | New id | Places (all under docs/lab) | Why unchanged |
|---|---|---|---|
| `6e97dd06` (paper pin) | known, not listed | idea-inventory/merged/audit-calib/packet.md:1332 | sealed audit packet; its hash is in SEAL.txt beside it |
| | | research-review-audit/agents-1210b/b148-alloc-cross-review.md:68 | dated review, 2026-12-10 |
| | | research-review-audit/agents-1210b/b18-method10-callers.md:72 | dated audit |
| | | research-review-audit/xc27-check.md:23 | dated check, 2026-12-12; already gives both ids on the line |
| `a7b6f391` (merge of soft genre ranges, 2026-12-03) | known, not listed | idea-inventory/merged/ideas.tsv:2631 | final merge of 2026-12-11 |
| | | idea-inventory/parts/overlap-001/ideas.tsv:33 | input part of that merge |
| | | idea-inventory/review-a/research-a-review-04.tsv:96 | finished review table |
| `d9ce8b0a` | none | eng-support/gate-time-profile.md:475 and :476 (twice each) | dated study, 2026-12-03 |

`d9ce8b0a` is the source revision in a gate log of 2026-11-30 (MG-126, 20261130T044808Z). It is in no commit here, and
RP-187 passed over it on 2026-12-05 when it re-pointed that file, so it was probably not in the map. Its new id is open.

Engineering's own specs/215-mg-215-genre-specialist/amendments/001.md (lines 6 and 8) also still cites `a7b6f391`, which is
where the inventory rows took it from. It is a gated folder and was not touched.

## Where the new ids come from

No commit map was found. The ledger item gives no path for it; docs/lab/paper/README.md:287 says it was deleted on
2026-12-05, while lane-d/commit-ids.md says engineering kept a copy outside the repository. A search by file name in the
engineering folders beside the repository (four levels deep) found none. The two new ids were read from the old and new
lines of the 2026-12-05 re-pointing commits, which give 730 old-to-new pairs with no conflict. Every other unresolved
token was compared with those pairs: only these two matched. The second also has the subject and date that the MG-215
amendment quotes for its old id.

RP-187 (FR-004) ruled that no pair of old and new ids is committed. The two new ids are therefore left out here and kept in
research's working folder outside the repository.

## Counts

A token is 7 to 40 lowercase hexadecimal characters not touching another letter or digit. 3,039 files were listed, 20 of
them binary and skipped. Each token was looked up with `git cat-file` (type only), and commits were then tested against the
branches.

| Class | Detail | Distinct ids | Places |
|---|---|---:|---:|
| Exists now | on origin/main | 2,321 | 38,399 |
| | on origin/research/paper only | 119 | 6,636 |
| | on another remote branch only | 13 | 16 |
| | on a local branch only, not on GitHub | 12 | 1,048 |
| | on no branch or ref | 4 | 4 |
| Old, new id known | | 2 | 7 |
| Old, no mapping | | 1 | 4 |
| Not a commit here | git blob or tree id | 4,083 | 17,931 |
| | file hash (start of a longer hash, or shortened with an ellipsis) | 1,598 | 4,107 |
| | URL, DOI or UUID part | 563 | 1,279 |
| | hash, fingerprint, session id or article number, read in context | 398 | 545 |
| | length 13 to 39 | 201 | 240 |
| | commit in MidiGenesis-out or MG-doc | 62 | 444 |
| | commit of another project or of a clone that was never pushed | 7 | 9 |
| | digits only, or a number such as 6.1e-05 | 9,146 | 25,892 |

The TSV has one row per id, with all places for the three old ids and the first two places for the rest. It leaves out the
blob ids and the digits-only tokens that are not commits.

## Side findings (nothing changed)

1. docs/lab/paper/manuscript.md:2233-2234 says that the frozen preregistration and the X8 analysis plan keep the
   pre-rewrite id. They do not: preregistration.json:7 and exp/x8-plan.md:17 both cite the new id since the later change
   on 2026-12-05 (paper/README.md:287-290). Corrected the same day. The evidence text of RP-187 in the paper
   ledger has the same outdated statement.
2. 16 cited commits are not on GitHub. Four are on no branch and will disappear when git cleans up: `2872d272f`,
   `84f8c3def` (macos.md:3179), `596f96d92` (closing-tally/claude-e1-certificate.tsv:2074) and `86994c1a4`
   (paper/v2/equivalence-checklist.md:207). The other 12 are held only by local branches, mainly `k4/p1-stream`; they
   include the build commits of the paid runs (`65bcd68d7`, `0a05f7f21`, `8555d5e46`). Do not delete those branches.
3. idea-inventory/parts/w4-s23/receipts.tsv:14 has a typing error in a blob id: `28ec283c...` should be `28eb283c...`.

## Recorded hashes

No existing file changed, so no recorded hash is out of date because of this check and none was refreshed.

## Closing RP-291

- **Accepted by the research lead, 2026-12-22:** the three ids stay as they are in dated records, with this page as the
  pointer. The record rule comes before the acceptance text's "every id".
- **The map:** no copy is tracked, so there is nothing to delete in the repository. Any copy kept outside it is
  engineering's.

## Limits

- Paths with a sealed or restricted name were left out before reading, and docs/lab/engineering
  was not scanned.
- Of the 398 tokens read in context, the 260 in the strategies catalogue (a 12-character fingerprint column) were
  checked by sample, not one by one.
- An old id with no commit word near it, outside the 730 known pairs, could still be counted as a file hash.
- Whether a cited commit supports the sentence that cites it was not checked.
