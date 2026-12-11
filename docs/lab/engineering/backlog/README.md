# Backlog coverage index

`coverage-index.tsv` is the one living coverage index of the backlog (steer.md section 7; closure item CR-11). The
lead is its only writer.

- **Source:** research's `docs/lab/research-review-audit/agents-1210b/b104-coverage-rows.tsv` at commit 922ac9de4
  (sha256 `c1a75feab709cced0c8cc61d28046a0cff5d78158ed5716849a505097a48a63c`, 323 rows: R19 40, register 102, RP 181),
  copied byte for byte, then merged with research's RP-209 delta
  `docs/lab/research-review-audit/rp-209/research-rows-delta.tsv` (research/paper 9aeddb55b, sha256
  `e25dac8e440e15a1d1f41510ba7450cc6898e3f0248f3eca0a1311c678ed29ca`, 104 rows) by source id: the three rows it
  refreshes (REG:L-07, R19-37, RP-031) are replaced in place and its 101 new rows (RP-188..238 and 50 RT: red-team
  rows) are appended in the delta's order.
- **Current SHA-256:** `6571e5f895ba2647a89f89480966bbc4f799a088ab81869450b30c857f134d02` (kept `-text` in
  .gitattributes so checkout never changes its line endings).
- **Size:** 424 rows plus one header row: R19 40, register (REG:) 102, RP 232, RT 50. CTest
  `governance.coverage_index_counts` checks these counts.
- **Columns:** source_id, requirement, split_alias_of, canonical, disposition, acceptance, role, evidence_status,
  predecessors, start_label, owner_approval.
- **Count note:** register: merge 24, close 0 (per b103; corrects 93335f23b's 23/1).

The TSV itself is never edited in place to carry notes; corrections go in this README or in a later byte-exact copy
from research with its new source commit and hash. 