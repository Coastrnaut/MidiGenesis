old: tests/r6/e31/test_e31.py assertions: 35 new: tests/r6/e31/test_e31.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E31` (subprocess), fed the recorded run folders of
tests/r6/e31/recorded/ (the step list's recording of the old simulated studio through the MG-937 harness), and the
bounded real dry run in tests/r6/e31/test_e31_dry_run.cpp. New source for map-lint:
`tests/r6/e31/test_e31.cpp;tests/r6/e31/test_e31_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site
(the simulated studio's asserts included). Retired ids (kRetired in test_e31.cpp, no new assertion): E31-030 for the
simulated studio's own asserts (the fake studio is removed; the recorded calls are the step list's real call plan),
E31-033 for the step list's brief derivation (Python step-list code, checked by research.r7_equiv_e31), E31-064 for the
simulated song store (the kept-song count is now E31-060 on the recorded export calls).
Added check with no old assertion (T023, spec clarification on B = C): E31-BC (planted arm-C links replies equal to
arm B; asserts the merged MG-937 contract: an ordinary B-C row, `b_c_by_construction` true, no not_estimable record;
the gap is in equivalence-notes.md). It is not a table row because it maps to no old line.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 53 | ".mid (new: retired: simulated song store; the kept songs are counted from the recorded export calls (E31-060))" | analysis | E31-064 | equivalent |
| 67 | "midigenesis_ws (new: retired: simulated studio assert, fake studio removed)" | analysis | E31-030 | equivalent |
| 73 | "assert out.is_dir() (new: retired: simulated studio assert, fake studio removed)" | analysis | E31-030 | equivalent |
| 82 | "plans (new: retired: simulated studio assert on the brief; the brief derivation is step-list code (research.r7_equiv_e31))" | analysis | E31-030 | equivalent |
| 92 | "C (new: retired: simulated studio assert on the album bible, fake studio removed)" | analysis | E31-030 | equivalent |
| 100 | "classic-v1 (new: retired: simulated studio assert on --order-profile, fake studio removed)" | analysis | E31-030 | equivalent |
| 107 | "links (new: retired: simulated studio assert on album links, fake studio removed)" | analysis | E31-030 | equivalent |
| 125 | "registered design: 24 album briefs x 6 tracks x 3 seeds" | analysis | E31-010 | exact |
| 128 | "album i holds songs i..i+5, wrapping at 24" | analysis | E31-031 | exact |
| 131 | "albums with main-02+03 or main-13+15 are related_by_construction" | analysis | E31-032 | exact |
| 133 | "track key and tempo from the song's KEY and TEMPO lines (new: retired: step-list brief derivation (Python), checked by research.r7_equiv_e31)" | analysis | E31-033 | equivalent |
| 138 | "US1-1 A above B: support" | analysis | E31-040 | exact |
| 140 | "US2-2 related albums out of the primary (15 of 24)" | analysis | E31-043 | exact |
| 142 | "US2-2 sensitivity analysis with the related albums (24)" | analysis | E31-045 | exact |
| 144 | "US2-1 B-C, A-C, A-B.contour each with one raw p under an id; no adjusted value" | analysis | E31-047 | exact |
| 147 | "order percentiles of B (classic-v1) and A" | analysis | E31-050 | exact |
| 149 | "conformance per arm" | analysis | E31-052 | exact |
| 151 | "B vs C labelled by_construction on these fixtures" | analysis | E31-054 | exact |
| 152 | "FR-007 limitation stated" | analysis | E31-055 | exact |
| 153 | "run files written (new: the written run files)" | analysis | E31-056 | exact |
| 155 | "chore C20: raw.json holds the 15 unrelated albums, no related pair" | analysis | E31-058 | exact |
| 157 | "FR-008 every realised song kept (new: every realised song exported and kept, from the recorded export calls)" | analysis | E31-060 | equivalent |
| 159 | "US1-2 equal: null with MDE" | analysis | E31-070 | exact |
| 161 | "US1-3 A below B: contrary" | analysis | E31-072 | exact |
| 163 | "US1-4 no studio auto album: not_estimable" | analysis | E31-074 | exact |
| 166 | "blocker: no link command -> not_estimable, secondaries still measured" | analysis | E31-077 | exact |
| 170 | "US2-4 crash excluded and listed" | analysis | E31-081 | exact |
| 177 | "SC-003 no network or process module in the analysis (new: the step list's import lines as text)" | analysis | E31-200 | equivalent |
| 190 | "bounded dry run: the analysis has the line to bound (new: ALBUMS and SEEDS_USED test overrides in place of the source edit)" | analysis | E31-210 | equivalent |
| 199 | "(multi-line condition)" | analysis | E31-216 | exact |
| 204 | "one album brief: only the link-command blocker may make it not_estimable" | analysis | E31-220 | exact |
| 206 | "every arm ran on the real studio commands" | analysis | E31-223 | exact |
| 209 | "bounded dry run wrote" | analysis | E31-225 | exact |
| 211 | "never of record: mode" | analysis | E31-228 | exact |
| 212 | "FR-008 18 songs kept" | analysis | E31-229 | exact |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e31)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 125: album_briefs unneeded: the album briefs are the step list's (Python, research.r7_equiv_e31) and are read from steps.json (E31-010, E31-031)
