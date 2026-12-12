# Research: MG-3446

Counted on 2026-12-12 at db4cb7b6b with a throw-away read-only script; the literature folder on `research/paper` is the
same. The implementer takes the numbers from the finished check, not from here.

| Rule | Breaks today | Example |
|---|---|---|
| missing-field | 0 in records and screening files | - |
| key-form | 76 arXiv DOIs, a few upper-case DOIs | C01-R1 `doi:10.48550/arxiv.2609.23665` |
| two-keys | 20 titles | ChatMusician as `acl:` and `doi:` |
| contrary-twice | 4 | C07-R3, C16-R1, C16-R2, C16-R3 |
| review-status | 393 | free text such as "reviewed (review-round7-C01)" |
| answer-code | 12 | `a+b`, or no code |
| screening-reversal | 42 | title exclude, then full text include |
| directness | 9 between record and matrix | C02-R2 `arxiv:2208.14345` |
| internal-evidence | 1 | C14-R1 "paper X7 (repository experiment, not literature)" |

- **R0 Final counts.** Measured on 2026-12-12 by running the finished command itself, read only, on the repository
  (`--print-counts`, then five rows of each rule read by eye); this was a measurement for the table, not a test run. 64
  lines: key-form 88 (76 arXiv DOIs, 11 DOIs with capital letters, 1 key with spaces), two-keys 20, contrary-twice 4,
  review-status 393, answer-code 7, screening-reversal 42, directness 9, internal-evidence 1, missing-field 0. The one
  difference from the table above is answer-code, 7 instead of 12: five answers of C02 and C03 have their code in the
  older field `answer`, which the research script also reads, so they do have a code.
- **R1 Known numbers** (replaced by R4 on the same day). Decision: one number per rule and claim (about 75 lines). Rejected: a list of rows (about 550
  lines that nobody reads); only warnings for old data (a new break in an old claim would pass, against AC-2); cleaning
  the data first (research's work, 550 edits). Known weakness: one repair and one new break in the same rule and claim
  cancel out; the note after a repair asks to lower the number.
- **R2 openalex keys.** They contain a capital W by nature (`openalex:W7225258514`); RP-388 asks lower case for DOIs only.
- **R3 Existing tools.** `mg_evidence sources check` (MG-1017) recounts sources and keys but exists only in builds with
  the research tools and knows none of the RP-388 rules. The Python builder only warns on its own report.
- **R4 Known rows.** Decision (2026-12-12, second reading): the table names the broken rows. The table was written from a
  separate read-only script and has 566 rows: the numbers of R0, but 44 instead of 42 for screening-reversal. Every
  reversing row counts now, and two works were reversed twice. `supersedes` is in no screening file today.
