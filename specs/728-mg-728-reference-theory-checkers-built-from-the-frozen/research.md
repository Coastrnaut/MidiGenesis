# Research: MG-728 reference theory checkers

All Technical Context items are resolved; no NEEDS CLARIFICATION remains.

## R1. Language and dependencies

- Decision: Python 3 standard library, `python -I`.
- Rationale: a different language and code base from the C++ product checkers (prompts Q1); offline; no licence
  decision (Q2).
- Alternatives: C++ in tools/ (rejected: same language as the product, more shared-mistake risk); music21 or partitura
  (rejected: third-party, and they are sources of profile values only).

## R2. Sources read (clean-room record)

- Decision: read only docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (frozen, sha256 c89e75d8),
  docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md, the fixture data under tests/r6/theory/fixtures/
  (notes, labels, manifest), the MG-725 spec data model, the Round 6 plan entry and the R6-178 prompts. The cited works
  are used only through the definitions text (its quotes, tables and profile values); no further source was needed.
- Not read: src/theory/**, src/analysis/metric_voice.cpp, src/analysis/analysis.cpp,
  tests/oracles/metric_family_oracle.py, and the MG-725 generator scripts/experiments/validity.py (its detector
  implements the same rules; reading it would make the two implementations share mistakes).
- Rationale: procedural independence (spec User Story 3).

## R3. Where the frozen hash list lives

- Decision: in the protocol (docs/lab), a fenced block with one `<sha256>  <path>` line per file and a set hash.
- Rationale: outside the frozen directory, so changing the reference also needs a visible protocol change; one place for
  the record and the list.
- Alternatives: a hashes file inside the directory (rejected: it would hash itself).

## R4. Not-applicable reporting

- Decision: a separate `not_applicable` list in the result (rule id, tick or null, reason), never a finding.
- Rationale: definitions section 2 says such cases are reported as `not_applicable`; the finding schema has no field for
  them; the fixture labels carry `rules_not_applicable` per rule.

## R5. Default key profile and severity

- Decision: `kk` + Pearson by default; `temperley` scored too; `as` computed and marked unverified; severity `warning`
  for `key.estimate` (labels use it; not part of matching).
- Rationale: definitions 12.1 lists `as` as an unverified GAP; kk and temperley have agreed values.

## R6. Repository rules touched

- Decision (revised 2026-12-05, lead): place the reference in scripts/experiments/theory_reference/, inside the
  experiments exception, with no allowlist entry (the first version used tests/r6/theory/reference/ plus an allowlist
  entry, which broke the CLAUDE.md Python rule); the pins-manifest rule (class `input`) for the definitions hash literal was dropped with the move.
- Rationale: CLAUDE.md keeps Python in the experiment pipeline; this reference is the E51 second implementation (plan
  entry fixes its path). The pins manifest classes 64-hex literals under tests/ only, so the moved reference needs no rule.
