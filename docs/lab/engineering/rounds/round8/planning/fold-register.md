# Round 8 fold register

Scope additions placed into existing Round 8 entries before their specify step. The plan entries in
`../round8-plan.md` are not edited mid-stream; the fold text is applied to them in the next amendment window.
Each feature's specify step cites the row here and the named source. Research owns the values in its sources:
agents copy cases verbatim, and corrections arrive only as dated research correction notes applied as specify
amendments (the pinned source files are never edited).

Sources (all on `origin/research/paper`):
- H10 = `docs/lab/research-review-audit/rev10-round8-handoff.md`
- S6 = `docs/lab/research-review-audit/s6-golden-cases.md` at a3e01b71a
- P06 = `docs/lab/research-review-audit/mg1106-port-rules-goldens.md` at 3c4062bd6
- R12 = `docs/lab/research-review-audit/rev12-construct-checks.md`
- R15 = `docs/lab/research-review-audit/rev15-fixture-scan.md` at c2ad026f7
- FB = `docs/lab/paper/findings-backlog.md` at c26ed7ecb

Owner decisions cited below were given in the PM session on 2026-12-09 and relayed verbatim by the PM.

| Fold | Into | Source | Acceptance (summary; full text in the source) | Decision |
|---|---|---|---|---|
| S-1 note-tuple layer: tuple, scaling to 480 PPQ, region rule, unclosed-note flag (today tests/oracles/fileformat/smf.cpp:182-183 throws) | MG-1037 (product compare MG-1038) | H10 §2 | planted cases of H10 §2; unclosed note ends at end of track with a flag | placements approved (PM, ~19:30) |
| S-6 SMF byte fixtures G09, G10 (384 PPQ), G14, G17 | MG-1037 | S6 | cases verbatim | as above |
| Track identity: the note tuple keys on the track-name meta text; the track index is a recorded field, never part of the key; a missing or duplicate name sets `track_id_ambiguous` and the index breaks the tie with the flag kept | MG-1037, MG-1102 | research ruling (PM relay ~20:00) | planted missing-name and duplicate-name cases | research ruling |
| S-2 + S-7 O2/O3 lock and edit-cost oracle, G01-G21, 26-row mutation log; provisional rulings (program change on a locked track is a violation; invalid output P = 0/\|L\|, E = E_max; empty lock set P = 0/0) | MG-1102 (new) | H10 §3, §8; S6 | S6 cases verbatim | "Add MG-1102 and 1103 (Recommended)" |
| S-10 controls N1-N4, P1-P3 (N1, N3 first; P1 after MG-1059) | MG-1103 (new) | H10 §11 | H10 §11 | as above |
| S-3 P, D_lock, E and round trip in kit verify | MG-1045 | H10 §4 | H10 §4 | placements approved |
| S-5 exact McNemar named in the spec | MG-1047 | H10 §6 | H10 §6 | as above |
| S-4 key part (metadata trap, modal ambiguity) | MG-1049 | H10 §5 | H10 §5 | as above |
| S-4 range, density, program, bar-count checks (chord-at-bar dropped) | MG-1050 | H10 §5 | H10 §5 | S-12 "No, not checked (Recommended)" (option B) |
| S-8 fidelity fields (lock-table hash, request-template hash, endpoint host) and checker; xref MG-1078 | MG-1044 | H10 §9 | H10 §9 | placements approved |
| FB-011 seeded interleaved per-brief arm order (bench mode records and enforces it) | MG-1043 | FB FB-011 | recorded order = master-seed permutation | placement table approved (~20:00) |
| FB-011 planted swap fails the fidelity checker | MG-1044 | FB FB-011 | planted swap fails | as above |
| FB-015 index.csv sha256 re-check command | MG-1044 | FB FB-015 | FB-015 | as above |
| FB-014 evidence record hashes all 46 release-folder files and records the Qt version string | MG-1012 | FB FB-014 | FB-014 | as above |
| FB-016 second-host reproduction of the study build (compared via MG-1012's manifest) | MG-1097 | FB FB-016 | FB-016 | as above |
| FB-017 no C-library transcendental call in src/generators outside the portable module | MG-1094 | FB FB-017 | census clean; goldens unchanged or re-pinned with a version bump | as above |
| FB-034 note that the qt-docs stubs are synthetic | MG-1094 | FB FB-034 | note present | as above |
| W3C notice for tests/fixtures/musicxml/xsd-4.0/xml.xsd in its SOURCE.md (xsd byte-unchanged) | MG-1094 | R15 | notice present, xsd unchanged | placement given (~19:10) |
| FB-019 runner within 2x of the old runner; research.r7_runner_slim passes under -j 24 first attempt, no RUN_SERIAL | MG-1009 | FB FB-019 | FB-019 | placement table approved |
| FB-025 metrics whose input is lost through SMF become not_estimable (no default 0.5) | MG-1105 | FB FB-025 | FB-025 | as above |
| REV-12 item 3, weight-profile composite on SMF: unknown units reported, no silent renormalisation | MG-1105 (new) | R12 | R12 | "Add all three (Recommended)" |
| D1 D2 D3 D4 D7 D8 D9 doc-vs-code decisions (clarify step, research reviews; D2 informs MG-1107) | MG-1105 | P06 | goldens record both values | mapping sent (~19:50) |
| REV-12 item 1, key verdict reads `defined` (empty song + C major target gives undefined); modal tonic checked | MG-1054 (+ MG-1049 oracle case) | R12 | R12 | approved |
| FB-029 third-poor key estimate reported as undefined/ambiguous at low margin | MG-1054 (+ MG-1049) | FB FB-029 | FB-029 | placement table approved |
| D5 D6 key verdict on undefined input; key-tie rule | MG-1054 (+ MG-1049) | P06 | P06 | mapping sent |
| REV-12 item 4, E41 accent_alignment cell (gap > 17.8) and progressive_trance zero-weight syncopation refused | MG-1058 | R12 | R12 | approved |
| REV-12 item 2, distinct composite names, old CLI name refused with a pointer, planted gaming case; lands only at X06 | MG-1104 (new) | R12 | repeated note must not outscore a varied melody | "Add all three (Recommended)" |
| Independent port of the composite members under R1-R7, 73 goldens + 73 planted rows | MG-1106 (new) | P06 | tolerances exact / 1e-9 / 1e-7 | as above |
| FB-024 one melody-line rule across metric families | MG-1107 (new) | FB FB-024 | FB-024 | "Add both (Recommended)" |
| FB-028 viaMgl keeps the declared mode; starts after X06 | MG-1108 (new) | FB FB-028 | cli.r6_lab_arm_minor_mode | as above |

Not placed in Round 8: FB-030 (later round); FB-032 held until E65's result. RC1-visible metric value changes land
only at X06, with a version bump where goldens change.
