# Research: MG-851 checks batch (handoffs and the evaluation protocol)

## R1 Where the constants imported from other scripts come from
- Decision: verbatim copies in the C++ checks (REAL_GATES keys, ATTRIBUTION patterns, ROUND4/ROUND5 owner check keys),
  each with a comment naming its source script.
- Rationale: mg_repo_check must not run Python or parse Python sources; the same choice MG-847/848 made for data of
  not-yet-ported scripts. tools/ledger/commands.cpp already holds REAL_GATES in C++ (different program).
- Alternatives: parse scripts/ledger.py at run time (fragile, breaks once ledger.py is retired); link tools/ledger
  sources (couples two programs).

## R2 How the planted negatives are shared by self-test and parity
- Decision: `--plant DIR` writes every planted root; `--self-test` builds the same roots in temp folders
  (gov::Plant / writePlants / runPlants of MG-848).
- Rationale: one definition of each case; the parity runner judges the identical tree with both programs.

## R3 Python regex features without a std::regex equivalent
- Decision: line scanners for the fenced-block regex (M|S, lazy) and the look-behind sentence split; std::regex per
  line for the rest.
- Rationale: std::regex ECMAScript lacks look-behind and `re.M`-style multiline anchors.

## R4 Dependants that import or run the deleted scripts
- Decision: run the subcommand from those Python tests through `MG_REPO_CHECK_EXE` (set by CTest).
- Rationale: keeps their names and verdicts; no Python copy of a ported check survives.
- Alternatives: keep handoff_check.py as a library (violates "git ls-files no longer lists them").

## R5 Register loader
- Decision: move provider_privacy.cpp's port of source_register.load_register to checks/source_register.h.
- Rationale: reuse, not a new helper; behaviour unchanged for provider-privacy.
