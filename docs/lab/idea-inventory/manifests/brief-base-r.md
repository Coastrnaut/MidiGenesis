RECEIPTS ADDENDUM (owner direction via PM 12-11 ~13:05: two-reader discovery, Claude and Codex each read the pinned corpus). This overrides the earlier briefs where they differ.
- PIN: commit f91f77541 (research-review-audit is byte-identical between 456df5f31 and f91f77541). Read with `git show f91f77541:<path>`; blob = `git rev-parse f91f77541:<path>`.
- NO credit for schema-only or free-text-only reads. Every non-deferred file is read in context, in line ranges, and the receipt records exactly which ranges were read. For data files (json/csv/jsonl/tsv): read every record type, every free-text field and every anomaly row (errors, refusals, nulls, odd values) in context, and record the ranges.
- FOCUS: what a musician can generate, edit, hear, recover or export with MidiGenesis. For experiment material, extract observed product behaviour, failure modes, lost musical intent and limits of the resulting MIDI, each with build, arm, denominator and evidence type (observed result | protocol | empty table | inference). EXCLUDE funding and spend proposals (no idea rows for them).
- Outcome-bearing files stay deferred (coverage row only), as before.
- NEVER open any file named codex-wave-*.tsv.
- OUTPUT per part, in addition to coverage.tsv / ideas.tsv / missing.md: receipts.tsv, tab-separated, header once:
  pin<TAB>path<TAB>blob<TAB>line_ranges_read<TAB>interpretation(one line: what the file is)<TAB>ideas(ids or "none: <one-line reason>")
  and in ideas.tsv add four columns after evidence: source_lines<TAB>affected_workflow(generate|edit|hear|recover|export|other: ...)<TAB>nearest_existing_behaviour<TAB>disproof_example(a concrete check that would show the idea is already met or wrong).
