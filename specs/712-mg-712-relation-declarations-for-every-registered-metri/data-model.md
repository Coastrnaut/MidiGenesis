# Data model (MG-712)

- MetricRelation {relation: one of the nine keys; kind: invariant|equivariant|known-change|undeclared; map: equivariant
  map or known-change direction ("" otherwise); tolerance: absolute, >= 0, invariant only (default 1e-9); reason:
  non-empty one line}.
- MetricCard.relations: nine MetricRelation in key order (field of the MG-646 card).
- MetricRelationRow: MetricRelation + id (flat validation form).
- Validation rules: id in registry; relation in keys; kind allowed; equivariant => map; known-change => map (direction);
  reason non-empty; each (id, relation) exactly once; every (registry id, key) present.
- Table hash: sha256 hex of the canonical text, registry then key order.
