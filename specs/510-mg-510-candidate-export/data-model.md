# Data model: MG-510

No workspace schema change; nothing is written to the workspace.

| Entity | Fields | Rules |
|---|---|---|
| CandidateExportRequest | version (id, branch or named version), expectedHash, directory, baseName, formats (midi, wav, bundle), audio options | at least one format; expectedHash required; directory must exist; baseName sanitized (`safeFileName`) and non-empty |
| Manifest (mg.candidate-export/1) | schema, workspace, revision, sequence, token, branch, branch_id, content_hash, score_hash, author, provider_profile/model (optional), candidate/candidate_record (assistant versions), origin_candidate/origin_candidate_hash (alternatives kept from a candidate), main_token, exported_at, instrument_set, generator, files[name, kind, bytes, sha256], bundle_entries (bundle only) | file names only; canonical JSON (sorted keys) |
| ExportedFile | name, kind (midi, wav, bundle, manifest), bytes, sha256 | |
| ExportVerification | ok, problems, revision, contentHash | reads only |
