# Research: cleanup lane D

## D1. What counts as a living doc
- Decision: guides, READMEs, reference pages and maps still read as current inputs. Everything dated, frozen or
  produced by an audit is a record.
- Rationale: RP-181's rule (records are never rewritten; when unsure, history) is reused.
- Alternatives: editing every line naming a missing path (rejected: rewrites records).

## D2. Stale reference scan
- Decision: scan every tracked research `.md` for repository paths beginning with a top-level folder name and for
  backticked hex commit ids; a path is stale when it is neither a file nor a folder on `origin/main`; a commit id is
  stale when git cannot find a commit for it.
- False positives removed by reading: MCP method names, placeholders, relative paths that resolve, gitignored
  folders, content-hash prefixes.
- Alternatives: link checking only (rejected: most references are code spans, not links).

## D3. Product checks reading research reference pages
- Decision: before editing a reference page, look up every code reader on `origin/main`; edit only free-text cells
  and sentences, never checked headings, rule ids or needles. Generated pages (for example `parity-report.md`) are
  not edited; their staleness goes to engineering.

## D4. Commit ids in frozen research text (RP-291)
- Decision: resolve every 9 to 40 character lowercase hex token with at least one letter in the RP-187 file list with
  `git cat-file`, then check that commits are reachable from `origin/main`.
- Finding: RP-187 already re-pointed these ids; the external map is no longer needed by research.

## D5. Which script to edit (RP-225, RP-325, RP-326)
- Decision: `b104-make-tsv.py` only. It is eligible in the RP-225 census, holds 13 of the 16 research regex calls,
  reads only committed files and git, and its output can be compared before and after on the same inputs. The b56
  and b95 checkers stay as they are (blocked by running study checks per RP-225); the other eligible scripts are
  one-off records that retire after X06.
- Small fixes only: the four regex calls that have a plain equivalent (whitespace collapse, the word "owner" test,
  two table-row tests). The remaining nine parse table cells and number ranges; rewriting them is not small and the
  script retires after X06.
- Equivalence: run before and after in the same tree, compare the written TSV and printed output byte for byte,
  then restore the committed TSV (the script overwrites it).

## D6. RP-330 move list
- Decision: recount readers of the 539 RP-237 records at this lane's commit with a plain-text full-path search over
  tracked text files (holdout paths skipped), with the same reader groups as RP-237; keep the proposed
  `docs/lab/history/<path below docs/lab>` layout.

## D7. RP-708 index layout
- Decision: propose one `songs/index.csv` per offline entry folder that holds `.mid` files, listing each file's
  path relative to the entry folder and its sha256, without moving any `.mid` (runs and manifests name the current
  paths). Readers per folder counted in both repositories.
