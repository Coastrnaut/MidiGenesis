# Research check of the Track C equivalence report (MG-962), 2026-12-08

Scope: the "Research checks at merge" of docs/lab/engineering/rounds/round7/equivalence-report.md, read on main
ff38fa4e1 (report, per-entry logs and their 2026-12-08 addenda, experiments-path-map.md after d07abb3f7). Read-only:
no comparison was rerun, no registered mode, no holdout or backup, no spend. The proposed deviation-log rows at the end
are for the owner's approval; the lead appends them only with the owner's words.

## 1. Registration

- `git diff cac9854ca ff38fa4e1` is empty for frozen.json, multiplicity_registry.json, experiments-r6.md,
  claim-table-rules.md, v2/deviation-log.md, deviations.md and v2/decision-rules.md. sealed.sha256 blob 647199e7
  (unchanged). `freeze --check` printed `frozen: OK` on the cac9854ca export; it is repeated on the candidate SHA in
  the certificate B delta review.
- The 42 entries and the 17-primary family (E02 E03 E04 E05 E06 E08 E10 E17 E29 E31 E32 E43 E47 E50 E52 E59 E63) are
  untouched by MG-962.

## 2. Path-map rows

The corrections of d07abb3f7 match every finding of research's verification of 1467907d8 (rows 4, 5, 7, 22, 24, 26,
28, 29-34, 38, 52, 69, 70, 84, 95-99, 104-108, 113, 119, 124): names that never existed are now described as such, the
dropped `entry describe` and helper steps are back, test cells are filled, the frozen-entry names (segment_notes.py in
E02, loader.py in E56-E59) carry the note, and the six cross-section pairs are resolved (library called by command, or
annotated with what the entries call). Accepted. Minor, not a deviation: rows 20-21 still name no commit id and row 120
does not split functions per command; both are descriptive rows of orchestration.md, whose own rows carry the ids.

## 3. Log addenda checked against the code (main ff38fa4e1)

Spot checks of the cited lines, all as stated:

- D1 E03: tests/r6/e03/test_e03_entry.py:91-116 plants rock.mgl and the seed-7 synthetic plan with energy 0.0, 0.5,
  1.0, old and new compared with `equiv compare --class S`; the MG-894 fix tests run on tests/fixtures/mgl/energy.
  Pinned behaviour met.
- D11 E39: `RAW_TABLE_NOT_REPRESENTABLE` is declared in exactly the nine files e03, e04, e05, e06, e08, e32, e52, e59,
  e63 (git grep); the eight raw-table assertions are cited per source. The "8 of 17" count is the conjunction of these,
  which is an acceptable proof of C13.
- D13 E43: `levelsResult` (tools/evidence/entries/e43.cpp:190-205) requires every key of the table. Met.
- D23 E60: e60.cpp:97, 99, 276, 325 throw as stated; the old analysis at 99dda71f1 has no raise, except or assert.
  Both addenda met.
- Old-raise maps (condition 5) of D4 E08, D6 E14, D9 E31, D19 E52, D21 E57, D24 E63, D26 E65, D27 E06: each old
  analysis's raise and except lines at the named oracle revision are exactly those the addendum lists (E08, E31, E06,
  E65: none; E14: the KeyError search at 72-78; E52: ref.InputError at 242; E57: TypeError/ValueError at 59; E63:
  HoldoutExit at 135 and the X8 read at 271). e65.cpp:143, 151 and e57.cpp:115 read as stated. Met.
- D12 E42 (equiv_m4.py:721 compares rows in process, prints only the exit code), D15 E48 (MG-940 W5 and the residual
  Python named), D24 E63 (prompt_attributes.json and its schema named), D25 E64 (test_e64_entry.py:57-59 checks the
  format-loss rule on the new side): met.
- D27 E06 condition 6: the planted not_run case exists in the converted test: tests/r6/e06/test_e06.cpp:631-635
  (E06-C5, a planted KeyError gives exit 1 `entry.analysis_error`, runner not_run analysis_error). The e06.md addendum
  says it was "left to that group"; it has since landed. Closes when e06.md names E06-C5 (a one-line log addendum).

Result: D1, D4, D6, D9, D11, D12, D13, D15, D19, D23, D24, D25 and D26 are closed in the logs; under the report's
verdict rules their rows may be re-set (E03, E08, E14, E31, E39, E42, E43, E48, E52, E60, E63, E64, E65 to `pass`).
No deviation-log row is needed for them. D27 joins them once e06.md cites E06-C5.

## 4. Research rulings asked for

- **D3 (E07 reader differences): accepted as a declared difference.** The studio reader refuses a wrong chunk length
  and a data byte without running status at a track start (exit 5, run not_run) where the old reader counted lost
  notes or accepted. The inputs of E07's run of record are files the studio writes, which never have either fault;
  on such a file the new side ends the run (condition 10: fix and rerun) instead of counting a loss. Stricter, planted
  only, no outcome of a well-formed run changes.
- **D16 (E49 fuzz seeds): the pinned rule is not met, and on-list seeds on development documents are not accepted.**
  The grammar and uniform arms call `mgl fuzz` without a document (scripts/experiments/e49/analysis.py:35, 44), so
  with SEED0 20261203 the D comparison and the dry run generate the same first fuzz cases the run of record will
  generate, on the same build line, and observe their parser outcomes. That is a look at part of E49's registered
  outcome before the run, whether or not a statistic is written. The bytes arm mutates the document, so on
  development documents it does not repeat registered cases. Remedy (recommended, small): a test-mode seed base off
  every registered list, refused in registered mode and written into result and manifest, as SEED_SHIFT is for E05;
  the dev and dry runs then use it. Disclosure either way: the bounded runs to date (TARGET 300 and 40) used on-list
  seeds; engineering states whether any parser change was made because of them. E49 is not one of the 17 primaries,
  so this does not block the freeze.
- **D21 (E57 class I): declined, as before.** Research does not approve comparing realised SMF of recorded cells of
  record before the freeze. The E57 equivalence rests on P and S; the item stays a stated limitation.
- **Input classes** of E02, E05, E08, E10, E14, E36, E41, E47, E48, E49: the logs add S or P inputs to the checklist's
  classes; condition 3 allows it. Confirmed.
- **E36, E41, E46** no-release-binaries path ported but not exercised: accepted as listed, not a deviation reason.
- **E04** design note against the 2026-12-08 section: the 2026-12-08 section is current. Accepted.

## 5. Classification of what stays open

| Item | Entry | Primary | Class | What closes it |
|---|---|---|---|---|
| D2 | E04 | yes | limitation | one manual full-D run, old and new identical, before E04's run of record (offline, no spend) |
| D3 | E07 | no | limitation (declared difference, accepted) | none needed |
| D5 | E13 | no | limitation; check after X38 | census-count check on the regenerated corpus |
| D7 | E15 | no | specific-run: E15 | the stack-overflow recheck on the gate (VS Release) build reported before E15 runs; C22 keys ported or disclosed |
| D8 | E17 | yes | limitation | T015 (record vs `lab seam-table`); result fields already identical on D, S, P |
| D10 | E32 | yes | specific-run: E32 | the real catalog lacks three routes, so E32's run of record ends `not_run route_missing` on old and new alike unless the frozen build has them; equivalence otherwise proven on P |
| D14 | E44 | no | limitation | a 480-row, 24-cluster P case on the new side |
| D16 | E49 | no | limitation with disclosure (ruling above) | test-mode seed base off the registered lists |
| D17 | E50 | yes | limitation | the full-S run in CTest; one hand run identical (not of record) |
| D18 | E51 | no | limitation | two planted agreement cases (pe = 1, no pairs) and a test naming the two defect passages |
| D20 | E56 | no | limitation; check after X38 | class I on the regenerated MG-286 corpus |
| D21 | E57 | no | limitation (ruling above) | none before the freeze |
| D22 | E58 | no | limitation; check after X38 | class I on the regenerated corpus |

Freeze blockers from this report: none. Run-specific: E32 (missing routes, a product fact the run of record will show
as not_run) and E15 (recheck on the gate build). The rest are limitations disclosed in the deviation log.

## 6. Proposed deviation-log rows (for the owner's approval; not yet appended)

Text for docs/lab/paper/v2/deviation-log.md (one row) and the same text as the next item of docs/lab/paper/deviations.md:

> **2026-12-08, Track C equivalence: open items of the MG-962 report (owner-approved).** The Round 7 move of the
> experiment analyses from Python to C++ (MG-930..MG-949, consolidated in
> docs/lab/engineering/rounds/round7/equivalence-report.md) was compared old against new on development, synthetic,
> planted and intermediate inputs only; no log reports a field that differs. Where a comparison could not be completed,
> the entry carries the item below as a deviation under condition 8 ("unproven means deviation"); none changes a
> registered entry, constant, method, family or grade rule. E04 (D2): the full development run over every song,
> transform and level was not run by the tests; bounded runs and planted cases cover every branch. E07 (D3): the
> studio's MIDI reader refuses two malformed-file faults that the old reader counted or accepted; files of record are
> studio-written and never have them. E13 (D5), E56 (D20), E58 (D22): the comparison on the recorded corpus waits for
> its regeneration (item 23). E15 (D7): the C22 key reading is not ported, and a stack overflow of the tool-safety fuzz
> seen on a development build is to be rechecked on the release build before E15 runs. E17 (D8): the per-unit record
> is not compared with `studio lab seam-table`; the result fields are identical. E32 (D10): the release catalog lacks
> three routes E32 needs, so the development run ended `not_run route_missing` on both sides. E44 (D14): the 480-row,
> 24-cluster count is checked on the new side by its constants only. E49 (D16): the development and dry runs used fuzz
> seeds that are on the registered seed list for the arms that take no document, so they generated some of the cases
> the run of record will generate; no statistic of them is recorded. E50 (D17): the full synthetic run was compared
> once by hand, not in the tests. E51 (D18): two planted agreement cases and a test naming the two known label defects
> are missing. E57 (D21): research declined a comparison on realised files of recorded cells before the freeze.
> Closed in the logs and checked by research, so not deviations: D1, D4, D6, D9, D11, D12, D13, D15, D19, D23, D24,
> D25, D26 (and D27 once the E06 log cites its planted not_run case).

Note for the owner: if engineering closes any of D2, D8, D14, D16, D17 or D18 before the freeze, its sentence is
dropped from the row before the append, and research re-checks that log.
