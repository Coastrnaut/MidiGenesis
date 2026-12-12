# Research: decisions for RP-723 ledger hygiene

- **Decision**: describe the ledger as it is (v1) and give the next version only as a proposal.
  **Rationale**: the owner has not ruled (decide.md card 5); existing records stay verbatim. **Alternatives**: write
  v2 as the rule now (rejected: pre-empts the owner).
- **Decision**: keep the ledger file where it is. **Rationale**: decide card 5 recommends keeping it in place until
  the engineering merge of the cycle-8 work; moving is the owner's call. **Alternatives**: move to `.autonomy/`
  (owner ruling needed).
- **Decision**: checks are engineering asks, placed as a read-only command of the existing evidence tool or ledger
  tool. **Rationale**: tooling is C++ and CMake; research writes no code. **Alternatives**: a Python checker in the
  paper tools folder (rejected: tools folder off limits and Python tooling restricted).
- **Decision**: register conventions in one new file rather than inside the schema. **Rationale**: different readers
  (literature agents vs ledger writers). **Alternatives**: one combined file (longer, mixed audience).
- **Decision**: answer codes a-d as already used in the generated red-team register header: a rebuttal with verified
  evidence, b narrower wording, c stated concession, d drop or replace; resolve the two cross-claim inconsistencies
  named in the C10 review. **Alternatives**: new codes (rejected: breaks existing tallies).
- **Decision**: review_status codes: reviewed, accepted-as-contrary, awaiting-re-review, unreviewed (from finding
  i7658). **Alternatives**: free text (the problem being fixed).
