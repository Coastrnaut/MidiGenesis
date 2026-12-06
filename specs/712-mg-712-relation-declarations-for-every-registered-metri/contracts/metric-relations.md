# Contract: metric relation declarations (MG-712)

Schema label: `midigenesis.r6.metric_relations.v1`.

Relation keys (order): transpose, tempo_scale, time_shift:bars, time_shift:ticks, track_reorder, channel_remap,
enharmonic_respell, section_reorder, velocity_scale.

Canonical text: one line per declaration `id|relation|kind|map|tolerance|reason` (tolerance `%.17g`), registry order
then key order, LF; sha256 hex of that text is the table hash recorded in the generated document and frozen by E41.

Card JSON (as shown by `studio metrics card`, MG-730): `relations: [{relation, kind, map, tolerance, reason}]`.

Validation messages (one per defect): `<id>/<relation>: unknown metric id`, `... unknown relation`, `... unknown kind
<k>`, `... equivariant without map`, `... known-change without direction`, `... missing reason`, `... negative tolerance`, `... duplicate
declaration`, `<id>/<relation>: missing declaration`.
