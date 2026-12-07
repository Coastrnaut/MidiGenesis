# Round 8 design note: keeping C++ oracles independent (research lead, 2026-12-07)

Status: design note for Round 8. Round 8 starts only after the Round 6 runs of record (owner, relayed by the PM on 2026-12-07: "ill go with your recommendation, after the runs"). Nothing here changes Round 7, the freeze or the evidence window. These rules extend T1 in [../paper/v2/equivalence-checklist.md](../paper/v2/equivalence-checklist.md) section 6.1, including the shared-library ruling there for MG-967.

## 1. What an oracle is here

An oracle computes an expected value that product code is checked against. Round 8 moves three oracles from Python to C++:

| Oracle | Checks | Today |
|---|---|---|
| stats parity oracle | the C++ statistics in `mg_evidence` and studio (Holm, exact Wilcoxon, Hodges-Lehmann, bootstrap, the R6-127 validated methods) | `scripts/experiments/stats.py` |
| `theory_reference` | the theory checker, key estimation and chord labels in `src/theory` | independent Python reference |
| the residual per-entry Python | the internal behaviour of the 41 entry analyses (`docs/lab/round7/residual-python-baseline.md`) | small Python files per entry |

What makes an oracle worth having is that it can be wrong in a different way from the code it checks. Moving it into C++ must keep that property.

## 2. Rules

- **R1 Separate code.** The oracle lives in its own target, for example `mg_oracle_stats` or `mg_oracle_theory`. It links no product target (`mg_core`, `mg_evidence`, studio, workspace) and includes no product header. It may use only the standard library, third-party numerical code that the product does not use for the same computation, and test support. The governance allow-list check of 6.1 covers it. A planted include of a product header must fail.
- **R2 Separate method where one exists.** Where a second method exists, the oracle uses a different algorithm from the product:
  - exact Wilcoxon by full enumeration or a separate recursion, if the product uses the shift algorithm;
  - Holm by sorting and stepping, written separately;
  - the bootstrap with a fixed, separately seeded reference generator and a stated tolerance;
  - key estimation by a different, documented profile method.

  If only one practical method exists, the oracle is written from the paper or standard reference (cited in the file), not from the product source, by an author who did not write the product function. The spec says which case applies.
- **R3 Goldens anchor both.** Every oracle carries hand-checked goldens: small inputs whose correct outputs come from a published table, a worked example in the cited source, or a hand calculation written into the test. These are pinned by sha256. Oracle and product must both reproduce the goldens. Agreeing with each other is not enough.
- **R4 Parity against the old Python first.** Before a Python oracle is removed, the C++ oracle and the Python oracle agree on all D, S and P inputs and on the goldens, within the stated tolerance. A planted wrong product value is caught by both. This uses the equivalence checklist's M-4 conditions, with D, S and P inputs only.
- **R5 No shared constants or tables.** Critical values, tie-correction tables, key profiles and chord vocabularies are written into the oracle from the cited source. They are never imported from product data files. If the two disagree, that is a finding to report, not a reason to copy the product's table.
- **R6 Tolerances are stated in advance.** Exact methods must match exactly. Floating-point methods match within a tolerance named in the spec (for example 1e-9, as in T3), never widened after a failure.
- **R7 Independent review.** The oracle's spec is reviewed by research before implement. The review checks R1-R6 and the cited sources, and confirms the goldens by hand on a sample.

## 3. Per oracle

- **Stats.** R2 alternatives exist for every R6-127 method, so this is the separate-algorithm case. The goldens come from published tables: exact Wilcoxon critical values, a worked Holm example, and a Hodges-Lehmann example from a textbook. `governance.r6_stats_parity` moves to the C++ oracle only after R4 passes for every method.
- **theory_reference.** The labelling rules come from the music-theory sources already cited in the reference. Key profiles are written in from the published profile tables (R5). The goldens are hand-labelled progressions and keys.
- **Residual per-entry Python.** These are not oracles. They are tests of internal behaviour (module attributes, internal calls). In C++ they become tests of the entry's own functions through its public interface plus planted fixture files, following T2 and T3. A residual assertion that needs internal access stays a C++ unit test of that function, and its expected values are written by hand.

## 4. What research needs from engineering in each Round 8 spec

- The oracle target's allow-list.
- Which R2 case applies, with the cited sources.
- The golden table with its sha256.
- The R4 parity log, and the mutation log showing each planted case caught by both.
