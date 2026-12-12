# R8F35 planning note: native Python closure and retirement

Status: static planning only (no MG ids, no runs). Branch round8/plan-f27-f06. The full per-file inventory is
F35-python-inventory.tsv beside this note (one row per tracked .py file, 266 rows, .specify excluded as Spec Kit;
out/ not searched). Every file under scripts/experiments is a frozen RC1 run input: no change before X06.

## 1. Scope

R8F35 (phase 5; entry 31, 33, 34, 46, early 27, 36; owner/reviewer engineering, research, QA): per-script census
(active native, approved exception, retired); MG-965 T007-T009, T013, T018 actual status; convert residual
harnesses and the e81-87/e90-97/planted_e93 cases only if active, with hand expected values, no blind port; paper
v1 native stats only if active; remove Python wrappers, scripts, old exemptions and CI/env coupling once no
consumer remains. Only exceptions: Spec Kit and the host-required Ableton script; the REAPER Lua host script is
allowed separately.
Owner direction (2026-12-07, Round 8 all C++): all Python moves to C++ except Spec Kit, including research
docs/lab tools and oracles. This supersedes the earlier "citations.py stays Python" (owner Q5) and "stats.py
unchanged" (owner Q1) residuals for Round 8; the old rules still hold until each replacement is proven.

Acceptance references: R8F35-AC01 census, AC02 residual test (no deletion while imported), AC03 paper v1
(differences are findings, history untouched), AC04 no-Python (planted active .py fails policy), AC05 exceptions
(narrow scope; stale or new exemption fails), AC06 retirement (refs reachable, assertions kept).

## 2. Census summary (from F35-python-inventory.tsv)

266 tracked Python files outside .specify (6 Spec Kit files there). By family:

| Family | Files | Owner | Default path |
|---|---|---|---|
| A runner wrappers (run_experiment, studio, evidence, freeze) | 4 | F35 | retire after X06; mg_evidence run/op/freeze already C++ (MG-963/964) |
| B entry step lists (scripts/experiments/eNN/analysis.py) | 42 | F31 | per-entry disposition; native entries exist |
| C oracles, loaders, readers (stats, theory_reference x2, validity, corpus, smf) | 6 | F33/F34/F35 | independent native oracles; studio corpus/smf exist |
| D test harnesses and helpers under tests/ | 138 | F24/F27/F31/F33/F35 | historical parity -> extended then retire; active checks -> C++ or cmake -P |
| E research and citation tools (docs/lab, specs/rp-158, scripts/experiments/citations.py) | 75 | F36 (research) | keep minimal native citation check, retire one-offs |
| X approved exception (Ableton MidiGenesisCheck/__init__.py) | 1 | F07 | keep, move to tools/daw/ableton |

Totals 4 + 42 + 6 + 138 + 75 + 1 = 266. D splits into historical parity 34, runner/pipeline 32, old entry
harness 28, planted analyses 19, stats tests 10 and 15 smaller rows (paper tests, residuals, reference values,
independent workspace oracles, fixture builders, pin generator).

CMake/CI coupling: find_package(Python3) in tests/core/CMakeLists.txt:166, tests/governance/CMakeLists.txt:7,
tests/mcp/CMakeLists.txt:64; Python3_EXECUTABLE used in tests/r6 (20 files), tests/evidence (8) and 9 other test
files; root CMakeLists.txt:104-106 sets PYTHONDONTWRITEBYTECODE for every test. Workflows reference no .py
directly. Exemption list: tests/governance/r7/thin_wrappers_retained.txt (MG-961/965).

## 3. MG-965 status found (static)

- T007 "Delete scripts/experiments/smf.py" is ticked [X] in specs/965-mg-965-remove-duplicated-experiment-python/
  tasks.md:24, but scripts/experiments/smf.py (149 lines) is still tracked. Check whether a later commit restored it
  for an oracle export, or the tick is wrong; record the answer in the census row before deleting.
- T008 (validity.py moved sections) ticked [X] at :25, while thin_wrappers_retained.txt says "T008 open"; same check.
- T009 (freeze.py) ticked [x] at :26; the retained list says "T009 parked" (freeze.py protected, sha256 in
  docs/lab/engineering/rounds/round7/equivalence/removal.md).
- T013 ticked (removal.md filled); T018 ticked (whole-file residuals narrowed).
- Amendment 003 (owner option A): run_experiment.py and studio.py stay whole-file until "the post-runs Round 8
  feature" = this feature.
These ticks are on a gated spec; F35 never edits that specs/ folder. Corrections go in the F35 spec and catalog.

## 4. Order of work

1. After X06: confirm no registered or paid run still needs the Python wrappers (operator contract version after
   X06; the paid program split in F39/F27-C).
2. F31 dispositions remove family B row by row.
3. F33/F34 land the independent oracles; then stats.py, theory_reference, validity checks and their tests retire.
4. Family D: historical parity harnesses move to the extended tier (F27) and retire with the old side; active
   checks convert to C++ tests or cmake -P scripts with hand expected values.
5. Family A deleted last among scripts/experiments; then find_package(Python3) and PYTHONDONTWRITEBYTECODE go,
   except the Spec Kit and Ableton paths.
6. Policy test: a CTest fails if any tracked .py exists outside .specify/ and the Ableton path, or if any test
   command line names a Python interpreter (R8F35-AC04, AC05).

## 5. Equivalence evidence each move needs (dev, synthetic and planted inputs only)

- Runner wrappers: on a planted root, the mg_evidence path with Python absent from PATH writes the same manifest,
  journal and result bytes as the Round 7 equivalence logs record; a planted analysis.py call fails policy.
- Entry step lists: the R7 equivalence report for the entry plus a rerun of the native entry on its dev/synthetic
  fixture; retired entries keep last commit and manifest sha256.
- Oracles: independent goldens (hand/published) pass on both old and new before removal; planted wrong values and
  tie/step errors caught; no product code produces expected values.
- Loaders/readers (corpus, smf): equal counts, ids and sha256 on synthetic corpora; equal SMF event lists on dev
  MIDI fixtures; malformed input refused by both.
- Test harnesses: one audit row per test; every mapped assertion has a native case with a planted negative.
- Independent workspace oracles (tests/scripts): same fault points and verdicts on planted cases from a separate
  C++ program that does not link the product (independence guard as in cmake/OracleIndependence.cmake).

## 6. File ownership

F35 touches: scripts/experiments/{run_experiment,studio,evidence,freeze,corpus,smf}.py and the JSON registries
beside them, tests/governance/r7/thin_wrappers_* , Python-coupled CMake lines in tests/*/CMakeLists.txt (with F27
for tests/CMakeLists.txt), root CMakeLists.txt:104-106 (with F27), tests/scripts/, tests/r6/runner,
tests/r6/r7, tests/r6/pipeline, tests/r6/process, tests/r6/release, tests/evidence oracles, the no-Python policy
test. Not: eNN step lists and entry harnesses (F31), stats/theory (F33/F34), docs/lab research tools (F36 with
research), Spec Kit, Ableton script move (F07).

## 7. Risks and open questions

- Deleting an oracle before the independent one is proven: blocked by AC06 sign-off.
- Hidden callers (docs commands, operator runbooks, CI): census greps docs and workflows; runbooks change with the
  operator contract after X06.
- Q1: the tests/scripts SQLite oracle uses Python's sqlite3. A C++ port linked to the same SQLite as the product
  (Qt's) would not be independent. Default: a separate oracle program with its own SQLite source build or plain
  file-level checks of the committed state; research approves the independence argument.
- Q2: Python wanted for research notebooks after Round 8? Default no; owner rule is all C++ except Spec Kit.
