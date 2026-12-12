# Critique fact matcher check (MG-741, R6-210)

What this is: the check of the critique fact matcher.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the test is named below.

`core.r6_critique_match` (`matcher_check.cpp`) checks the matcher in
`include/midigenesis/orchestration/critique_check_match.h`, which labels each MG-723 statement `supported`,
`contradicted` (number outside its stated precision, wrong direction, wrong locator), `unsupported` (unknown metric, no
matching fact) or `not_checkable`, and names the fact it used. The construct is support of atomic statements by
measured facts; it is not faithfulness to model internals and not a musical judgement.

- Planted cases cover every label and reason (bar spans inside and outside the fact's section, ordinal sections,
  rises/falls with no fact kind, integer and percent precision, advice with and without post-change facts, empty input,
  a song without facts).
- The frozen MG-701 set (R6-211) is read only through its manifest; each statement is split by MG-723 from its text
  and matched against its song's facts; construction labels are read only to score.
- `validation-report.json` is the first scored run, written once with `--write` after the planted cases passed
  (2026-12-06): 600 of 600 statements agree with their construction labels (contradicted 150/150, not_checkable
  200/200, supported 200/200, unsupported 50/50), 0 disagreements, 0 constructed contradicted or unsupported
  statements labelled supported. Every run writes its report to the build tree and must equal this file byte for
  byte; a second `--write` refuses. A later matcher change takes a new MG id and keeps this report.

Template statements are cleaner than model prose; E48 also measures the splitter on real stored critiques (MG-723).
Offline, no model call, 0 USD.
