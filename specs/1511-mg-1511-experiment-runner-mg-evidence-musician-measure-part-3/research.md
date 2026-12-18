# Research: Library export batch counts (MG-1511)

## Song state

- Decision: Use mg::factory::checkRecord (state, problems) plus a scan of events.jsonl for the last result outcome and the last `step` event named `midi`.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Re-implementing the chain reader (duplicates MG-3659 logic).

## Commit

- Decision: Write into `LIB/.<name>.partial`, check every copied sha256, then std::filesystem::rename to `LIB/<name>`.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Write in place (a crash leaves a half batch under the final name).

## Batch name

- Decision: Default `batch-<UTC YYYYMMDDTHHMMSSZ>`; names limited to letters, digits, `-`, `_`, `.`.
- Rationale: it uses the product's own reader and keeps one source of truth.
- Alternatives considered: Numbered batches (needs a lock).
