# MG-1154 fail-first evidence

- empty free-text list: exit 1, 859 'unlisted free-text field' failures (the coverage walk fails by name before the list exists)
- spy self-check: the planted-send switch makes the case fail (spy_sends=1); kept as a negative sub-case in every run
- walk self-check: an extra string field in a scratch copy of edit-ops.schema.json is reported as unlisted
- before the hash and CLI-identity masking, 9 typed comparisons failed (title text is hashed into mgl.source_sha256; the CLI mints new ids per run); both are differences by design, not effects of the planted text
