# Research (MG-768)

- Decision: Self-Refine at album scale (Madaan et al. 2023, doi:10.48550/arXiv.2303.17651): generate, check as an
  album, refine the located part. Rationale: located repair beats regeneration when the error location is known.
- Decision: album checks are the existing album instruments (palette and signature after Neto et al. 2025,
  doi:10.1371/journal.pone.0316963; sequencing after Bittner et al. 2017, doi:10.5281/zenodo.1417027) - no new metric.
- Decision: held-constraint guard (reject a repair that breaks what held). Alternative: accept any net improvement
  (rejected: acceptance requires held constraints to stay held).
- Decision: seams only re-checked, never optimised (E29/E31 held-out guards).
