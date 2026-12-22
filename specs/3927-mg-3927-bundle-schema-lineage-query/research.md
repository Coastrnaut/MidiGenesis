# Research: MG-3927

- **Decision**: forbid extra fields. **Rationale**: tools/evidence/lineage.cpp `lineageQuery` writes exactly id,
  complete, missing and chain; a search of tests/ and docs/lab/engineering found no recorded lineage query output.
  Without it, any object holding those four names plus others (for example a future record) would still match.
- **Decision**: a test-side checker. **Rationale**: the product's JSON schema validator (src/ai/provider/structured.cpp)
  refuses `oneOf`; adding `oneOf` there would change a product path for a test need. The checker knows $ref, type,
  const, enum, required, properties, additionalProperties false, items, pattern and minimum, and reports any other
  keyword (BSS-030) so it cannot silently pass a schema it does not understand.
- **Decision**: real outputs, not hand-written samples. **Rationale**: the acceptance asks for one real output of each
  command; the lineage fixture gives all six with no network or model.
