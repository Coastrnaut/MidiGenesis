# Evidence: MG-1093b targeted tests (T008)

Slot-2 Release build (full), round8/mg-1079b-followups at 7abae09b5, 2026-12-10, through the tokens.

| Test | Result |
|------|--------|
| core.r8_reliability_paths_contain, _links (dangling link outside in both case modes), _root, _device_names, _unicode, _unicode_cut | Passed (findings 1-4 now expectations) |
| core.r8_reliability_paths_round_trip (218 names exported then imported, 218 accepted, none a device name) | Passed |
| every test matching export, archive, campaign, library, studio_album (134 with the MG-1079b/1031b set) | Passed except cli.r6_audit_export (below); 2 MusicXML XSD tests skipped (no validator) |

cli.r6_audit_export fails only in this slot's checkout: `.gitattributes` line 61 still names
`tests/r6/audit/export.golden.jsonl -text`, but MG-1033 moved the file to `tests/ai/audit/export.golden.jsonl`, so
`core.autocrlf=true` checks it out with CRLF. The same check passes against the committed LF bytes
(`git show HEAD:tests/ai/audit/export.golden.jsonl`, golden sha256 2365056d...). Not caused by this group; reported to
the lead (one-line .gitattributes path fix in MG-1033's area).

User-visible changes check: every row of spec.md "User-visible changes" is exercised by paths_device_names,
paths_round_trip, paths_unicode_cut or paths_links; test_export (existing safeFileName expectations) passes unchanged.

## Governance and docs (whole group: MG-1079b, MG-1031b, MG-1093b)

`ctest -R "^(governance|docs)\."` on the same build: 420 tests, 408 passed, 2 skipped (corpus census, stored-corpus
critique: no corpus in the slot), 10 failed, all in the lead's known-failure list for this round8 base
(r6_evidence_build_record, r8_source_paths, r8_loc_census, r6_studio_client_catalog, r8_module_edges,
r6_cli_reference_complete, r6_studio_catalog_docs, r8_repo_check_subcommands, r6_studio_cli_reference,
r8_dispositions). None of their reported defects names a file of this group (module edges: analysis->arrange,
shell->analysis, shell->midi; loc census: 25 unclassified paths outside this group).
