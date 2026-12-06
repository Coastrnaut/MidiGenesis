# Research: MG-808 (E51)

## R1 Product calls
- Decision: voice rules via `studio theory check --notes FILE --rules <voice rules>`; cad.type via
  `studio theory check --input <passage MGL> --rules cad.type`, chord_map reading (notes input reports cadence
  not applicable; the fixture SMF has no chord map or phrase end: measured 2026-12-06 on cd.hc-chorale-k02min-0197,
  SMF not applicable `no_chord_map`, MGL gives HC at 5760 on S, B).
- Rationale: the MG-757 contract; measured on the slot build (we-6b: cadence `notes_input` not applicable).

## R2 Reference and brute force in-process
- Decision: import theory_reference.py by path and validity.detect (runner puts scripts/experiments on sys.path).
- Rationale: the reference is frozen by hash; the analysis may not start processes.

## R3 Candidate locations (controls, kappa)
- Decision: the candidate set of a rule on a passage is the union of labelled locations (expected, plus the planted
  location of a hard negative) and every location any of product, reference or detector flags.
- Rationale: E51 names "all candidate locations"; this union is finite and checker-independent of the controls.

## R4 Kappa
- Decision: Cohen's kappa computed in the analysis (two raters, binary flag per candidate) until MG-721 ships a
  validated `cohen_kappa`; bootstrap via stats.cluster_bootstrap_ci over passages.
- Alternatives: wait for MG-721 (rejected for the pre-build; the run of record waits anyway).

## R5 Split materialisation
- Decision: SPLIT = "test" in the frozen analysis; `validity.generate("test", defs)` into the run folder, each group
  checked against manifest["test"]["groups"][g]["sha256"]; tests set SPLIT = "dev" (committed files).
