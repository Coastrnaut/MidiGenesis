# Checks that cannot fail

2026-12-23 (EST), group R73. Exploratory. Nothing here changes a frozen record, a registered outcome or a claim grade.

## 1. Method, fixed before the code was read

**Question.** For each printed result that says a check passed completely: could it have failed?

**Which results.** Complete passes ("0 of N", "N of N", "met", "byte-identical") in `docs/lab/paper/manuscript.md`,
`technical-report.md` and `mgchart-manuscript.md`. What `support-validity-review.md` already says is named and not repeated.

**Steps for each result.** (1) Read the code of the check at the build named (RC1: commit 3190b5597). (2) Write down what the
rule compares and what it leaves out. (3) Name the cases where the rule would break: two of a kind, across a border, empty,
ties, unusual metre, several tracks. (4) Count those cases in the recorded test set. (5) Ask whether a fault was planted, and
whether it was of the kind that matters.

| Class | Rule |
|---|---|
| strong | The hard cases are in the set, or a planted fault of the right kind was caught |
| narrow | It could fail, but only for a smaller statement than the one printed. The smaller statement is given |
| cannot fail for case X | A program with fault X would get the same full score. X is named, with a small example |
| open | The code or the set could not be read |

**Limit.** "Cannot fail for case X" says something about the check. It does not say that the program has fault X. Where the
program's own code shows the fault too, that is said apart.

**Two planted statements** (`checks-that-cannot-fail/planted.py`, on the test set of E48):

| Planted statement | Truth | Came out as |
|---|---|---|
| "None of the wrong-bar sentences names the right section." So the set cannot show a wrong bar inside the right section | true | true: 0 of 50 |
| "The set holds no sentence with a wrong number." So the set could not show that fault | false: one class is made of wrong numbers | false: 50 such sentences |
