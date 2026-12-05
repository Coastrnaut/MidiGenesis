# Data model: MG-840

- Ledger record (read): id, state, spec_path, source_revision, notes, wording_note {source_revision, blobs}, started_utc.
- Plan entry (read): `#### MG-NNN — name` heading + `**Dependency:** ... **Spec slug:** slug. ` line -> id, name, slug,
  spec_path = specs/NNN-slug.
- started.json (written once): {"id", "started_utc"} (json.dumps indent 2, LF).
- feature.json (written): {"feature_directory": spec_path}.
- Finding (premerge): code (STALE, UNTICKED, FROZEN-DRIFT, AMENDMENT-UNREFERENCED, NO-REVISION), id, path, detail.
- Generated kind: kind, path, regeneration command.
- Proposal (read): format, historical_count, new_count, cumulative_count, mg_order, batches, features[id, name, phase,
  predecessors, slug, scope, acceptance, speckit_prompts, proposal-only keys].
- Id map (read/written on copies): format, first, count, experiments_r6_sha256, frozen_count, amendments[name, date,
  provenance, first, last, count], features[r6, mg, batch, name, proposal-only keys].
- Amendment (data): name, date, provenance, map pairs or open R6 range.
