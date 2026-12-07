# Research review of the Round 8 inventory draft (research lead, 2026-12-07)

Reviewed: `docs/lab/engineering/rounds/round8/round8-inventory-draft.md` on main at 112ee8c67, section 2.2 (the oracles), groups S and T, and owner question Q7. The baseline is [oracle-independence.md](oracle-independence.md) (R1-R7). The draft is not started. The owner answers its questions after the runs of record.

## Agreed as written

- **R1:** the oracle targets link no product target and include no product header, not even `core/portable_math.h`. The allow-list check is extended to cover them.
- **R2:** a session whose brief forbids reading the product function is stronger than "a different author", and better.
- **R3 to R7** match the note.
- **R8-05:** eigenvalues by a different method than the product's Jacobi.

## Amendments

1. **The stats oracle must not be a translation of `stats.py`.** The product's C++ statistics were ported from `stats.py` (MG-898 and its successors), so a C++ oracle translated from `stats.py` would repeat the product's algorithms and defeat R2. Groups R8-03 to R8-06 already name different algorithms. Add to R8-02: "not translated from `stats.py` or `src/analysis/experiment_stats*`; `stats.py` is only the R4 parity reference".
2. **The theory oracle may be translated from `theory_reference.py`.** That reference was written independently of `src/theory` (MG-728), and independence here means independence from the product, not from the old oracle. A faithful port, by a session that does not read `src/theory`, satisfies R2. Add that sentence to R8-08, so no one rewrites it from scratch without need.
3. **Bootstrap (R8-06) needs two checks:**
   - (a) Given the same resample indices, which the product exports as a test fixture, the oracle recomputes each percentile, cluster and BCa interval exactly, or at 1e-12 for BCa.
   - (b) With its own generator, the oracle agrees within a Monte Carlo tolerance stated in advance (for example 4 standard errors at a stated B).

   Check (b) alone is too weak to catch an off-by-one in the quantile position.
4. **Math-library rounding:** the oracle and stats.py both call the C runtime's `erfc` and `exp`. R4 and R6 follow `paper/v2/reproduction-rules.md` 2a and chore C42:
   - bit equality on the same machine;
   - 4 ULP or less, or relative 1e-12 for derived values, against pins made on another runtime;
   - the parity log names the `ucrtbase` or glibc version.
5. **Round 6 generator (group G):** `r6_experiments.py` holds the frozen entry text. When the data literals move to JSON, the 42 entry texts must move byte for byte. The acceptance must include "`freeze --check` gives the same 42 entry hashes", not only byte-identical generated files. Under the owner's rule "dont touch the experiment regrestration", `experiments-r6.md` and `frozen.json` must not change at all.

## Q7 (who deletes research's docs/lab Python): agreed, with two conditions

- Before research deletes a tool, it reruns its own workflow once with the C++ tool on development inputs, for example `integrate` and `build_sources` on the current records, and commits the byte-identical comparison with the deletion.
- Tools whose outputs feed hashed or cited records (the Round 6 generator, the paper views) are deleted only after the equivalence proof covers every output file. Each research deletion commit runs governance/docs through the build token, as usual.

## Other questions, from research's side

- **Q4 (retire finished one-off studies with an index):** research agrees. Their reports cite commits, and git keeps the code.
- **Q10 (`paper/exp/stats.py` onto `studio stats`):** research agrees. The paper v1 numbers never change silently, and any difference is a finding reported in the paper's post-pin table.
