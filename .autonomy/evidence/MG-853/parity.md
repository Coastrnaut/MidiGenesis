# MG-853 (R6-277) parity record

Base revision of the old files: `8a0e14761da1`. Run by `.autonomy/evidence/MG-853/parity_run.py` before the replaced files were deleted. Old: `python -I scripts/<file> ...`; new: `mg_repo_check <subcommand> ...` (through the job driver `tests/repo_check/drivers/r6-277-jobs.cmake` when programs run; its real exit code is taken from the driver). Defect lines = every output line except the summary and self-test lines, compared sorted; planted roots are shown as `<ROOT>`, the slot as `<SLOT>`, G3 example files as `<SCRATCH>/example_N.mgl`.

Planted cases: docs-check, the trees of the folded harness tests/scripts/test_docs_check.py (built with its own functions) plus extra cases; mgl-grammar-doc, the four self-test plants plus a duplicate row and a missing keyword list; release-docs, the 21 self-test cases as trees; online-offer-docs, one missing statement per file, two outdated claims and a missing file. The FOREIGN plant of the C++ self-test runs `git --version` instead of the harness's shell command (both are foreign programs; the harness tree with the shell command is the parity case `foreign`).

## docs-check (replaces scripts/docs_check.py, tests/scripts/test_docs_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| self-test | 0 | 0 | 0 | 0 | yes |
| clean | 0 | 0 | 0 | 0 | yes |
| drift | 1 | 1 | 1 | 1 | yes |
| exit | 1 | 1 | 1 | 1 | yes |
| foreign | 1 | 1 | 1 | 1 | yes |
| count | 1 | 1 | 1 | 1 | yes |
| count_kind | 1 | 1 | 1 | 1 | yes |
| generated | 1 | 1 | 1 | 1 | yes |
| model | 1 | 1 | 1 | 1 | yes |
| link | 1 | 1 | 1 | 1 | yes |
| anchor | 1 | 1 | 1 | 1 | yes |
| sample_committed_differs | 1 | 1 | 3 | 3 | yes |
| sample_manifest_hash | 1 | 1 | 6 | 6 | yes |
| unclosed_quote | 1 | 1 | 1 | 1 | yes |
| ws_not_supplied | 1 | 1 | 1 | 1 | yes |
| no_verify_command | 1 | 1 | 1 | 1 | yes |
| all_sections_planted | 1 | 1 | 2 | 2 | yes |
| missing_tool | 2 | 2 | 1 | 1 | yes |
| unknown_section | 2 | 2 | 1 | 1 | yes |
| write-samples | 0 | 0 | 8 | 8 | yes |

## mgl-grammar-doc (replaces scripts/check_mgl_grammar_doc.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| current-tree-no-cli | 0 | 0 | 0 | 0 | yes |
| self-test | 0 | 0 | 0 | 0 | yes |
| g1_undocumented_keyword | 1 | 1 | 2 | 2 | yes |
| g2_invented_row | 1 | 1 | 1 | 1 | yes |
| g2_missing_row | 1 | 1 | 1 | 1 | yes |
| g3_example_invalid | 1 | 1 | 1 | 1 | yes |
| g2_duplicate_row | 1 | 1 | 1 | 1 | yes |
| no_keyword_list | 2 | 2 | 1 | 1 | yes |

## release-docs (replaces scripts/release_docs_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| self-test | 0 | 0 | 0 | 0 | yes |
| clean-fixture | 0 | 0 | 0 | 0 | yes |
| module_missing | 1 | 1 | 1 | 1 | yes |
| extra_module | 1 | 1 | 1 | 1 | yes |
| wrong_group | 1 | 1 | 1 | 1 | yes |
| build_gains_module | 1 | 1 | 1 | 1 | yes |
| od1_without_issue | 1 | 1 | 1 | 1 | yes |
| od4_not_hold | 1 | 1 | 1 | 1 | yes |
| od5_missing | 1 | 1 | 1 | 1 | yes |
| email | 1 | 1 | 1 | 1 | yes |
| profile_path | 1 | 1 | 1 | 1 | yes |
| owner_section_removed | 1 | 1 | 1 | 1 | yes |
| owner_script_missing | 1 | 1 | 1 | 1 | yes |
| hyperv_row_gone | 1 | 1 | 1 | 1 | yes |
| owner_row_passed | 1 | 1 | 1 | 1 | yes |
| clean_vm_claim | 1 | 1 | 1 | 1 | yes |
| publication_claim | 1 | 1 | 1 | 1 | yes |
| readme_research_preview | 1 | 1 | 1 | 1 | yes |
| readme_stale_planned | 1 | 1 | 1 | 1 | yes |
| readme_never_observed | 1 | 1 | 1 | 1 | yes |
| readme_link_missing | 1 | 1 | 1 | 1 | yes |
| allowed_clean_vm_claim_with_pass | 0 | 0 | 0 | 0 | yes |
| missing_packaging | 2 | 2 | 1 | 1 | yes |

## online-offer-docs (replaces scripts/online_offer_docs_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| clean-copy | 0 | 0 | 0 | 0 | yes |
| constitution_missing_version | 1 | 1 | 1 | 1 | yes |
| privacy_missing_accept | 1 | 1 | 1 | 1 | yes |
| provider_missing_switch_refused | 1 | 1 | 1 | 1 | yes |
| composer_missing_announced | 1 | 1 | 1 | 1 | yes |
| regression_missing_probe | 1 | 1 | 1 | 1 | yes |
| outdated_claim_wrapped | 1 | 1 | 1 | 1 | yes |
| outdated_claim_offline_only | 1 | 1 | 1 | 1 | yes |
| missing_file | 1 | 1 | 1 | 1 | yes |

## Summary

- docs-check: 21/21 cases with equal verdicts
- mgl-grammar-doc: 9/9 cases with equal verdicts
- release-docs: 24/24 cases with equal verdicts
- online-offer-docs: 10/10 cases with equal verdicts

--write-samples on copies of docs/samples:

- ambient_piano_sketch.mid: old==new True, new==committed True
- cool_jazz_sketch.mid: old==new True, new==committed True
- folk_waltz_sketch.mid: old==new True, new==committed True
- morning_canon.mgl: old==new True, new==committed True
- morning_canon.mid: old==new True, new==committed True
- README.md: old==new True, new==committed True
- samples.json: old==new True, new==committed True

Overall: every case agrees.

## Defect lines per case

### docs-check / current-tree

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `docs check: 25 blocks/56 commands verified, 13 count markers, 3 generated pages, 4 samples, 254 links; 0 defects`  
New last line: `docs check: 25 blocks/56 commands verified, 13 count markers, 3 generated pages, 4 samples, 254 links; 0 defects`

### docs-check / self-test

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `docs check selftest: all 12 defects detected`  
New last line: `docs-check self-test: OK (20 cases)`

### docs-check / clean

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/3 commands verified, 1 count markers, 2 generated pages, 3 samples, 2 links; 0 defects`  
New last line: `docs check: 1 blocks/3 commands verified, 1 count markers, 2 generated pages, 3 samples, 2 links; 0 defects`

### docs-check / drift

Old defect lines:
```text
DRIFT README.md:7 documented output not found (in order): wrote a.mid bars=5 ...
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / exit

Old defect lines:
```text
EXIT README.md:10 exit 3, documented 0: midigenesis validate does-not-exist.mid
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/3 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 1 blocks/3 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / foreign

Old defect lines:
```text
FOREIGN README.md:8 only product tools may run in mg-verify blocks: cmd /c echo hi
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / count

Old defect lines:
```text
COUNT README.md:14 strategies: documented 1292, product reports 292
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 1 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 1 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / count_kind

Old defect lines:
```text
COUNT-KIND README.md:14 unknown count kind 'widgets' (known: strategies, presets, metrics, mgl-constructs, mcp-tools)
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 1 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 1 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / generated

Old defect lines:
```text
GENERATED docs/mgl/coverage-matrix.md:1 stale: differs from `midigenesis mgl coverage` (regenerate with --out docs/mgl/coverage-matrix.md)
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 2 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 2 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / model

Old defect lines:
```text
MODEL docs/guides/g.md:10 removed model named without removal context: text2midi
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / link

Old defect lines:
```text
LINK docs/guides/g.md:10 missing link target: nowhere.md
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 0 samples, 3 links; 1 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 0 samples, 3 links; 1 defects`

### docs-check / anchor

Old defect lines:
```text
ANCHOR README.md:3 no heading for anchor: docs/guides/g.md#third-heading
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 0 samples, 2 links; 1 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 0 samples, 2 links; 1 defects`

### docs-check / sample_committed_differs

Old defect lines:
```text
SAMPLE docs/samples/samples.json:1 s0: committed docs/samples/s1.mid does not hash to the manifest value
SAMPLE docs/samples/samples.json:1 s1: committed docs/samples/s1.mid does not hash to the manifest value
SAMPLE docs/samples/samples.json:1 s2: committed docs/samples/s1.mid does not hash to the manifest value
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 3 samples, 0 links; 3 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 3 samples, 0 links; 3 defects`

### docs-check / sample_manifest_hash

Old defect lines:
```text
SAMPLE docs/samples/samples.json:1 s0: committed docs/samples/s1.mid does not hash to the manifest value
SAMPLE docs/samples/samples.json:1 s0: regenerated sha256 c630c0318c9d != manifest 000000000000
SAMPLE docs/samples/samples.json:1 s1: committed docs/samples/s1.mid does not hash to the manifest value
SAMPLE docs/samples/samples.json:1 s1: regenerated sha256 c630c0318c9d != manifest 000000000000
SAMPLE docs/samples/samples.json:1 s2: committed docs/samples/s1.mid does not hash to the manifest value
SAMPLE docs/samples/samples.json:1 s2: regenerated sha256 c630c0318c9d != manifest 000000000000
```
New defect lines: identical.
Old last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 3 samples, 0 links; 6 defects`  
New last line: `docs check: 0 blocks/0 commands verified, 0 count markers, 0 generated pages, 3 samples, 0 links; 6 defects`

### docs-check / unclosed_quote

Old defect lines:
```text
DRIFT README.md:8 cannot split command: No closing quotation
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / ws_not_supplied

Old defect lines:
```text
FOREIGN README.md:8 tool midigenesis_ws was not supplied to the checker
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 1 blocks/1 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / no_verify_command

Old defect lines:
```text
DRIFT README.md:5 mg-verify block has no `$ ` command
```
New defect lines: identical.
Old last line: `docs check: 2 blocks/3 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`  
New last line: `docs check: 2 blocks/3 commands verified, 0 count markers, 0 generated pages, 0 samples, 0 links; 1 defects`

### docs-check / all_sections_planted

Old defect lines:
```text
DRIFT README.md:7 documented output not found (in order): wrote a.mid bars=5 ...
LINK docs/guides/g.md:10 missing link target: nowhere.md
```
New defect lines: identical.
Old last line: `docs check: 1 blocks/1 commands verified, 1 count markers, 2 generated pages, 3 samples, 3 links; 2 defects`  
New last line: `docs check: 1 blocks/1 commands verified, 1 count markers, 2 generated pages, 3 samples, 3 links; 2 defects`

### docs-check / missing_tool

Old defect lines:
```text
docs check: tool not found: <SLOT>\out\mg853\parity\no-such.exe
```
New defect lines: identical.
Old last line: `docs check: tool not found: <SLOT>\out\mg853\parity\no-such.exe`  
New last line: `docs check: tool not found: <SLOT>\out\mg853\parity\no-such.exe`

### docs-check / unknown_section

Old defect lines:
```text
docs check: unknown section(s) bogus; known: examples, counts, generated, models, links, samples
```
New defect lines: identical.
Old last line: `docs check: unknown section(s) bogus; known: examples, counts, generated, models, links, samples`  
New last line: `docs check: unknown section(s) bogus; known: examples, counts, generated, models, links, samples`

### docs-check / write-samples

Old defect lines:
```text
WRITE README.md: old==new True, new==committed True
WRITE ambient_piano_sketch.mid: old==new True, new==committed True
WRITE cool_jazz_sketch.mid: old==new True, new==committed True
WRITE folk_waltz_sketch.mid: old==new True, new==committed True
WRITE morning_canon.mgl: old==new True, new==committed True
WRITE morning_canon.mid: old==new True, new==committed True
WRITE samples.json: old==new True, new==committed True
docs check: wrote 4 samples; 0 defects
```
New defect lines: identical.
Old last line: `WRITE samples.json: old==new True, new==committed True`  
New last line: `WRITE samples.json: old==new True, new==committed True`

### mgl-grammar-doc / current-tree

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `mgl grammar doc: OK keywords=53 examples=5 validated=5`  
New last line: `mgl grammar doc: OK keywords=53 examples=5 validated=5`

### mgl-grammar-doc / current-tree-no-cli

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `mgl grammar doc: OK keywords=53 examples=5 validated=0`  
New last line: `mgl grammar doc: OK keywords=53 examples=5 validated=0`

### mgl-grammar-doc / self-test

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `mgl grammar doc selftest: all 4 defects detected`  
New last line: `mgl-grammar-doc self-test: OK (4 cases)`

### mgl-grammar-doc / g1_undocumented_keyword

Old defect lines:
```text
ERROR G1 docs/mgl/grammar.md: lexer keyword LENGTH is not documented (expected `LENGTH`)
ERROR G2 docs/mgl/grammar.md: keyword index has no row for LENGTH
```
New defect lines: identical.
Old last line: `mgl grammar doc: FAILED 2 defects (keywords=53 examples=5)`  
New last line: `mgl grammar doc: FAILED 2 defects (keywords=53 examples=5)`

### mgl-grammar-doc / g2_invented_row

Old defect lines:
```text
ERROR G2 docs/mgl/grammar.md: keyword index row `SWING` is not a lexer keyword
```
New defect lines: identical.
Old last line: `mgl grammar doc: FAILED 1 defects (keywords=53 examples=5)`  
New last line: `mgl grammar doc: FAILED 1 defects (keywords=53 examples=5)`

### mgl-grammar-doc / g2_missing_row

Old defect lines:
```text
ERROR G2 docs/mgl/grammar.md: keyword index has no row for ZEBRA
```
New defect lines: identical.
Old last line: `mgl grammar doc: FAILED 1 defects (keywords=54 examples=5)`  
New last line: `mgl grammar doc: FAILED 1 defects (keywords=54 examples=5)`

### mgl-grammar-doc / g3_example_invalid

Old defect lines:
```text
ERROR G3 docs/mgl/grammar.md:71: example does not validate (exit 4): <SCRATCH>/example_1.mgl: 2:7: error mgl.parse.expected: expected a track name, found LBrace '{' (hint: see the MGL text grammar)
```
New defect lines: identical.
Old last line: `mgl grammar doc: FAILED 1 defects (keywords=53 examples=5)`  
New last line: `mgl grammar doc: FAILED 1 defects (keywords=53 examples=5)`

### mgl-grammar-doc / g2_duplicate_row

Old defect lines:
```text
ERROR G2 docs/mgl/grammar.md: keyword index row `VOICING` is listed twice
```
New defect lines: identical.
Old last line: `mgl grammar doc: FAILED 1 defects (keywords=53 examples=5)`  
New last line: `mgl grammar doc: FAILED 1 defects (keywords=53 examples=5)`

### mgl-grammar-doc / no_keyword_list

Old defect lines:
```text
mgl grammar doc: no kKeywords list found in src/mgl/lexer.cpp
```
New defect lines: identical.
Old last line: `mgl grammar doc: no kKeywords list found in src/mgl/lexer.cpp`  
New last line: `mgl grammar doc: no kKeywords list found in src/mgl/lexer.cpp`

### release-docs / current-tree

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `release docs: OK (11 Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)`  
New last line: `release docs: OK (11 Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)`

### release-docs / self-test

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `release docs selftest: all 21 defects detected`  
New last line: `release-docs self-test: OK (21 cases)`

### release-docs / clean-fixture

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `release docs: OK (11 Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)`  
New last line: `release docs: OK (11 Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)`

### release-docs / module_missing

Old defect lines:
```text
ERROR QT docs/lab/engineering/release/packaging.md: Qt6::Sql (shipped) requested by the build but not documented
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / extra_module

Old defect lines:
```text
ERROR QT docs/lab/engineering/release/packaging.md: Qt6::Quick documented but not requested by the build
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / wrong_group

Old defect lines:
```text
ERROR QT docs/lab/engineering/release/packaging.md: Qt6::OpenGL documented as shipped, build says optional
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / build_gains_module

Old defect lines:
```text
ERROR QT docs/lab/engineering/release/packaging.md: Qt6::Svg (shipped) requested by the build but not documented
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / od1_without_issue

Old defect lines:
```text
ERROR OD docs/lab/engineering/release/packaging.md: OD-1 lacks 'issue'
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / od4_not_hold

Old defect lines:
```text
ERROR OD docs/lab/engineering/release/packaging.md: OD-4 lacks 'hold'
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / od5_missing

Old defect lines:
```text
ERROR OD docs/lab/engineering/release/packaging.md: owner decision OD-5 not stated
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / email

Old defect lines:
```text
ERROR PRV docs/lab/engineering/release/packaging.md:102: e-mail address
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / profile_path

Old defect lines:
```text
ERROR PRV README.md:144: user-profile path
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / owner_section_removed

Old defect lines:
```text
ERROR OWN docs/lab/engineering/release/packaging.md: no separate '## Owner-only checks' section
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / owner_script_missing

Old defect lines:
```text
ERROR OWN docs/lab/engineering/release/packaging.md: owner script cmake/owner/none.cmake does not exist
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / hyperv_row_gone

Old defect lines:
```text
ERROR OWN docs/lab/engineering/release/packaging.md: the clean Windows VM row must name scripts/owner/hyperv-clean-vm.ps1
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / owner_row_passed

Old defect lines:
```text
ERROR OWN docs/lab/engineering/release/packaging.md: row 'Clean Windows VM install and launch of the ZIP (no Qt, Visual Studio, Python or VC++ redistributable)' state 'passed' is not owner-pending and no ledger sub-gate records a pass
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / clean_vm_claim

Old defect lines:
```text
ERROR CLM docs/lab/engineering/release/packaging.md:102: unsupported clean-vm claim: The ZIP was verified on a clean Windows VM.
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / publication_claim

Old defect lines:
```text
ERROR CLM README.md:144: unsupported publication claim: Download the release from GitHub.
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / readme_research_preview

Old defect lines:
```text
ERROR RDM README.md: missing research preview statement
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / readme_stale_planned

Old defect lines:
```text
ERROR RDM README.md: stale statement 'Studio 2\.0 is planned'
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / readme_never_observed

Old defect lines:
```text
ERROR RDM README.md: says the DAW import was never observed, but the ledger records a real DAW import
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / readme_link_missing

Old defect lines:
```text
ERROR RDM README.md: missing link to docs/lab/engineering/release/packaging.md
```
New defect lines: identical.
Old last line: `release docs: 1 violation(s)`  
New last line: `release docs: 1 violation(s)`

### release-docs / allowed_clean_vm_claim_with_pass

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `release docs: OK (11 Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)`  
New last line: `release docs: OK (11 Qt modules match the build, 5 owner decisions, owner-only checks separated, README accurate, no publication claim)`

### release-docs / missing_packaging

Old defect lines:
```text
release docs: missing input docs/lab/engineering/release/packaging.md
```
New defect lines: identical.
Old last line: `release docs: missing input docs/lab/engineering/release/packaging.md`  
New last line: `release docs: missing input docs/lab/engineering/release/packaging.md`

### online-offer-docs / current-tree

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `online offer docs: OK (5 files, 23 statements, 0 outdated claims)`  
New last line: `online offer docs: OK (5 files, 23 statements, 0 outdated claims)`

### online-offer-docs / clean-copy

Old defect lines:
```text
(none)
```
New defect lines: identical.
Old last line: `online offer docs: OK (5 files, 23 statements, 0 outdated claims)`  
New last line: `online offer docs: OK (5 files, 23 statements, 0 outdated claims)`

### online-offer-docs / constitution_missing_version

Old defect lines:
```text
FAIL: .specify/memory/constitution.md: missing statement '**Version**: 2.2.0'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / privacy_missing_accept

Old defect lines:
```text
FAIL: docs/guides/privacy-security.md: missing statement 'before you accept'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / provider_missing_switch_refused

Old defect lines:
```text
FAIL: docs/guides/provider-operations.md: missing statement 'switch_refused'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / composer_missing_announced

Old defect lines:
```text
FAIL: docs/guides/ai-composer.md: missing statement 'always announced'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / regression_missing_probe

Old defect lines:
```text
FAIL: docs/lab/engineering/release/offline-regression.md: missing statement 'release.offline_pre_acceptance'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / outdated_claim_wrapped

Old defect lines:
```text
FAIL: docs/guides/ai-composer.md: outdated claim 'Offline is the default'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / outdated_claim_offline_only

Old defect lines:
```text
FAIL: docs/guides/privacy-security.md: outdated claim 'offline-only by default'
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

### online-offer-docs / missing_file

Old defect lines:
```text
FAIL: docs/lab/engineering/release/offline-regression.md: missing file
```
New defect lines: identical.
Old last line: `online offer docs: FAILED (1 problems)`  
New last line: `online offer docs: FAILED (1 problems)`

