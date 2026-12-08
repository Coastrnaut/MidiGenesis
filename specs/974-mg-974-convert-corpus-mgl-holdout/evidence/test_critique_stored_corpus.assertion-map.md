old: tests/r6/corpus/critique_stored/test_critique_stored_corpus.py assertions: 30 new: tests/r6/corpus/critique_stored/critique_stored_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) (tests/governance/CMakeLists.txt, same block; registered with mg_r7_converted_test on the mg_core_tests runner with stored_builder.cpp; TIMEOUT 300, PASS_REGULAR_EXPRESSION "critique stored corpus: OK" and SKIP_REGULAR_EXPRESSION "critique stored corpus: SKIPPED \(local evidence not available" kept)

Counting rule: one site per `self.assert*` call (29 sites), plus the raising step of the old corpus read (`L.load()`
at line 36, raised on a loader refusal); a call inside a loop (lines 74, 75, 81, 82, 87, 94, 96, 100) is counted once.
Subject: the old test imported scripts/experiments/corpus.py and stored_subset.py in process; the new program reads the
records through `midigenesis_studio_core studio corpus read` (MG-913) as a subprocess and builds, validates and reads
items with the test-only port stored_builder.cpp (stored_subset.py stays for E48). Rows whose condition is copied over
that port are `exact`; rows whose scan or call changed form are `equivalent`. Skip: both sides compute corpus.py
`missing_local_sources()` first and, when any listed recorded source is absent, print the byte-identical line
`critique stored corpus: SKIPPED (local evidence not available: <n> recorded source(s), first <path>)` and exit 0 before
any check runs. The new program stops after CS-001 or CS-002 fails (nothing else can be read); otherwise every check
runs.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 36 | `L.load()` raised on a loader refusal (now: the `studio corpus read` reply must succeed) | manifest | CS-001 | equivalent |
| 56 | "manifest.json missing" (new also requires the manifest to parse as JSON) | manifest | CS-002 | equivalent |
| 58 | "manifest differs from its regeneration; run stored_subset.py write" | manifest | CS-003 | exact |
| 62 | `S.validate(committed, corpus) == []` | manifest | CS-004 | exact |
| 66 | n_items == len(items) | manifest | CS-005 | exact |
| 67 | len(items) > 0 | manifest | CS-006 | exact |
| 68 | n_critique_texts == distinct census_row.record_id | manifest | CS-007 | exact |
| 69 | small_n_note non-blank | manifest | CS-008 | exact |
| 70 | provider_calls == 0 | manifest | CS-009 | exact |
| 71 | usd == 0 | manifest | CS-010 | exact |
| 74 | "{id}: {k} missing" for census_row, source_path, source_sha256, item_sha256, facts, label, redaction_note (loop) | manifest | CS-011 | exact |
| 75 | every label starts with "recorded " (loop) | manifest | CS-012 | exact |
| 81 | every cited id is a fact id or in unmatched_fact_ids (loop) | manifest | CS-013 | exact |
| 82 | unmatched_fact_ids == sorted(cited - fact ids) (loop) | manifest | CS-014 | exact |
| 87 | `S.item_object(it, corpus)` is a dict for every item (now: itemObject returns true and an object, a raise becomes a false return) | manifest | CS-015 | equivalent |
| 94 | every not_selected row has a non-blank reason (loop) | coverage | CS-016 | exact |
| 96 | every stage record selected or listed as ("record", id) (loop) | coverage | CS-017 | exact |
| 100 | every census source selected or listed as ("source", id) (loop) | coverage | CS-018 | exact |
| 104 | no forbidden key anywhere in the manifest | coverage | CS-019 | exact |
| 115 | planted empty facts: a problem names the item and "fact" | planted | CS-020 | exact |
| 119 | planted missing source_sha256 reported | planted | CS-021 | exact |
| 123 | planted wrong source_sha256 reported | planted | CS-022 | exact |
| 127 | planted wrong item_sha256 reported | planted | CS-023 | exact |
| 131 | planted unknown record id: a problem names the item and "census" | planted | CS-024 | exact |
| 135 | planted unknown source: a problem names the item and "census" | planted | CS-025 | exact |
| 140 | planted n_items + 1: a problem names n_items | planted | CS-026 | exact |
| 145 | `S.network_uses(stored_subset.py) == []` (now: a text scan of the builder sources stored_builder.cpp/.h for network includes) | offline | CS-027 | equivalent |
| 152 | a planted `import urllib.request` copy is caught (now: a planted `#include <winsock2.h>` copy is caught) | offline | CS-028 | equivalent |
| 155 | `L.single_reader_violations(REPO) == []` (now: corpus_single_reader_test.cmake run with cmake -P reports no reader) | offline | CS-029 | equivalent |
| 156 | the builder names no .autonomy/evidence (now: the C++ builder sources, backslashes normalised) | offline | CS-029 | equivalent |
