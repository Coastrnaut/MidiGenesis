# Research: tools/ledger and tools/evidence without rounds

Measured read-only on `c034e1d7c`.

## R1 - Names people type, and file names

| Today | New | Where |
|---|---|---|
| `mg_ledger round bootstrap|amend ...` | `mg_ledger plan-block bootstrap|amend ...` | `part4_cli.cpp`, `round.cpp` |
| `mg_ledger amend-round6 ...` | `mg_ledger amend-block6 ...` | `round_amend6.cpp` |
| `mg_ledger extend --round N` | `mg_ledger extend --block N` | `main.cpp` |
| `round.cpp`, `round.h`, `round_amend6.cpp` | `plan_block.cpp`, `plan_block.h`, `plan_block_amend6.cpp` | `tools/ledger/CMakeLists.txt` |

`backlog` is already a command (the backlog view, CR-19), so it is not reused. `roundtrip` is a load-save check
(other meaning) and keeps its name. No `mg_evidence` command or option carries a round word.

- Decision: the table. Alternatives considered: `block` alone (rejected: too vague next to `backlog`).
- Old spellings: kept as aliases with byte-identical output, no warning; the existing ledger_cpp case files that use
  them are not edited and serve as alias tests.

## R2 - Plan lookup

`bind.cpp`'s `planFiles` reads `autocreator.md`, then every `rounds/round*/round*-plan.md`, then the backlog view.
Change: the round-plan files are still read (they hold rows for features that the backlog view lacks, the fallback of
FR-004), but the folder walk no longer depends on the word: it reads the dated plan files listed by name in one place
(the ordered list in a constant, kept as a `dated-path` line for MG-1195). The search order stays the same so results
stay identical. Proof: before and after, a bind lookup for every feature id in the ledger prints the found plan text;
the two outputs are compared byte for byte.

The ledger's plan reader (`parseSpec` in `ledger.cpp`) reads the archived round plans, the active plan, the Round 8
plan and then the backlog view; its paths stay as `dated-path` lines and its order is unchanged, so `validate`,
`evidence` and `owner-review` outputs stay identical. The Round 6 plan-section file written by the frozen bootstrap
command keeps its name (`persisted`).

- Alternatives considered: backlog view first (rejected: a feature with different text in both would change result).

## R3 - Strings

| Kind | Decision |
|---|---|
| Ledger keys `round4`..`round8` read by `ledger.cpp`, `reports.cpp`, `commands.cpp`, `round_amend6.cpp` | kept, reason `ledger-key` |
| Paths under `docs/lab/engineering/rounds/` | kept, reason `dated-path`, owner MG-1195 |
| Text written into generated reports (feature-evidence, owner-review, backlog view) | kept when the report is committed and checked (reason `persisted`) |
| Error and usage messages printed to a person | reworded, except where a test compares them (kept, reason `persisted`) |
| Evidence entry outputs and registered strings | kept, reason `persisted` |
| `roundtrip`, e02 `round` key, `round-numeric` | other meaning |

## R4 - Evidence

`evidence/` holds: `ctest-before/after.txt`, `validate-before/after.txt`, `bind-before/after.txt` (all ledger ids),
`reports-before/after/` (evidence and owner-review outputs written to a temporary folder), `help-before/after.txt`,
`summary-before/after.txt`, `kept-lines.tsv`, `aliases.tsv`.
