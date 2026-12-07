# Data model: MG-952

- **Result page** (result.md): the render_md lines. Header `# Result Exx (mode run)`, entry sha256, weight, family and
  moves, support predicate, then the branch block (not_run, not_estimable with coverage, or estimate block with
  interval, raw p, MDE, equivalence margin, equivalence, paper consequence), then the exclusions line. LF line ends,
  no final newline beyond the joined last empty element (as "\n".join(lines) ends with an empty line).
- **Wording finding**: {line: int, rule: overclaim | unadjusted_significant | null_without_margin | null_without_mde,
  text}. Sorted by line.
- **Deviation file** (deviations.md): `# Deviations Exx`, blank line, `- <deviation>` lines or `none`, optional
  `## Notes` block, then the generated section from `<!-- mg-deviation-report:begin -->` to
  `<!-- mg-deviation-report:end -->`, merged by merge_section.
- **Manifest** (manifest.json): MG-951's document plus raw_tables ({"raw.json": sha256} | {"not_representable":
  reason} | absent). write_json form.
- **Runner record** (`--evidence-dir`/runner-run.json): command (declared 5.3), exit_code, outcome, files_sha256 {five
  run files}, revision (driving commit).
