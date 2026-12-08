old: tests/r6/e56/test_e56.py assertions: 27 new: tests/r6/e56/test_e56.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E56` (subprocess), fed the recorded run folders of
tests/r6/e56/recorded/ (the step list's recording of the old simulated studio through the M6 harness), and the bounded
real dry run in tests/r6/e56/test_e56_dry_run.cpp. New source for map-lint:
`tests/r6/e56/test_e56.cpp;tests/r6/e56/test_e56_dry_run.cpp`. New ids carry the old line number. Counting rule (FR-003):
every `c.expect(` and `assert` site. Retired ids (kRetired in test_e56.cpp): the simulated studio's stub and call-shape
asserts (fake studio removed; the recorded calls are the step list's plan).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 107 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | analysis | E56-107 | equivalent |
| 114 | "midigenesis_ws (new: retired: simulated studio assert, fake studio removed)" | analysis | E56-114 | equivalent |
| 139 | "a1 (new: retired: simulated studio call-shape assert)" | analysis | E56-139 | equivalent |
| 140 | "--seed (new: retired: simulated studio call-shape assert)" | analysis | E56-140 | equivalent |
| 156 | "(multi-line condition)" | analysis | E56-156 | exact |
| 162 | "bounded dry run: the accepted plan realised and scored by the real adherence command" | analysis | E56-162 | exact |
| 165 | "bounded dry run: a two-cell corpus differs from X8 and says so" | analysis | E56-165 | exact |
| 168 | "never of record: mode" | analysis | E56-168 | exact |
| 179 | "key_met: tonic, mode family, church mode by pitch-class set, bare tonic, unparsable (new: key_met over the planted plans, read through the result)" | analysis | E56-179 | equivalent |
| 186 | "brief_targets from the sidecar" | analysis | E56-186 | exact |
| 189 | "a bare tonic stays out of the brief (would read as major)" | analysis | E56-189 | exact |
| 200 | "US1-1 X8-shaped corpus -> support" | analysis | E56-200 | exact |
| 202 | "US1-2 failed cells score 0 ITT, absent per protocol" | analysis | E56-202 | exact |
| 205 | "US1-1 paired ITT difference over 30 prompts with HL and interval, no p" | analysis | E56-205 | exact |
| 208 | "per protocol: prompts without an accepted plan leave the pair" | analysis | E56-208 | exact |
| 210 | "US1-3 sha256 mismatch excluded, never realised" | analysis | E56-210 | exact |
| 212 | "evidence files" | analysis | E56-212 | exact |
| 214 | "US2-1/2 A4 refined from the shared plan; P030 (direct failed) not refinable" | analysis | E56-214 | exact |
| 218 | "US2-3 local pairing in its own table" | analysis | E56-218 | exact |
| 221 | "US2-4 census per arm" | analysis | E56-221 | exact |
| 223 | "per-attribute counts per arm" | analysis | E56-223 | exact |
| 228 | "the notes-only realised key decides the key, never the declared one" | analysis | E56-228 | exact |
| 233 | "US1-4 a count differing from X8 -> contrary, named" | analysis | E56-233 | exact |
| 237 | "a refused realisation scores 0 (ITT and per protocol), listed" | analysis | E56-237 | exact |
| 240 | "a crash excludes the cell and leaves the census incomplete" | analysis | E56-240 | exact |
| 244 | "US1-5 recorded sources absent -> not_estimable, no studio call" | analysis | E56-244 | exact |
| 250 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E56-250 | equivalent |

Annex extras (the residual baseline lists none for e56; evidence/residual-census.md E56):
site 179: corpus.key_met unneeded: MG-913 corpus command; E56-179 (test_e56.cpp:153-165) asserts the planted corpus's keyed plans are met, and the old false cases (F# major, G major, E minor) and null cases ("nonsense", no tonic) are covered by core.r7_lab_attributes (tests/r7/analysis_outputs/lab_attributes_check.cpp; oracle tests/fixtures/r7/lab_attributes/oracle.json, 35 true, 205 false, 98 null pairs), which tests attributeKeyMet, the port E56's keyMet wraps (tools/evidence/entries/attributes_common.h:66-70)
site 186: corpus.brief_targets unneeded: MG-913 corpus command with its own C++ tests and the planted cells (E56-186)

New checks without an old site: E56-FRZ (block 8: `mg_evidence freeze check` on the repository, the frozen.json pins, T029).
