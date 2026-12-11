# Research decisions: RP-233

## D1. Matching
- Decision: whole word, any case, fixed words from `terms.txt` (`round`, `rounds`, `round0`..`round20`, `r5`..`r8`).
- Rationale: owner O-18:11 (no pattern syntax); whole words drop `around`, `ground`, `background`.
- Alternatives: a pattern such as `rounds?[0-9]*` (rejected: needs pattern knowledge to read).
- Limit: underscore-joined names (`r6_stats`) are not whole words; counted for information by a plain substring listing.

## D2. Recount command (one line, Git Bash, repository root)
`git grep -n -I -i -w -F -f docs/lab/research-review-audit/rp-233/terms.txt -- docs/lab ':(exclude)docs/lab/engineering/**' ':(exclude,icase)*holdout*' ':(exclude)docs/lab/research-review-audit/rp-189/**' ':(exclude)docs/lab/research-review-audit/rp-233/**' | wc -l`
Path count: the same listing as RP-189 piped to `grep -i -w -F -f .../terms.txt | wc -l`.
The README gives both as one line joined by `;`.

## D3. Classification order (first rule that applies wins)
1. registration: file on the repath.cpp list (RP-189 class registered).
2. frozen-json-named: path named inside a tracked `*frozen.json` (RP-189 protected_reason "named by").
3. hash-pin: RP-189 class frozen (a9 Q3-Q15).
4. deviations: file name `deviations.md` or `deviation-log.md`.
5. this-inventory: RP-189 or RP-233 outputs (excluded from the recount; listed for completeness only if tracked).
6. parked: RP-189 class parked (`docs/lab/process/documentation-modernization.md`, owner 18:19).
6b. dated-record: RP-189 class dated-record.
7. literature-review-round: path under `docs/lab/paper/evidence/literature/` or `docs/lab/paper/archive/`, or the line
   contains "review round", "review-round" or "rereview".
8. gated-spec (path rows only): full path appears in a tracked file under `specs/NNN-mg-*`.
9. frozen-name: the match sits inside the name of a kept path (`experiments-r6.md`, `round6/experiments-r6.md`,
   `rounds/round6/claim-table-rules.md`, `rounds/round6/contracts/`, the kept file names of the allow-list).
10. python-round: `.py` file line containing `round(`.
11. english-round: line containing "round trip", "round-trip", "round-robin", "round robin", "round number",
    "round up", "round down", "rounded".
12. otherwise live.

## D4. Parked records
- Decision: add reason `parked` (owner 18:19) for `docs/lab/process/documentation-modernization.md`; the spec's reason
  list is extended accordingly (spec Terms updated).

## D5. Records not to be read
- `docs/lab/research-review-audit/rulings-2026-12-10.md` is not read. Its matches are taken with `git grep -n -o`
  (line number and matched word only, no line text) and classified by the file rule (dated-record). No inventory row
  carries line text for any file (the TSV has no text column).

## D6. Allow-list form
- `allow-list.tsv`: header line, then `kind<TAB>value<TAB>reason`; kind `file` (one path), `folder` (path prefix ending
  in `/`), `name` (a kept file or folder name that may appear in any text). Folders are used where every file under
  them is kept for the same reason (for example `docs/lab/research-review-audit/`, `docs/lab/paper/evidence/literature/`).
