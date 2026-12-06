# Research: Per-table lineage records (PROV)

## Decision: PROV-JSON without a library

- **Rationale**: the W3C PROV-JSON member submission (2013) is a plain JSON layout (prefix, entity, activity, used,
  wasGeneratedBy, wasDerivedFrom keyed by identifiers); the standard library writes it; no dependency to vet
  (clarification Q1).
- **Alternatives**: the `prov` Python package (third-party dependency, not allowed in `python -I` stdlib-only tooling);
  PROV-N text (less tool support for checking).

## Decision: hashes from the bundle only

- **Rationale**: the bundle is the citable object (MG-791 content root); a chain checked against it is checked against
  what the paper cites (Pimentel et al. 2019, doi:10.1145/3311955: provenance must be tied to the captured artefacts).
- **Alternatives**: reading the run folder (mutable; could disagree with the bundle).

## Decision: explicit completeness walk plus hash comparison

- **Rationale**: a rebuild-and-diff check would detect changes but not say which link is missing; the walk names the
  missing link per table (the failure the plan names: an incomplete chain must never pass).

## Sources

- W3C PROV-DM Recommendation (2013), https://www.w3.org/TR/prov-dm/; PROV-JSON member submission (2013).
- Moreau, L. et al. (2011). The Open Provenance Model core specification. FGCS 27(6). doi:10.1016/j.future.2010.07.005.
- Pimentel, J. F. et al. (2019). A survey on collecting, managing, and analyzing provenance from scripts. ACM Computing
  Surveys 52(3). doi:10.1145/3311955.
- Murta, L. et al. (2015). noWorkflow: capturing and analyzing provenance of scripts. IPAW 2014, LNCS 8628.
  doi:10.1007/978-3-319-16462-5_6.
