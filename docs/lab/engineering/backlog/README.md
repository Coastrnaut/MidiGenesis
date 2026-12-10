# Backlog coverage index

`coverage-index.tsv` is the one living coverage index of the backlog (steer.md section 7; closure item CR-11). The
lead is its only writer.

- **Source:** research's `docs/lab/research-review-audit/agents-1210b/b104-coverage-rows.tsv` at commit 922ac9de4,
  copied byte for byte (`git show 922ac9de4:<path>`).
- **SHA-256:** `c1a75feab709cced0c8cc61d28046a0cff5d78158ed5716849a505097a48a63c` (kept `-text` in .gitattributes so
  checkout never changes its line endings).
- **Size:** 323 rows plus one header row.
- **Columns:** source_id, requirement, split_alias_of, canonical, disposition, acceptance, role, evidence_status,
  predecessors, start_label, owner_approval.
- **Count note:** register: merge 24, close 0 (per b103; corrects 93335f23b's 23/1).

The TSV itself is never edited in place to carry notes; corrections go in this README or in a later byte-exact copy
from research with its new source commit and hash. The governance count check named in steer.md section 7 does not
exist yet.
