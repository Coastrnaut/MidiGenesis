# Data model: MG-471 Provenance badges

Derived read models only.

- **AuthorKind**: `Person | Claude | Qwen | LocalModel | Algorithmic | Mock | Replay | UnknownProvider | System` (words: person, Claude, Qwen, local model, algorithmic, mock, replay, unknown provider, system).
- **ProvenanceBadge**: `kind`, `role`, `model` (empty for mock/replay/algorithmic/person/system or when not recorded), `version` (from the label), `profile`, `evidence` (which records); `realModel()` true only for Claude/Qwen/local model; `text()`, `shortText()`.
- **ProposalDetail.auditRecords** (MG-455, additive): linked `ws::ProviderAuditRecord` rows in sequence order.
- **TaskLastResult.badge** (MG-468, additive): badge text of the newest candidate.

Rules: see spec FR-003/FR-004 and clarifications.
