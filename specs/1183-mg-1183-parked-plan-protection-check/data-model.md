# Data model: MG-1183

- **ProtectedRow** (`protected.tsv`): `path<TAB>kind<TAB>reason<TAB>feature`; kind in {`file`, `folder`, `row-set`,
  `commit-section`, `pending-folder`}; `commit-section` path is `3294afcef:docs/lab/engineering/steer.md#11`;
  `pending-folder` path is `id:MG-NNNN`.
- **DeliverySet** (`delivery-set.txt`): the protected paths at delivery, one per line; includes its own path.
- **UnparkedRow** (`unparked.tsv`): `path<TAB>owner words<TAB>time EST<TAB>session`; empty at delivery.
- **WaveRow**: `path<TAB>disposition<TAB>...` per MG-1125 FR-002.
- **Finding**: `<file>:<row>: <rule>: <protected source>` with rules `wave-touches-protected`, `protected-missing`,
  `commit-unreachable`, `steer-section-missing`, `dv-handles-missing`, `parked-folder-not-listed`,
  `delivery-entry-removed`.
