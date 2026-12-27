# Research: MG-2701

- R1 Identity key. Decision: notes only (pitch, start, length, velocity per track). Rationale: the ledger's "byte-identical candidates"; `compositionSha256` (transform_suite.h:53) also hashes metadata, so two renders with different names would differ. Alternative: invariant fingerprint equality (rejected: transposed copies would merge).
- R2 Suppression basis. Decision: MG-743 resemblance. Rationale: AC-3 asks for a valid musical similarity; the MG-274 archive uses objective vectors (ranking.h ArchiveDecision). The archive is not changed.
- R3 Copy transforms. Decision: whole-song transforms in the check's fixture builder, written as MGL once and committed. Rationale: transform_suite plants motif-level transforms; flag rates need whole-song copies. The MG-743 invariance table shows re_rhythm keeps contour at 1.0 and lowers interval, consistent with SC-003.
- R4 CHART: no metric or CHART input is read or changed.
